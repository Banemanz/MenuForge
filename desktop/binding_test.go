package main

import (
	"bytes"
	"image"
	"image/color"
	"image/png"
	"testing"
)

func TestWidgetHierarchy(t *testing.T) {
	base := ElementMotion{Period: 1000, Scale: 100, Opacity: 100, Node: 7}
	child := base
	child.Parent = 7
	child.Node = 9
	child.Source = 6
	child.Effect = 4
	child.Once = true
	v := VisualPage{Layers: []Layer{{Animation: &base, Front: true}, {Animation: &child, Front: true}}}
	if !v.validSprites(1) {
		t.Fatal("valid tree rejected")
	}
	b := links(v, spriteIDs(v))
	if len(b) != 8 || b[4] != 1 || b[5] != 6 || b[6] != 132 {
		t.Fatal(b)
	}
	v.Layers[0].Hidden = true
	if len(spriteIDs(v)) != 0 {
		t.Fatal("orphan")
	}
	for _, bad := range []ElementMotion{{Node: 9, Parent: 7}, {Node: 7, Parent: 9}, {Node: 7, Effect: 10}, {Node: 7, Source: 13}, {Node: 7, Level: 101}} {
		bad.Period = 1000
		bad.Scale = 100
		v.Layers[0].Animation = &bad
		if v.validSprites(1) {
			t.Fatal("unsafe tree", bad)
		}
	}
}
func TestLocalizedFallback(t *testing.T) {
	primary := map[string]TextRecord{"translated": {Decoded: true, Label: "Options FR"}, "empty": {ASCII: true}, "broken": {}}
	english := map[string]TextRecord{}
	for _, k := range []string{"translated", "empty", "broken", "missing"} {
		english[k] = TextRecord{Label: "Options", Decoded: true}
	}
	if fillMissingLabels(primary, english) != 2 || primary["translated"].Label != "Options FR" || primary["empty"].Label != "" || primary["broken"].Label != "Options" {
		t.Fatal(primary)
	}
}
func TestStockRows36(t *testing.T) {
	im := image.NewRGBA(image.Rect(0, 0, 256, 256))
	for y := 0; y < 256; y++ {
		im.SetRGBA(0, y, color.RGBA{uint8(y), 0, 0, 255})
	}
	var buf bytes.Buffer
	if err := png.Encode(&buf, im); err != nil {
		t.Fatal(err)
	}
	theme := applyNativeBackgrounds(referenceTheme(), []Asset{{Name: "back2", Source: "FRONTEN2.txd", PNG: buf.Bytes()}})
	page := theme.Pages["2"]
	_, b, err := assetData(page.Image, imageTypes)
	if err != nil {
		t.Fatal(err)
	}
	img, err := png.Decode(bytes.NewReader(b))
	if err != nil {
		t.Fatal(err)
	}
	if img.Bounds().Dy() != 448 || page.Style.ImageFit != "stretch" {
		t.Fatal("wrong layout")
	}
	for y := 0; y < 256; y++ {
		r, _, _, _ := img.At(384, y).RGBA()
		if int(r>>8) != y {
			t.Fatal("missing source row", y)
		}
	}
}
