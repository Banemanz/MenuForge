package main

import (
	"bytes"
	"context"
	"encoding/base64"
	"image"
	"image/color"
	"image/png"
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestKeyRowsAndCursor(t *testing.T) {
	theme := referenceTheme()
	v := theme.Pages["38"]
	v.KeyRows = make([]KeyRowStyle, 53)
	v.KeyRows[0].Slot, v.KeyRows[1].Slot = 2, 1
	v.KeyRows[0].Height = 180
	v.KeyRows[0].Columns = [4]int{-8, 4, 6, 8}
	v.KeyRows[0].Label = ContentTextRole{Font: "serif", Color: "#efcd9c", Text: "Fire override"}
	v.KeyRows[28].Value = ContentTextRole{Font: "mono", Color: "#ccffaa", Size: 1.2}
	theme.Pages["38"] = v
	im := image.NewNRGBA(image.Rect(0, 0, 32, 48))
	im.SetNRGBA(1, 1, color.NRGBA{255, 200, 100, 255})
	var b bytes.Buffer
	png.Encode(&b, im)
	theme.Cursor = &CursorStyle{"data:image/png;base64," + base64.StdEncoding.EncodeToString(b.Bytes()), 2, 12, 18}
	if err := theme.validate(); err != nil {
		t.Fatal(err)
	}
	req, rec := atlasPlan(native.Pages[38], v)
	if len(req.Extra) != 110 || req.Extra[4].Style.Color != 0xffefcd9c || req.Extra[4].Style.LabelImage == 0 || req.Extra[4+2*28+1].Style.Color != 0xffccffaa || req.Extra[4+2*28+1].Style.Size != 1200 {
		t.Fatal("key rows not compiled")
	}
	if keyRowsValid(v.KeyRows, 5, nil) || keyRowsValid(v.KeyRows[:52], 38, nil) {
		t.Fatal("invalid row model accepted")
	}
	h := len(req.Fonts)*192 + (len(req.Images)+3)/4*128
	if len(atlasHeader(native.Pages[38], v, req, rec, h)) != 48+27*32+110*52 {
		t.Fatal("atlas layout")
	}
	if os.Getenv("HUDIMIZER_INTEGRATION") != "1" {
		return
	}
	browser, e := browserPath()
	if e != nil {
		t.Fatal(e)
	}
	ctx, cancel := context.WithTimeout(context.Background(), 2*time.Minute)
	defer cancel()
	dir := os.Getenv("HUDIMIZER_V17_EXPORT")
	if dir != "" {
		dest, e := exportWorkspace(ctx, browser, dir, theme, Imported{}, 640, 360)
		if e != nil {
			t.Fatal(e)
		}
		if _, e = reopenWorkspace(dest); e != nil {
			t.Fatal(e)
		}
		b, e := os.ReadFile(filepath.Join(dest, "cursor.hcr"))
		if e != nil || len(b) != 24 || le.Uint32(b[12:]) != 200 || le.Uint32(b[16:]) != 1200 || le.Uint32(b[20:]) != 1800 {
			t.Fatal("cursor header")
		}
		t.Log("complete key row and cursor workspace", dest)
		return
	}
	c, close, e := openRenderer(ctx, browser, 640, 360)
	if e != nil {
		t.Fatal(e)
	}
	defer close()
	dir = t.TempDir()
	if e = textAtlas(c, native.Pages[38], v, dir); e != nil {
		t.Fatal(e)
	}
	if e = exportCursor(c, theme.Cursor, dir); e != nil {
		t.Fatal(e)
	}
	t.Log("actual Chromium key row and cursor compilation")
}
