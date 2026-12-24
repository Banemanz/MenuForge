package main

import (
	"os"
	"path/filepath"
	"testing"
)

func TestSpriteValidation(t *testing.T) {
	s := radarExample()
	s.MapLegendScale = 150
	s.RadarArt = map[string]string{"41": testMapPNG(16, 16)}
	v := VisualPage{Style: s, Map: &MapWidget{X: 5, Y: 10, W: 80, H: 70, Enabled: true}}
	b := styleRecord(5, v)
	if len(b) != 660 || le.Uint32(b[656:]) != 150 || !v.validSprites(5) || v.validSprites(1) {
		t.Fatal("bad map scope")
	}
	for _, p := range []int{-1, 1, 49, 176, 501} {
		s.MapLegendScale = p
		if s.mapAppearance(5) {
			t.Fatal(p)
		}
	}
	for _, bad := range []string{"", testMapPNG(17, 16), testMapPNG(257, 257)} {
		s.RadarArt["41"] = bad
		if v.validSprites(5) {
			t.Fatal("invalid image")
		}
	}
	a := &ElementMotion{Period: 2000, Scale: 100, Opacity: 100}
	v = VisualPage{Layers: []Layer{{Front: true, Animation: a}}}
	if !v.validSprites(1) || v.validSprites(5) {
		t.Fatal("animation scope")
	}
	a.Period = 249
	if v.validSprites(1) {
		t.Fatal("accepted too fast")
	}
}
func checkSpriteExport(t *testing.T, path string, got Theme) {
	t.Helper()
	for _, name := range []string{"01", "05"} {
		dir := filepath.Join(path, name)
		b, e := readCompiledAsset(filepath.Join(dir, "sprites.mfq"), packedLimit)
		if e != nil {
			t.Fatal(e)
		}
		if name == "01" {
			if le.Uint32(b[24:]) != 2 || le.Uint32(b[64:]) != 1500 || le.Uint32(b[112:]) != 3000 {
				t.Fatal("layer timings")
			}
			if le.Uint32(b[40:]) != 32 || le.Uint32(b[44:]) != 18 {
				t.Fatal("isolated raster", le.Uint32(b[40:]), le.Uint32(b[44:]))
			}
			for _, asset := range []string{"menu.txd", "overlay.txd", "scene.txd"} {
				tex, e := readCompiledAsset(filepath.Join(dir, asset), packedLimit)
				if e != nil || le.Uint32(tex[144+4*(640*8+78):]) == 0xff0000ff {
					t.Fatal("animated pixels baked twice", asset)
				}
			}
		} else {
			if got.Pages["5"].Style.RadarArt["41"] != testMapPNG(32, 32) {
				t.Fatal("art changed")
			}
			if le.Uint32(b[28:]) != 41 || le.Uint32(b[76+4*(le.Uint32(b[8:])+1):]) != 0x80112233 {
				t.Fatal("straight alpha BGRA")
			}
		}
		if dest := os.Getenv("MENUFORGE_SPRITE_FIXTURES"); dest != "" {
			if e := os.WriteFile(filepath.Join(dest, name+".mfq"), b, 0600); e != nil {
				t.Fatal(e)
			}
		}
	}
	bad := filepath.Join(path, "05", "sprites.mfq")
	if e := os.WriteFile(bad, []byte("bad"), 0600); e != nil {
		t.Fatal(e)
	}
	if _, e := reopenWorkspace(path); e == nil {
		t.Fatal("tampered sprite accepted")
	}
}

func TestTimelineAndMapModes(t *testing.T) {
	a := &ElementMotion{Period: 1000, Scale: 100, Opacity: 100, Trigger: -1, Keys: []MotionKey{{0, 0, 0, 100, 100}, {70, 5, -5, 300, 0}, {100, 0, 0, 100, 100}}}
	v := referenceTheme().Pages["1"]
	v.Layers = []Layer{{Front: true, Animation: a}}
	if _, ok := v.Entries["0"]; !ok {
		t.Fatal("missing button fixture")
	}
	if !v.validSprites(1) || timelines(v, []int{256})[0] != 17 {
		t.Fatal("valid held animation")
	}
	for _, trigger := range []int{-14, 14, 255} {
		a.Trigger = trigger
		if v.validSprites(1) {
			t.Fatal("invalid trigger")
		}
	}
	a.Trigger = 1
	for _, at := range []int{-1, 0, 100, 101} {
		a.Keys[1].At = at
		if a.valid() {
			t.Fatal("invalid timeline")
		}
	}
	s := &PageStyle{MainArt: testMapPNG(64, 64), FullMap: true, GPS: true, ButtonPulse: true}
	v = VisualPage{Map: &MapWidget{W: 70, H: 60, Enabled: true}, Style: s}
	b := styleRecord(5, v)
	if len(b) != 664 || le.Uint32(b[660:]) != 7 || le.Uint32(b[76:]) != 1<<31 || s.mapAppearance(41) || !s.mapAppearance(5) {
		t.Fatal("map or button mode encoding")
	}
	s.MainArt = testMapPNG(5, 7)
	if s.mapAppearance(5) {
		t.Fatal("non-square world map")
	}
}
