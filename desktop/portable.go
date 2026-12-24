package main

import (
	"archive/zip"
	"context"
	"errors"
	"fmt"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"regexp"
	"strings"
	"time"
)

const snapshotBase = "https://storage.googleapis.com/chromium-browser-snapshots/Win_x64"
const zipLimit int64 = 512 << 20
const expandedLimit uint64 = 1500 << 20

var revisionPattern = regexp.MustCompile(`^[0-9]{5,12}$`)

func portableExe(root string) string {
	return filepath.Join(root, "chromium", "chrome-win", "chrome.exe")
}
func portableReady(root string) bool {
	for _, n := range []string{"chrome.exe", "chrome.dll", "icudtl.dat"} {
		s, e := os.Stat(filepath.Join(filepath.Dir(portableExe(root)), n))
		if e != nil || !s.Mode().IsRegular() || s.Size() == 0 {
			return false
		}
	}
	return true
}
func fetchPortable(ctx context.Context, client *http.Client, url string, dst io.Writer, max int64) error {
	req, e := http.NewRequestWithContext(ctx, http.MethodGet, url, nil)
	if e != nil {
		return e
	}
	resp, e := client.Do(req)
	if e != nil {
		return e
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return fmt.Errorf("download HTTP %d", resp.StatusCode)
	}
	if resp.ContentLength > max {
		return errors.New("download exceeds size limit")
	}
	n, e := io.Copy(dst, io.LimitReader(resp.Body, max+1))
	if e != nil {
		return e
	}
	if n > max {
		return errors.New("download exceeds size limit")
	}
	if resp.ContentLength >= 0 && n != resp.ContentLength {
		return io.ErrUnexpectedEOF
	}
	return nil
}
func unpackPortable(path, root string) error {
	z, e := zip.OpenReader(path)
	if e != nil {
		return e
	}
	defer z.Close()
	var total uint64
	seen := map[string]bool{}
	if len(z.File) > 20000 {
		return errors.New("too many archive entries")
	}
	for _, f := range z.File {
		name := strings.TrimSuffix(f.Name, "/")
		if name == "" || strings.ContainsAny(name, "\\:\x00") || !strings.HasPrefix(name, "chrome-win/") && name != "chrome-win" {
			return errors.New("unexpected Chromium archive path")
		}
		for _, part := range strings.Split(name, "/") {
			if part == "" || part == "." || part == ".." || strings.HasSuffix(part, ".") || strings.HasSuffix(part, " ") {
				return errors.New("unsafe archive path")
			}
			upper := strings.ToUpper(strings.Split(part, ".")[0])
			if upper == "CON" || upper == "PRN" || upper == "AUX" || upper == "NUL" || regexp.MustCompile(`^(COM|LPT)[0-9]$`).MatchString(upper) {
				return errors.New("reserved Windows filename")
			}
		}
		key := strings.ToLower(name)
		if seen[key] {
			return errors.New("duplicate archive entry")
		}
		seen[key] = true
		if f.Mode()&os.ModeSymlink != 0 || !f.Mode().IsRegular() && !f.FileInfo().IsDir() {
			return errors.New("unsupported archive entry")
		}
		if f.UncompressedSize64 > expandedLimit-total {
			return errors.New("expanded archive too large")
		}
		total += f.UncompressedSize64
		dest := filepath.Join(root, filepath.FromSlash(name))
		if f.FileInfo().IsDir() {
			if e = os.MkdirAll(dest, 0700); e != nil {
				return e
			}
			continue
		}
		if e = os.MkdirAll(filepath.Dir(dest), 0700); e != nil {
			return e
		}
		r, e := f.Open()
		if e != nil {
			return e
		}
		w, e := os.OpenFile(dest, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
		if e != nil {
			r.Close()
			return e
		}
		n, copyErr := io.Copy(w, io.LimitReader(r, int64(f.UncompressedSize64)+1))
		ce := w.Close()
		r.Close()
		if copyErr != nil {
			return copyErr
		}
		if ce != nil {
			return ce
		}
		if uint64(n) != f.UncompressedSize64 {
			return errors.New("archive size mismatch")
		}
	}
	return nil
}
func installPortable(ctx context.Context, client *http.Client, root, base string) (string, error) {
	if portableReady(root) {
		return portableExe(root), nil
	}
	if e := os.MkdirAll(root, 0700); e != nil {
		return "", e
	}
	tmp, e := os.MkdirTemp(root, ".download-")
	if e != nil {
		return "", e
	}
	defer os.RemoveAll(tmp)
	var rev strings.Builder
	if e = fetchPortable(ctx, client, base+"/LAST_CHANGE", &rev, 128); e != nil {
		return "", e
	}
	revision := strings.TrimSpace(rev.String())
	if !revisionPattern.MatchString(revision) {
		return "", errors.New("invalid Chromium revision")
	}
	archive := filepath.Join(tmp, "chrome.zip")
	f, e := os.Create(archive)
	if e != nil {
		return "", e
	}
	e = fetchPortable(ctx, client, base+"/"+revision+"/chrome-win.zip", f, zipLimit)
	ce := f.Close()
	if e != nil {
		return "", e
	}
	if ce != nil {
		return "", ce
	}
	staging := filepath.Join(tmp, "chromium")
	if e = unpackPortable(archive, staging); e != nil {
		return "", e
	}
	if !portableReady(tmp) {
		return "", errors.New("Chromium archive missing required files")
	}
	if e = os.WriteFile(filepath.Join(staging, "revision.txt"), []byte(revision+"\n"), 0600); e != nil {
		return "", e
	}
	if e = os.Rename(staging, filepath.Join(root, "chromium")); e != nil {
		if portableReady(root) {
			return portableExe(root), nil
		}
		return "", fmt.Errorf("portable folder cannot be installed (remove incomplete chromium folder and retry): %w", e)
	}
	return portableExe(root), nil
}
func provisionBrowser() (string, error) {
	exe, e := os.Executable()
	if e != nil {
		return "", e
	}
	root := filepath.Join(filepath.Dir(exe), "browser")
	if portableReady(root) {
		return portableExe(root), nil
	}
	// A read-only editor directory falls back to the per-user configuration directory.
	if e = os.MkdirAll(root, 0700); e == nil {
		var f *os.File
		f, e = os.CreateTemp(root, ".write-test-")
		if e == nil {
			f.Close()
			os.Remove(f.Name())
		}
	}
	if e != nil {
		dir, err := os.UserConfigDir()
		if err != nil {
			return "", err
		}
		root = filepath.Join(dir, "MenuForge", "browser")
	}
	ctx, cancel := context.WithTimeout(context.Background(), 15*time.Minute)
	defer cancel()
	client := &http.Client{Timeout: 14 * time.Minute, CheckRedirect: func(r *http.Request, via []*http.Request) error {
		if r.URL.Scheme != "https" || r.URL.Host != "storage.googleapis.com" || len(via) > 4 {
			return errors.New("unexpected download redirect")
		}
		return nil
	}}
	return installPortable(ctx, client, root, snapshotBase)
}
