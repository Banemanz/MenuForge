package main

import (
	"bytes"
	"encoding/base64"
	"image"
	"image/png"
	"testing"
)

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

func TestOverviewMarkerModel(t *testing.T) {
	v := referenceTheme().Pages["41"]
	v.Style = &PageStyle{MapOverviewPlayer: true, MapOverviewSize: 3, MapOverviewColor: "#4deeff"}
	if validOverviewMarker(41,v) { t.Fatal("missing map image accepted") }
	img := func(w,h int) string {
		var b bytes.Buffer
		if err := png.Encode(&b,image.NewRGBA(image.Rect(0,0,w,h))); err != nil { t.Fatal(err) }
		return "data:image/png;base64," + base64.StdEncoding.EncodeToString(b.Bytes())
	}
	a := v.Entries["2"]
	a.Style = &EntryStyle{ButtonHeight: 60, LabelImage: img(16,16), Border:"#ffffff", BorderWidth:.12}
	v.Entries["2"] = a
	if !validOverviewMarker(41,v) || validOverviewMarker(5,v) { t.Fatal("overview page validation") }
	b := styleRecord(41,v)
	if len(b)!=96 || le.Uint32(b[80:])!=1 || le.Uint32(b[84:])!=3 || le.Uint32(b[88:])!=0x4deeff || le.Uint32(b[92:])!=12 { t.Fatal("overview encoding") }
	a.Style.LabelImage = img(16,8)
	if validOverviewMarker(41,v) { t.Fatal("non-square art accepted") }
	v.Style.MapOverviewPlayer = false
	if !validOverviewMarker(41,v) || len(styleRecord(41,v))!=64 { t.Fatal("disabled overview") }
}

func TestLegendPlacementRecord(t *testing.T) {
	v := referenceTheme().Pages["5"]
	v.Map = &MapWidget{X:7,Y:15,W:86,H:69,Enabled:true}
	x, y, a := 5.0, 8.0, 0
	v.Style = &PageStyle{MapLegendX:&x,MapLegendY:&y,MapLegendFill:"#112233",MapLegendOpacity:&a}
	if !v.Style.mapAppearance(5)||v.Style.mapAppearance(41){t.Fatal("legend scope")}
	b := styleRecord(5,v)
	if len(b)!=112||le.Uint32(b[96:])!=500||le.Uint32(b[100:])!=800||le.Uint32(b[104:])!=0x112233||le.Uint32(b[108:])!=0x300{t.Fatal("legend encoding")}
	x=101
	if v.Style.mapAppearance(5){t.Fatal("invalid anchor")}
}

func TestWaypointOverviewRecord(t *testing.T) {
	v := referenceTheme().Pages["41"]
	v.Style = &PageStyle{MapOverviewWaypoint:true,MapOverviewWaypointColor:"#ffb44d"}
	b := styleRecord(41,v)
	if len(b)!=112||le.Uint32(b[80:])!=2||le.Uint32(b[96:])!=0xffb44d {t.Fatal("waypoint-only record")}
	v.Style.MapOverviewPlayer=true
	b=styleRecord(41,v)
	if le.Uint32(b[80:])!=3 {t.Fatal("combined markers")}
	if validOverviewMarker(41,v){t.Fatal("marker without image")}
}

func TestCoordinateOverviewRecord(t *testing.T) {
	v := referenceTheme().Pages["41"]
	v.Style = &PageStyle{MapOverviewBlips:true,MapOverviewCentered:true,MapOverviewBlipSize:2,MapOverviewBlipColor:"#123456",MapOverviewSpriteIDs:[]int{5,32,63}}
	b := styleRecord(41,v)
	if len(b)!=128 || le.Uint32(b[80:])!=12 || le.Uint32(b[112:])!=0x123456 || le.Uint32(b[116:])!=2 || le.Uint32(b[120:])!=32 || le.Uint32(b[124:])!=0x80000001 { t.Fatal("coordinate overview record") }
	if validOverviewMarker(41,v) { t.Fatal("missing artwork") }
	if !validOverviewSpriteIDs(v.Style.MapOverviewSpriteIDs) || validOverviewSpriteIDs([]int{41}) || validOverviewSpriteIDs([]int{5,5}) || validOverviewSpriteIDs([]int{64}) { t.Fatal("sprite list validation") }
	v.Style.MapOverviewSpriteIDs=nil
	b=styleRecord(41,v)
	if le.Uint32(b[120:])!=0xfffffffe || le.Uint32(b[124:])!=0xfffffdff { t.Fatal("default sprite mask") }
	v.Style.MapOverviewBlips=false
	v.Style.MapOverviewPlayer=true
	b=styleRecord(41,v)
	if len(b)!=128 || le.Uint32(b[80:])!=9 { t.Fatal("centered player-only record") }
	v.Style.MapOverviewCentered=false
	if len(styleRecord(41,v))!=96 { t.Fatal("legacy player record changed") }
}
