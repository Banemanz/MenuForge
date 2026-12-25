package main

import (
	"bytes"
	"encoding/base64"
	"strings"
	"testing"
)

func TestStockPresentation35(t *testing.T) {
	png, _ := base64.StdEncoding.DecodeString(strings.Split(testMapPNG(32, 32), ",")[1])
	assets := []Asset{{Source: "fronten_pc.txd", Name: "Mouse", PNG: png}, {Source: "hud.txd", Name: "radio_RLS", PNG: png}}
	for _, name := range stationTextures {
		assets = append(assets, Asset{Source: "Fronten1.TXD", Name: strings.ToUpper(name), PNG: png})
	}
	th, info := stockPresentation(referenceTheme(), assets)
	if err := th.validate(); err != nil {
		t.Fatal(err)
	}
	if th.Cursor == nil || len(th.Pages["3"].RadioIcons) != 12 || !th.Pages["3"].Radio.Enabled || !th.Pages["34"].Entries["0"].Style.NoFill {
		t.Fatal(info)
	}
	withFonts, err := applyStockAppearance(th, syntheticStockImport(t))
	if err != nil {
		t.Fatal(err)
	}
	if err = withFonts.validate(); err != nil {
		t.Fatal(err)
	}
	missing, _ := stockPresentation(referenceTheme(), assets[1:2])
	if len(missing.Pages["3"].RadioIcons) != 0 || missing.Cursor != nil {
		t.Fatal("unrelated dictionary")
	}
}
func TestDrivingStyle35(t *testing.T) {
	v := defaultTheme().Pages["5"]
	v.Style = &PageStyle{GPS: true, DrivingWidth: 4, HideDriving: true}
	b := styleRecord(5, v)
	if len(b) != 672 || le.Uint32(b[660:]) != 1122 {
		t.Fatal(len(b))
	}
	v.Style.DrivingWidth = 11
	if v.Style.mapAppearance(5) {
		t.Fatal("invalid width")
	}
}
func TestPacking35(t *testing.T) {
	src := bytes.Repeat([]byte("Map tiles and transparent UI padding\x00\x00\x00"), 6000)
	out := packAsset(src)
	raw, e := unpackAsset(out, int64(len(src)))
	if e != nil || !bytes.Equal(src, raw) || len(out) > len(packPass(src, false)) {
		t.Fatal("packing regression")
	}
}
