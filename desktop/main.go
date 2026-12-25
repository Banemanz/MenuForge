package main

import (
	"context"
	"crypto/rand"
	"encoding/hex"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"io"
	"net"
	"net/http"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"strings"
	"sync"
	"sync/atomic"
	"time"
)

func isWorkspace(path string) bool {
	st, e := os.Stat(filepath.Join(path, "theme.json"))
	return e == nil && !st.IsDir()
}
func isGameImport(path string) bool {
	st, e := os.Stat(path)
	return e == nil && (st.IsDir() || strings.EqualFold(filepath.Ext(path), ".exe"))
}
func importSource(path string) (Imported, error) { return importLanguage(path, "") }

// Resolve only the stock Latin language files, with the same path checks as TXD references.
func stockGXT(root, language string) (string, error) {
	switch language {
	case "":
		language = "american"
	case "american", "spanish", "french", "german", "italian":
	default:
		return "", errors.New("unknown stock language")
	}
	path, err := casePath(root, "text/"+language+".gxt")
	if err != nil {
		return "", err
	}
	path, err = filepath.EvalSymlinks(path)
	if err != nil || !under(path, root) {
		return "", errors.New("GXT outside game directory")
	}
	return path, nil
}
func importLanguage(path, language string) (Imported, error) {
	var out Imported
	out.SourceFiles = map[string][]byte{}
	path, e := filepath.Abs(strings.Trim(strings.TrimSpace(path), `"`))
	if e != nil {
		return out, e
	}
	path, e = filepath.EvalSymlinks(path)
	if e != nil {
		return out, e
	}
	st, e := os.Stat(path)
	if e != nil {
		return out, e
	}
	var txds []string
	var gxt string
	if st.IsDir() || strings.EqualFold(filepath.Ext(path), ".exe") {
		exe := path
		if st.IsDir() {
			exe, e = casePath(path, "gta_sa.exe")
			if e != nil {
				return out, e
			}
			exe, e = filepath.EvalSymlinks(exe)
			if e != nil || !under(exe, path) {
				return out, errors.New("executable outside game directory")
			}
		}
		raw, e := peTable(exe)
		if e != nil {
			return out, e
		}
		if hash(raw) != baseline {
			return out, errors.New("native table mismatch")
		}
		b, e := boundedFile(exe, 128<<20)
		if e != nil {
			return out, e
		}
		out.ExeHash = hash(b)
		out.Verified = true
		out.GameRoot = filepath.Dir(exe)
		gxt, e = stockGXT(out.GameRoot, language)
		if e != nil {
			if !os.IsNotExist(e) {
				return out, e
			}
			if language != "" && language != "american" {
				out.Warnings = append(out.Warnings, language+".gxt unavailable, trying American English")
				gxt, e = stockGXT(out.GameRoot, "american")
				if e != nil && !os.IsNotExist(e) {
					return out, e
				}
			}
			if gxt == "" {
				out.Warnings = append(out.Warnings, "No stock GXT found. Unresolved labels retain their keys.")
			}
		}
		for _, spec := range stockPaths {
			p, err := casePath(out.GameRoot, spec.Path)
			if err != nil {
				out.Warnings = append(out.Warnings, "Reference unavailable: "+spec.Path)
				continue
			}
			if strings.EqualFold(filepath.Ext(p), ".txd") {
				txds = append(txds, p)
			} else {
				resolved, err := filepath.EvalSymlinks(p)
				if err != nil || !under(resolved, out.GameRoot) {
					return out, errors.New("reference outside original game folder")
				}
				data, err := boundedFile(resolved, 4<<20)
				if err != nil {
					return out, err
				}
				out.SourceFiles[filepath.Base(p)] = data
			}
		}
	} else if strings.EqualFold(filepath.Ext(path), ".gxt") {
		gxt = path
	} else if strings.EqualFold(filepath.Ext(path), ".txd") {
		txds = []string{path}
	} else {
		return out, errors.New("choose GTA folder, gta_sa.exe, GXT or TXD")
	}
	var total int64
	var previews int64
	for _, p := range txds {
		resolved, e := filepath.EvalSymlinks(p)
		if e != nil {
			return out, e
		}
		if out.GameRoot != "" && !under(resolved, out.GameRoot) {
			out.Warnings = append(out.Warnings, "Skipped texture outside game folder: "+filepath.Base(p))
			continue
		}
		b, e := boundedFile(resolved, 128<<20)
		if e != nil {
			return out, e
		}
		total += int64(len(b))
		if total > 256<<20 {
			return out, errors.New("source asset budget exceeded")
		}
		name := filepath.Base(p)
		if name == "." || name == ".." || strings.ContainsAny(name, `/\:`) {
			return out, errors.New("unsafe source file name")
		}
		for k := range out.SourceFiles {
			if strings.EqualFold(k, name) {
				return out, errors.New("duplicate source dictionary name")
			}
		}
		out.SourceFiles[name] = b
		assets, e := txdAssets(b, name)
		if e != nil {
			out.Warnings = append(out.Warnings, name+": raw copy retained; preview unavailable: "+e.Error())
			continue
		}
		for _, a := range assets {
			previews += int64(len(a.PNG))
			if previews > 256<<20 {
				return out, errors.New("preview budget exceeded")
			}
		}
		out.Assets = append(out.Assets, assets...)
	}
	if gxt != "" {
		resolved, e := filepath.EvalSymlinks(gxt)
		if e == nil && (out.GameRoot == "" || under(resolved, out.GameRoot)) {
			b, e := boundedFile(resolved, 32<<20)
			if e != nil {
				return out, e
			}
			name := filepath.Base(gxt)
			if out.GameRoot != "" {
				name = strings.ToLower(name)
			}
			out.SourceFiles[name] = b
			out.Text, e = gxtMenuText(b)
			if out.GameRoot != "" && name != "american.gxt" {
				if fallback, err := stockGXT(out.GameRoot, "american"); err == nil {
					if raw, err := boundedFile(fallback, 32<<20); err == nil {
						if english, err := gxtMenuText(raw); err == nil {
							if out.Text == nil {
								out.Text = map[string]TextRecord{}
							}
							if used := fillMissingLabels(out.Text, english); used > 0 {
								out.Warnings = append(out.Warnings, fmt.Sprintf("%d missing labels filled from American English", used))
							}
						}
					}
				}
			}
			if e != nil {
				out.Warnings = append(out.Warnings, "GXT preview unavailable: "+e.Error())
			}
		} else if out.GameRoot != "" {
			out.Warnings = append(out.Warnings, "American GXT unavailable; labels remain GXT keys")
		}
	}
	return out, nil
}
func fail(w http.ResponseWriter, e error) { http.Error(w, e.Error(), http.StatusBadRequest) }
func jsonReply(w http.ResponseWriter, v any) {
	w.Header().Set("Content-Type", "application/json")
	json.NewEncoder(w).Encode(v)
}
func readRequest(w http.ResponseWriter, r *http.Request, d any) error {
	r.Body = http.MaxBytesReader(w, r.Body, 128<<20)
	j := json.NewDecoder(r.Body)
	j.DisallowUnknownFields()
	if e := j.Decode(d); e != nil {
		return e
	}
	if e := j.Decode(new(any)); e != io.EOF {
		return errors.New("unexpected JSON trailing content")
	}
	return nil
}
func serve(browser string, listener net.Listener, token string, stop chan struct{}) *http.Server {
	var mu sync.Mutex
	var imp Imported
	var busy bool
	var completed atomic.Int32
	var target saveTarget
	var gameRoots []string
	root := "/" + token + "/"
	mux := http.NewServeMux()
	server := &http.Server{Handler: http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Host != listener.Addr().String() || !strings.HasPrefix(r.URL.Path, root) {
			http.NotFound(w, r)
			return
		}
		w.Header().Set("Cache-Control", "no-store")
		w.Header().Set("X-Content-Type-Options", "nosniff")
		w.Header().Set("Referrer-Policy", "no-referrer")
		if r.Method != "GET" && r.Header.Get("X-MenuForge") != token {
			http.Error(w, "invalid session", 403)
			return
		}
		mux.ServeHTTP(w, r)
	}), ReadHeaderTimeout: 5 * time.Second, ReadTimeout: 2 * time.Minute, IdleTimeout: 30 * time.Second, MaxHeaderBytes: 16384}
	mux.HandleFunc(root+"api/progress", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "GET" {
			http.Error(w, "GET only", 405)
			return
		}
		mu.Lock()
		active, count := busy, completed.Load()
		mu.Unlock()
		jsonReply(w, map[string]any{"active": active, "completed": count, "total": len(native.Pages)})
	})
	mux.HandleFunc(root+"api/location", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "GET" {
			http.Error(w, "GET only", 405)
			return
		}
		exe, _ := os.Executable()
		dir := filepath.Dir(exe)
		out := map[string]string{}
		if isWorkspace(dir) {
			out["workspace"] = dir
			parent := filepath.Dir(dir)
			if isGameImport(filepath.Join(parent, "gta_sa.exe")) {
				out["vanilla"] = parent
			}
		}
		jsonReply(w, out)
	})
	mux.HandleFunc(root+"api/import", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "POST" {
			http.Error(w, "POST only", 405)
			return
		}
		var req struct {
			Path     string
			Kind     string
			Language string
		}
		if e := readRequest(w, r, &req); e != nil {
			fail(w, e)
			return
		}
		mu.Lock()
		if busy {
			mu.Unlock()
			fail(w, errors.New("export in progress"))
			return
		}
		busy = true
		completed.Store(0)
		mu.Unlock()
		// Opening is read-only. Explicit save uses a server-bound target.
		cleanPath := strings.Trim(strings.TrimSpace(req.Path), `"`)
		if req.Kind == "workspace" || (req.Kind == "" && isWorkspace(cleanPath)) {
			if !isWorkspace(cleanPath) && isWorkspace(filepath.Join(cleanPath, "menuforge")) {
				cleanPath = filepath.Join(cleanPath, "menuforge")
			}
			t, e := reopenWorkspace(cleanPath)
			var restored Imported
			if e == nil {
				restored, e = reopenReferences(cleanPath)
			}
			mu.Lock()
			busy = false
			if e == nil {
				imp = restored
				target, _ = bindSaveTarget(cleanPath)
			}
			bound := target
			mu.Unlock()
			if e != nil {
				fail(w, e)
				return
			}
			jsonReply(w, map[string]any{"workspace": true, "target": bound.Root, "theme": t, "assets": restored.Assets, "warnings": restored.Warnings})
			return
		}
		if req.Kind == "vanilla" && !isGameImport(cleanPath) {
			mu.Lock()
			busy = false
			mu.Unlock()
			fail(w, errors.New("select GTA installation or gta_sa.exe"))
			return
		}
		if req.Kind == "asset" && isGameImport(cleanPath) {
			mu.Lock()
			busy = false
			mu.Unlock()
			fail(w, errors.New("select a TXD or GXT reference"))
			return
		}
		v, e := importLanguage(req.Path, req.Language)
		mu.Lock()
		busy = false
		if e != nil {
			mu.Unlock()
			fail(w, e)
			return
		}
		if v.GameRoot != "" {
			target = saveTarget{}
			gameRoots = append(gameRoots, v.GameRoot)
			imp = v
		} else {
			if imp.SourceFiles == nil {
				imp.SourceFiles = map[string][]byte{}
			}
			for name, b := range v.SourceFiles {
				for k, old := range imp.SourceFiles {
					if strings.EqualFold(k, name) && hash(old) != hash(b) {
						mu.Unlock()
						fail(w, errors.New("different reference file already imported under same name: "+name))
						return
					}
				}
			}
			for name, b := range v.SourceFiles {
				imp.SourceFiles[name] = b
			}
			if v.Text != nil {
				imp.Text = v.Text
			}
			for _, a := range v.Assets {
				found := false
				for _, old := range imp.Assets {
					if old.ID == a.ID {
						found = true
						break
					}
				}
				if !found {
					imp.Assets = append(imp.Assets, a)
				}
			}
			imp.Warnings = append(imp.Warnings, v.Warnings...)
		}
		result := map[string]any{"verified": imp.Verified, "new_game_import": v.Verified, "assets": imp.Assets, "warnings": imp.Warnings, "exe_sha256": imp.ExeHash}
		if v.Verified {
			t := applyNativeBackgrounds(applyText(referenceTheme(), imp.Text), imp.Assets)
			t, assigned := stockPresentation(t, imp.Assets)
			result["stock_summary"] = assigned
			if stock, err := applyStockAppearance(t, imp); err == nil {
				t = stock
				result["warnings"] = append(append([]string{}, imp.Warnings...), "Original bitmap fonts reconstructed from your game; layout and overlays are still approximate.")
			} else {
				result["warnings"] = append(append([]string{}, imp.Warnings...), "Stock font reconstruction unavailable: "+err.Error())
			}
			result["theme"] = t
		}
		if v.Verified {
			n := 0
			for _, a := range v.Text {
				if a.Decoded || a.ASCII {
					n++
				}
			}
			result["summary"] = fmt.Sprintf("%d localized keys · %d original files", n, len(v.SourceFiles)) + " · " + result["stock_summary"].(string)
		}
		if v.Text != nil {
			result["text"] = v.Text
		}
		mu.Unlock()
		jsonReply(w, result)
	})
	mux.HandleFunc(root+"api/asset/", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "GET" {
			http.Error(w, "GET only", 405)
			return
		}
		id := strings.TrimPrefix(r.URL.Path, root+"api/asset/")
		mu.Lock()
		defer mu.Unlock()
		for _, a := range imp.Assets {
			if a.ID == id {
				w.Header().Set("Content-Type", "image/png")
				w.Write(a.PNG)
				return
			}
		}
		http.NotFound(w, r)
	})
	var lastExport string
	mux.HandleFunc(root+"api/save", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "POST" {
			http.Error(w, "POST only", 405)
			return
		}
		var req struct {
			Theme    Theme
			Expected string
		}
		if e := readRequest(w, r, &req); e != nil {
			fail(w, e)
			return
		}
		mu.Lock()
		if busy || target.Root == "" || req.Expected != target.Root {
			mu.Unlock()
			fail(w, errors.New("open the intended workspace first or wait for export"))
			return
		}
		busy = true
		completed.Store(0)
		dest, v := target, imp
		mu.Unlock()
		defer func() { mu.Lock(); busy = false; mu.Unlock() }()
		ctx, cancel := context.WithTimeout(context.WithValue(r.Context(), progressKey{}, &completed), 10*time.Minute)
		defer cancel()
		backup, err := saveWorkspace(ctx, browser, dest, req.Theme, v)
		if err != nil {
			fail(w, err)
			return
		}
		mu.Lock()
		target, _ = bindSaveTarget(dest.Root)
		mu.Unlock()
		jsonReply(w, map[string]any{"path": dest.Root, "backup": backup})
	})
	mux.HandleFunc(root+"api/export", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "POST" {
			http.Error(w, "POST only", 405)
			return
		}
		var req struct {
			Parent        string
			Theme         Theme
			Width, Height int
		}
		if e := readRequest(w, r, &req); e != nil {
			fail(w, e)
			return
		}
		mu.Lock()
		if busy {
			mu.Unlock()
			fail(w, errors.New("another operation is in progress"))
			return
		}
		busy = true
		completed.Store(0)
		v := imp
		roots := append([]string{}, gameRoots...)
		mu.Unlock()
		defer func() { mu.Lock(); busy = false; mu.Unlock() }()
		parent, e := filepath.Abs(req.Parent)
		if e == nil {
			parent, e = filepath.EvalSymlinks(parent)
		}
		if e != nil {
			fail(w, e)
			return
		}
		for _, p := range roots {
			if under(parent, p) {
				fail(w, errors.New("export must be outside every imported game installation"))
				return
			}
		}
		ctx, cancel := context.WithTimeout(context.WithValue(r.Context(), progressKey{}, &completed), 5*time.Minute)
		defer cancel()
		path, e := exportWorkspace(ctx, browser, parent, req.Theme, v, req.Width, req.Height)
		if e != nil {
			fail(w, e)
			return
		}
		mu.Lock()
		lastExport = path
		target, _ = bindSaveTarget(path)
		mu.Unlock()
		if runtime.GOOS == "windows" {
			if exe, err := os.Executable(); err == nil {
				if b, err := boundedFile(exe, 64<<20); err == nil {
					if err = write(filepath.Join(path, "MenuForgeEditor.exe"), b); err != nil {
						jsonReply(w, map[string]any{"path": path, "pages": 44, "warning": "Could not copy editor EXE: " + err.Error()})
						return
					}
				}
			}
		}
		jsonReply(w, map[string]any{"path": path, "pages": 44})
	})
	mux.HandleFunc(root+"api/reveal-export", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "POST" {
			http.Error(w, "POST only", 405)
			return
		}
		mu.Lock()
		p := lastExport
		mu.Unlock()
		if p == "" || runtime.GOOS != "windows" {
			fail(w, errors.New("Open the exported path manually"))
			return
		}
		cmd := exec.Command("explorer.exe", filepath.Dir(p))
		if err := cmd.Start(); err != nil {
			fail(w, err)
			return
		}
		_ = cmd.Process.Release()
		jsonReply(w, map[string]bool{"ok": true})
	})
	mux.HandleFunc(root+"api/quit", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "POST" {
			http.Error(w, "POST only", 405)
			return
		}
		mu.Lock()
		defer mu.Unlock()
		if busy {
			fail(w, errors.New("operation in progress"))
			return
		}
		jsonReply(w, map[string]bool{"ok": true})
		select {
		case stop <- struct{}{}:
		default:
		}
	})
	mux.HandleFunc(root, func(w http.ResponseWriter, r *http.Request) {
		if r.Method != "GET" {
			http.Error(w, "GET only", 405)
			return
		}
		name := strings.TrimPrefix(r.URL.Path, root)
		if name == "" {
			name = "index.html"
		}
		switch name {
		case "index.html", "editor.js", "data.js", "desktop.js", "studio.js", "layers.js", "themes.js", "elements.js":
		default:
			http.NotFound(w, r)
			return
		}
		b, e := web.ReadFile("web/" + name)
		if e != nil {
			http.NotFound(w, r)
			return
		}
		if name == "index.html" {
			w.Header().Set("Content-Type", "text/html; charset=utf-8")
			w.Header().Set("Content-Security-Policy", "default-src 'self'; script-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; font-src data:; connect-src 'self'; object-src 'none'; frame-ancestors 'none'; base-uri 'none'")
		} else {
			w.Header().Set("Content-Type", "text/javascript; charset=utf-8")
		}
		w.Write(b)
		if name == "data.js" {
			// Load default artwork before editor.js clones EXAMPLE; keep assets
			// out of source-only data.js and preserve native fallback builds.
			assets, _ := json.Marshal(starterMaps())
			w.Write([]byte("\nwindow.HUDI_STARTER_MAPS="))
			w.Write(assets)
			w.Write([]byte(";if(window.HUDI_STARTER_MAPS.waterless&&window.EXAMPLE.pages['41'].pause_map_widget)window.EXAMPLE.pages['41'].pause_map_widget.art=window.HUDI_STARTER_MAPS.waterless;\n"))
		}
	})
	return server
}
func run() error {
	headless := flag.Bool("serve-only", false, "serve local editor without opening browser (development)")
	browserArg := flag.String("browser", "", "explicit path to Chromium-based executable")
	choose := flag.Bool("choose-browser", false, "select and remember a browser executable")
	compactSource := flag.String("compact-copy", "", "copy and compact an existing workspace without rasterization")
	compactParent := flag.String("compact-destination", "", "existing output parent outside GTA")
	flag.Parse()
	if *compactSource != "" || *compactParent != "" {
		if *compactSource == "" || *compactParent == "" {
			return errors.New("both --compact-copy and --compact-destination are required")
		}
		path, err := compactCopy(*compactSource, *compactParent)
		if err != nil {
			return err
		}
		fmt.Println(path)
		return nil
	}
	ready := make(chan struct{})
	var once sync.Once
	stopNotice := func() { once.Do(func() { close(ready) }) }
	defer stopNotice()
	if !*headless && !*choose {
		go launchNotice(ready)
	}
	var browser string
	var e error
	if *choose {
		browser, e = chooseBrowser()
		if e == nil {
			_ = rememberBrowser(browser)
		}
	} else if *browserArg != "" {
		browser, e = explicitBrowser(*browserArg)
	} else if runtime.GOOS == "windows" && os.Getenv("MENUFORGE_BROWSER") == "" {
		browser, e = browserPath()
		if e != nil {
			browser, e = provisionBrowser()
		}
		if e != nil {
			return fmt.Errorf("automatic portable Chromium download failed: %w. Relaunch to retry, or use --browser to override", e)
		}
	} else {
		browser, e = browserPath()
	}
	if e != nil && !*choose && !*headless && *browserArg == "" && os.Getenv("MENUFORGE_BROWSER") == "" {
		discoveryError := e
		browser, e = chooseBrowser()
		if e != nil {
			return fmt.Errorf("%v\n%v", discoveryError, e)
		}
		_ = rememberBrowser(browser)
	}
	if e != nil {
		return e
	}
	listener, e := net.Listen("tcp4", "127.0.0.1:0")
	if e != nil {
		return e
	}
	defer listener.Close()
	var b [24]byte
	if _, e = rand.Read(b[:]); e != nil {
		return e
	}
	token := hex.EncodeToString(b[:])
	stop := make(chan struct{}, 1)
	srv := serve(browser, listener, token, stop)
	original := srv.Handler
	srv.Handler = http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path == "/"+token+"/api/location" {
			stopNotice()
		}
		original.ServeHTTP(w, r)
	})
	go srv.Serve(listener)
	url := "http://" + listener.Addr().String() + "/" + token + "/"
	fmt.Println(url)
	if *headless {
		<-stop
	} else {
		profile, e := os.MkdirTemp("", "menuforge-editor-")
		if e != nil {
			return e
		}
		defer os.RemoveAll(profile)
		args := []string{"--app=" + url, "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check", "--disable-background-networking", "--disable-sync", "--disable-extensions"}
		if os.Getenv("MENUFORGE_NO_SANDBOX") == "1" {
			args = append(args, "--no-sandbox")
		}
		cmd := exec.Command(browser, args...)
		if e = cmd.Start(); e != nil {
			return e
		}
		done := make(chan struct{})
		go func() { cmd.Wait(); close(done) }()
		select {
		case <-stop:
			cmd.Process.Kill()
			<-done
		case <-done:
		}
	}
	ctx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
	defer cancel()
	return srv.Shutdown(ctx)
}
func main() {
	if e := run(); e != nil {
		fmt.Fprintln(os.Stderr, "MenuForge:", e)
		showError(e)
		os.Exit(1)
	}
}
