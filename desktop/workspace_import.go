package main

import (
	"bytes"
	"encoding/json"
	"errors"
	"fmt"
	"math"
	"os"
	"path/filepath"
	"strings"
)

// Reopen an exported workspace from its canonical model, never silently discard
// hand-edited HTML/CSS: compare authored source with a fresh canonical generation.
func reopenWorkspace(root string) (Theme, error) {
	var t Theme
	raw, e := boundedFile(filepath.Join(root, "menu_table.bin"), tableSize)
	if e != nil || !bytes.Equal(raw, nativeRaw) {
		return t, errors.New("workspace native table mismatch")
	}
	b, e := boundedFile(filepath.Join(root, "theme.json"), 128<<20)
	if e != nil {
		return t, e
	}
	d := json.NewDecoder(bytes.NewReader(b))
	d.DisallowUnknownFields()
	if e = d.Decode(&t); e != nil {
		return t, e
	}
	if e = t.validate(); e != nil {
		return t, e
	}
	var manifest struct {
		Schema          int    `json:"schema"`
        AssetSHA map[string]string `json:"asset_sha256"`
		CursorSHA       string `json:"cursor.txd_sha256"`
		CursorLayoutSHA string `json:"cursor.hcr_sha256"`
		Pages           []struct {
			Page    int    `json:"page"`
            MapPreview string `json:"map_preview_sha256"`
			Scene   string `json:"scene.txd_sha256"`
			Overlay string `json:"overlay.txd_sha256"`
			Motion  string `json:"motion.hmo_sha256"`
			Text    string `json:"text_sha256"`
			Layout  string `json:"text_layout_sha256"`
		} `json:"pages"`
	}
	if b, err := boundedFile(filepath.Join(root, "manifest.json"), 1<<20); err == nil {
		if err = json.Unmarshal(b, &manifest); err != nil {
			return t, err
		}
	}
	if err := verifyPackedAssets(root, manifest.AssetSHA); err != nil { return t, err }
	if t.Cursor != nil {
		b, err := boundedFile(filepath.Join(root, "cursor.hcr"), 24)
		if err != nil || len(b) != 24 || string(b[:4]) != "HCR1" || hash(b) != manifest.CursorLayoutSHA {
			return t, errors.New("cursor metadata differs")
		}
		w, h := le.Uint32(b[4:]), le.Uint32(b[8:])
		if w == 0 || w > 128 || h == 0 || h > 128 || le.Uint32(b[12:]) != uint32(math.Round(t.Cursor.Size*100)) || le.Uint32(b[16:]) != uint32(math.Round(t.Cursor.HotX*100)) || le.Uint32(b[20:]) != uint32(math.Round(t.Cursor.HotY*100)) {
			return t, errors.New("invalid cursor geometry")
		}
		tex, err := readCompiledAsset(filepath.Join(root, "cursor.txd"), 128*128*4+256)
		if err != nil || len(tex) != int(w*h*4)+168 || hash(tex) != manifest.CursorSHA {
			return t, errors.New("cursor texture differs")
		}
	}
	scratch, e := os.MkdirTemp("", "menuforge-verify-")
	if e != nil {
		return t, e
	}
	defer os.RemoveAll(scratch)
	for _, p := range native.Pages {
		name := fmt.Sprintf("%02d", p.ID)
		dir := filepath.Join(root, name)
		data, e := boundedFile(filepath.Join(dir, "native.json"), 256<<10)
		if e != nil || !bytes.Equal(bytes.TrimSpace(data), bytes.TrimSpace(nativeJSON.Pages[p.ID])) {
			return t, fmt.Errorf("page %s native identity differs", name)
		}
		v := t.page(p.ID)
  if err:=verifySprites(v,p.ID,dir,manifest.AssetSHA[name+"/sprites.mfq"]);err!=nil{return t,err}
        if v.PauseMap!=nil&&v.PauseMap.Enabled&&v.PauseMap.Art!="" {
            want,err:=encodeMapArt(v.PauseMap.Art);if err!=nil{return t,err};got,err:=readCompiledAsset(filepath.Join(dir,"map-preview.hmp"),16+2048*2048*4)
            expected:="";for _,a:=range manifest.Pages{if a.Page==p.ID{expected=a.MapPreview;break}}
            if err!=nil||!bytes.Equal(want,got)||hash(got)!=expected{return t,fmt.Errorf("page %s map preview artwork differs",name)}
        } else if _,err:=os.Lstat(filepath.Join(dir,"map-preview.hmp"));!os.IsNotExist(err){return t,fmt.Errorf("page %s unexpected map preview artwork",name)}
		if v.Motion != nil {
			var bg, fg, meta string
			for _, a := range manifest.Pages {
				if a.Page == p.ID {
					bg, fg, meta = a.Scene, a.Overlay, a.Motion
				}
			}
			if err := verifyMotion(dir, p.ID, *v.Motion, bg, fg, meta); err != nil {
				return t, err
			}
		}
		for _, r := range []struct {
			name string
			data []byte
		}{{"style.hst", styleRecord(p.ID, v)}, {"labels.hlt", labelRecord(p, v)}} {
			got, err := boundedFile(filepath.Join(dir, r.name), 2048)
			if os.IsNotExist(err) && manifest.Schema < 3 {
				continue
			}
			if err != nil || !bytes.Equal(got, r.data) {
				return t, fmt.Errorf("page %s/%s differs from editable model", name, r.name)
			}
		}
		if manifest.Schema >= 6 && atlasPage(p.ID) {
			var textSHA, layoutSHA string
			for _, r := range manifest.Pages {
				if r.Page == p.ID {
					textSHA, layoutSHA = r.Text, r.Layout
					break
				}
			}
			req, rec := atlasPlan(p, v)
			meta, err := boundedFile(filepath.Join(dir, "text.hat"), 16384)
			stride, glyphs := 192, 95
			extended := len(meta) >= 4 && string(meta[:4]) == "HTA2"
			if extended {
				stride, glyphs = atlasGeometry(req)
				if glyphs != 143 {
					return t, fmt.Errorf("page %s incompatible extended atlas", name)
				}
			}
			h := len(req.Fonts)*stride + (len(req.Images)+3)/4*128
			if h < 64 {
				h = 64
			}
			want := atlasHeader(p, v, req, rec, h)
			if extended {
				want[3] = '2'
			}
			if err != nil || len(meta) != len(want)+len(req.Fonts)*glyphs*4 || !bytes.HasPrefix(meta, want) || hash(meta) != layoutSHA {
				return t, fmt.Errorf("page %s text layout differs", name)
			}
			for i := len(want); i < len(meta); i += 4 {
				n := le.Uint32(meta[i:])
				if n == 0 || n > 3840 {
					return t, fmt.Errorf("page %s invalid glyph advance", name)
				}
			}
			tex, err := readCompiledAsset(filepath.Join(dir, "text.txd"), 34<<20)
			if err != nil || hash(tex) != textSHA {
				return t, fmt.Errorf("page %s text atlas differs", name)
			}
		}
		if manifest.Schema >= 4 {
			got, err := boundedFile(filepath.Join(dir, "widgets.hwr"), 2048)
			want := widgetLayout(p, v)
			if manifest.Schema < 7 && p.ID == 38 && v.Content != nil {
				n := atlasColor(v.Background)
				le.PutUint32(want[16+14*32+16:], n)
			}
			if manifest.Schema < 5 && p.ID == 5 {
				clear(want[16+14*32+16 : 16+14*32+20])
			}
			if err != nil || !bytes.Equal(got, want) {
				return t, fmt.Errorf("page %s widget layout differs", name)
			}
		}
		if manifest.Schema >= 3 {
			want, _ := json.MarshalIndent(widgetRecords(p, v), "", "  ")
			got, err := boundedFile(filepath.Join(dir, "widgets.json"), 1<<20)
			if err != nil || !bytes.Equal(bytes.TrimSpace(got), want) {
				return t, fmt.Errorf("page %s widgets metadata differs", name)
			}
		}
		tmp := filepath.Join(scratch, name)
		if e = os.Mkdir(tmp, 0755); e != nil {
			return t, e
		}
		if _, e = pageHTML(p, t.page(p.ID), tmp); e != nil {
			return t, e
		}
		files, e := os.ReadDir(tmp)
		if e != nil {
			return t, e
		}
		for _, f := range files {
			want, e := os.ReadFile(filepath.Join(tmp, f.Name()))
			if e != nil {
				return t, e
			}
			got, e := boundedFile(filepath.Join(dir, f.Name()), 16<<20)
			if e != nil || !bytes.Equal(want, got) {
				return t, fmt.Errorf("page %s/%s differs from theme JSON; hand-edited markup import is not implemented, original workspace left intact", name, f.Name())
			}
		}
	}
	return t, nil
}

