package main

import "testing"

func TestMapAppearanceRecord(t *testing.T) {
	v := referenceTheme().Pages["5"]
	v.Map = &MapWidget{X: 7, Y: 15, W: 86, H: 69, Enabled: true}
	v.Style = &PageStyle{MapHideLegend: true, MapHideBlips: true, MapHideGangs: true, MapIconScale: 150, MapIconTint: "#44aaff", MapBackground: "#123456"}
	if !v.Style.mapAppearance(5) || v.Style.mapAppearance(41) { t.Fatal("page validation") }
	b := styleRecord(5,v)
	if len(b)!=96 || le.Uint32(b[80:])!=7 || le.Uint32(b[84:])!=150 || le.Uint32(b[88:])!=0x44aaff || le.Uint32(b[92:])!=0xff123456 { t.Fatal("map record mismatch") }
	v.Map.Enabled = false
	if len(styleRecord(5,v)) != 64 { t.Fatal("inactive appearance encoded") }
	v.Style.MapIconScale = 201
	if v.Style.mapAppearance(5) { t.Fatal("bad scale accepted") }
}
