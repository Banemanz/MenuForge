package main

import (
	"bytes"
	"context"
	"encoding/base64"
	"fmt"
	"image"
	"image/color"
	"image/png"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"
)

func syntheticStockImport(t *testing.T) Imported {
	t.Helper()
	var metrics strings.Builder
	metrics.WriteString("[TOTAL_FONTS]\n2\n")
	for i := 0; i < 2; i++ {
		fmt.Fprintf(&metrics, "[FONT_ID]\n%d\n[REPLACEMENT_SPACE_CHAR]\n0\n[PROP]\n", i)
		for j := 0; j < 26; j++ {
			metrics.WriteString("18 20 22 24 18 20 22 24\n")
		}
		metrics.WriteString("[UNPROP]\n20\n")
	}
	im := image.NewNRGBA(image.Rect(0, 0, 512, 512))
	for y := 0; y < 512; y++ {
		for x := 0; x < 512; x++ {
			if x%32 > 3 && x%32 < 21 && y%40 > 3 && y%40 < 31 {
				im.SetNRGBA(x, y, color.NRGBA{255, 255, 255, 255})
			}
		}
	}
	var b bytes.Buffer
	if e := png.Encode(&b, im); e != nil {
		t.Fatal(e)
	}
	return Imported{SourceFiles: map[string][]byte{"fonts.dat": []byte(metrics.String())}, Assets: []Asset{{Name: "font1", Source: "fonts.txd", PNG: b.Bytes()}, {Name: "font2", Source: "fonts.txd", PNG: b.Bytes()}}}
}
func TestStockFontReconstruction(t *testing.T) {
	imp := syntheticStockImport(t)
	m, e := parseStockMetrics(imp.SourceFiles["fonts.dat"])
	if e != nil || m[0].Prop[1] != 20 || m[1].Unprop != 20 {
		t.Fatal("metric parser", e)
	}
	if _, e = parseStockMetrics([]byte("[TOTAL_FONTS]\n2\n")); e == nil {
		t.Fatal("accepted truncated metrics")
	}
	if stockGlyph('A', 2) != 155 || stockGlyph('a', 2) != 155 || stockGlyph('0', 2) != 144 || stockGlyph('A', 0) != 33 {
		t.Fatal("native glyph remap")
	}
	theme, e := applyStockAppearance(referenceTheme(), imp)
	if e != nil {
		t.Fatal(e)
	}
	if e = theme.validate(); e != nil {
		t.Fatal(e)
	}
	if len(theme.StockFonts) != 4 || theme.Pages["41"].Entries["1"].Y != 170*100.0/448 || theme.Pages["41"].Entries["0"].Font != "stock_menu" || theme.Pages["5"].Style.TitleFont == "stock_gothic" {
		t.Fatal("native anchors or map changed")
	}
	f := theme.StockFonts["stock_menu"]
	if f.Advances['A'-32] != uint32(float64(m[0].Prop[155])*1.6*64) {
		t.Fatal("wrong native advance")
	}
	img, e := stockText(f, "Hello", "#abc123")
	if e != nil {
		t.Fatal(e)
	}
	_, data, e := assetData(img, imageTypes)
	if e != nil {
		t.Fatal(e)
	}
	decoded, e := png.Decode(bytes.NewReader(data))
	if e != nil {
		t.Fatal(e)
	}
	count := 0
	for y := 0; y < decoded.Bounds().Dy(); y++ {
		for x := 0; x < decoded.Bounds().Dx(); x++ {
			_, _, _, a := decoded.At(x, y).RGBA()
			if a > 0 {
				count++
			}
		}
	}
	if count == 0 {
		t.Fatal("empty glyphs")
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
	if parent := os.Getenv("HUDIMIZER_V19_STOCK_EXPORT"); parent != "" {
		d, e := exportWorkspace(ctx, browser, parent, theme, imp, 640, 360)
		if e != nil {
			t.Fatal(e)
		}
		if _, e = reopenWorkspace(d); e != nil {
			t.Fatal(e)
		}
		if _, e = os.Stat(filepath.Join(d, "INSTALL.txt")); e != nil {
			t.Fatal(e)
		}
		t.Log(d)
		return
	}
	c, close, e := openRenderer(ctx, browser, 640, 360)
	if e != nil {
		t.Fatal(e)
	}
	defer close()
	for _, id := range []int{41, 3} {
		d := t.TempDir()
		v := theme.page(id)
		doc, e := pageHTML(native.Pages[id], v, d)
		if e != nil {
			t.Fatal(e)
		}
		if _, _, _, e = raster(c, doc, native.Pages[id], 640, 360); e != nil {
			t.Fatal(e)
		}
		if atlasPage(id) {
			if e = textAtlas(c, native.Pages[id], v, d); e != nil {
				t.Fatal(e)
			}
		}
	}
}
func TestMultipleFontFiles(t *testing.T) {
	theme := referenceTheme()
	v := theme.Pages["3"]
	v.FontFiles = map[string]string{}
	for i, n := range []string{"DejaVuSans.ttf", "DejaVuSerif.ttf"} {
		b, e := os.ReadFile(filepath.Join("/usr/share/fonts/truetype/dejavu", n))
		if e != nil {
			t.Skip("local test fonts unavailable")
		}
		v.FontFiles[fmt.Sprintf("custom%d", i+2)] = "data:font/ttf;base64," + base64.StdEncoding.EncodeToString(b)
	}
	a := v.Entries["0"]
	a.Font = "custom2"
	a.Style = &EntryStyle{ValueFont: "custom3"}
	v.Entries["0"] = a
	theme.Pages["3"] = v
	if e := theme.validate(); e != nil {
		t.Fatal(e)
	}
	r, rec := atlasPlan(native.Pages[3], v)
	if rec[0].Font == rec[15].Font || len(r.FontFiles) != 2 {
		t.Fatal("font slots not independent")
	}
	if os.Getenv("HUDIMIZER_INTEGRATION") != "1" {
		return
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
	d := t.TempDir()
	doc, e := pageHTML(native.Pages[3], v, d)
	if e != nil {
		t.Fatal(e)
	}
	if _, _, _, e = raster(c, doc, native.Pages[3], 640, 360); e != nil {
		t.Fatal(e)
	}
	if e = textAtlas(c, native.Pages[3], v, d); e != nil {
		t.Fatal(e)
	}
}

func TestRadioArtwork(t *testing.T) {
	theme := referenceTheme()
	v := theme.Pages["3"]
	im := image.NewNRGBA(image.Rect(0, 0, 24, 24))
	for y := 0; y < 24; y++ {
		for x := 0; x < 24; x++ {
			im.SetNRGBA(x, y, color.NRGBA{255, 40, 80, 255})
		}
	}
	var b bytes.Buffer
	png.Encode(&b, im)
	data := "data:image/png;base64," + base64.StdEncoding.EncodeToString(b.Bytes())
	v.RadioIcons = map[string]string{"1": data, "12": data}
	theme.Pages["3"] = v
	if e := theme.validate(); e != nil {
		t.Fatal(e)
	}
	if radioIconsValid(v.RadioIcons, 5) || radioIconsValid(map[string]string{"13": data}, 3) {
		t.Fatal("accepted invalid station")
	}
	req, _ := atlasPlan(native.Pages[3], v)
	if len(req.Extra) != 12 || req.Extra[0].Style.LabelImage == 0 || req.Extra[1].Style.LabelImage != 0 || req.Extra[11].Style.LabelImage == 0 {
		t.Fatal("radio artwork plan")
	}
	if os.Getenv("HUDIMIZER_INTEGRATION") != "1" {
		return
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
	d := os.Getenv("HUDIMIZER_RADIO_EXPORT")
	if d == "" {
		d = t.TempDir()
	}
	if e = textAtlas(c, native.Pages[3], v, d); e != nil {
		t.Fatal(e)
	}
	meta, e := os.ReadFile(filepath.Join(d, "text.hat"))
	if e != nil || le.Uint32(meta[28:]) != 12 {
		t.Fatal("radio metadata", e)
	}
	t.Log("compiled two independent radio icons, remaining ten native")
}