// Reopen exact source copies listed in the export manifest. Never pick up extra
// files merely because they were dropped into reference/. Source verification
// describes the saved workspace; it is not proof of a live executable.
func reopenReferences(root string) (Imported, error) {
	out := Imported{SourceFiles: map[string][]byte{}}
	ref := filepath.Join(root, "reference")
	b, e := boundedFile(filepath.Join(ref, "manifest.json"), 1<<20)
	if os.IsNotExist(e) {
		return out, nil
	}
	if e != nil {
		return out, e
	}
	var entries []struct {
		File string `json:"file"`
		SHA  string `json:"sha256"`
		Role string `json:"role"`
	}
	if e = json.Unmarshal(b, &entries); e != nil {
		return out, e
	}
	if len(entries) > 512 {
		return out, errors.New("too many source files")
	}
	var total, previews int64
	seen := map[string]bool{}
	for _, r := range entries {
		k := strings.ToLower(r.File)
		if r.File == "" || r.File == "." || r.File == ".." || strings.ContainsAny(r.File, `/\:`) || seen[k] {
			return out, errors.New("invalid reference filename")
		}
		seen[k] = true
		p, e := filepath.EvalSymlinks(filepath.Join(ref, r.File))
		if e != nil {
			return out, e
		}
		rr, e := filepath.EvalSymlinks(ref)
		if e != nil || !under(p, rr) {
			return out, errors.New("reference escapes workspace")
		}
		data, e := boundedFile(p, 128<<20)
		if e != nil {
			return out, e
		}
		total += int64(len(data))
		if total > 256<<20 || hash(data) != r.SHA {
			return out, errors.New("reference hash or size mismatch: " + r.File)
		}
		out.SourceFiles[r.File] = data
		switch strings.ToLower(filepath.Ext(r.File)) {
		case ".txd":
			assets, e := txdAssets(data, r.File)
			if e != nil {
				out.Warnings = append(out.Warnings, r.File+": raw reference retained; "+e.Error())
				continue
			}
			for _, a := range assets {
				previews += int64(len(a.PNG))
				if previews > 256<<20 {
					return out, errors.New("preview budget exceeded")
				}
			}
			out.Assets = append(out.Assets, assets...)
		case ".gxt":
			out.Text, e = gxtMenuText(data)
			if e != nil {
				out.Warnings = append(out.Warnings, r.File+": "+e.Error())
			}
		}
	}
	return out, nil
}
