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

func TestTextAtlasPlan(t *testing.T) {
	v := referenceTheme().Pages["3"]
	p := native.Pages[3]
	a := v.Entries["0"]
	a.Font = "serif"
	a.Style = &EntryStyle{LabelOverride: true, ValueFont: "mono", ValueSize: 1.4, ValueColor: "#112233", ValueText: "Override"}
	a.Label = "Custom Radio"
	v.Entries["0"] = a
	v.Helper = &MapWidget{X: 40, Y: 90, W: 55, H: 8, Enabled: true}
	req, rec := atlasPlan(p, v)
	if rec[0].Font == rec[15].Font || rec[0].LabelImage == 0 || rec[15].LabelImage == 0 || rec[15].Color != 0xff112233 || len(req.Images) != 2 {
		t.Fatal("independent label/value records")
	}
	if helperRect(v) != [4]uint32{4000, 9000, 5500, 800} {
		t.Fatal("helper bounds")
	}
	if helperValid(v.Helper, 5) {
		t.Fatal("unexpected helper on map")
	}
}
func TestTextAtlasAssets(t *testing.T) {
	if os.Getenv("MENUFORGE_INTEGRATION") != "1" {
		t.Skip("integration disabled")
	}
	browser, e := browserPath()
	if e != nil {
		t.Fatal(e)
	}
	ctx, cancel := context.WithTimeout(context.Background(), time.Minute)
	defer cancel()
	c, close, e := openRenderer(ctx, browser, 640, 360)
	if e != nil {
		t.Fatal(e)
	}
	defer close()
	v := referenceTheme().Pages["3"]
	p := native.Pages[3]
	a := v.Entries["0"]
	im := image.NewNRGBA(image.Rect(0, 0, 16, 16))
	for y := 0; y < 16; y++ {
		for x := 0; x < 16; x++ {
			im.SetNRGBA(x, y, color.NRGBA{220, 45, 30, 255})
		}
	}
	var b bytes.Buffer
	png.Encode(&b, im)
	a.Style = &EntryStyle{LabelImage: "data:image/png;base64," + base64.StdEncoding.EncodeToString(b.Bytes()), ValueFont: "mono", ValueSize: 2, ValueText: "75%"}
	if font, err := os.ReadFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"); err == nil {
		v.FontData = "data:font/ttf;base64," + base64.StdEncoding.EncodeToString(font)
		a.Font = "custom"
	}
	v.Entries["0"] = a
	dir := t.TempDir()
	doc, e := pageHTML(p, v, dir)
	if e != nil {
		t.Fatal(e)
	}
	if _, _, _, e = raster(c, doc, p, 640, 360); e != nil {
		t.Fatal(e)
	}
	if e = textAtlas(c, p, v, dir); e != nil {
		t.Fatal(e)
	}
	meta, e := os.ReadFile(filepath.Join(dir, "text.hat"))
	if e != nil {
		t.Fatal(e)
	}
	if le.Uint32(meta[20:]) != 2 {
		t.Fatal("image records")
	}
	tex, e := os.ReadFile(filepath.Join(dir, "text.txd"))
	if e != nil {
		t.Fatal(e)
	}
	if len(tex) != int(le.Uint32(meta[8:])*le.Uint32(meta[12:])*4)+168 {
		t.Fatal("TXD size")
	}
	t.Log("real Chromium glyph raster, independent value override and RGBA replacement image")
}
