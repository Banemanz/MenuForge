package main

import "testing"

func radarExample() *PageStyle {
	a := 0
	return &PageStyle{MapIconOpacity: &a, MapLegendHidden: []int{1, 31, 32, 63},
		MapLegendIcon: &RadarStyle{85, 60, "#1144ee"},
		MapRadarIcons: map[string]RadarStyle{"41": {150, 90, "#112233"}, "63": {50, 0, "#000000"}}}
}
func TestRadarStyle(t *testing.T) {
	v := referenceTheme().Pages["5"]
	v.Map = &MapWidget{X: 7, Y: 15, W: 86, H: 69, Enabled: true}
	v.Style = radarExample()
	s := v.Style
	if !s.mapAppearance(5) || s.mapAppearance(41) {
		t.Fatal("page guard")
	}
	b := styleRecord(5, v)
	if len(b) != 656 {
		t.Fatal(len(b))
	}
	for off, want := range map[int]uint32{112: 0xffffff, 128: 0, 132: 0x80000002, 136: 0x80000001, 140: 85, 144: 60, 148: 0x1144ee, 472: 150 | 90<<8, 476: 0x112233, 648: 50, 652: 0} {
		if le.Uint32(b[off:]) != want {
			t.Fatal(off)
		}
	}
	for _, key := range []string{"01", "0", "64", "-1", "4.1"} {
		s.MapRadarIcons[key] = *s.MapLegendIcon
		if s.mapAppearance(5) {
			t.Fatal(key)
		}
		delete(s.MapRadarIcons, key)
	}
	for _, bad := range [][]int{{0}, {64}, {3, 3}, {-1}} {
		s.MapLegendHidden = bad
		if s.mapAppearance(5) {
			t.Fatal(bad)
		}
	}
	s.MapLegendHidden = nil
	for _, bad := range []RadarStyle{{49, 0, "#ffffff"}, {201, 0, "#ffffff"}, {100, -1, "#ffffff"}, {100, 101, "#ffffff"}, {100, 100, "bad"}} {
		s.MapLegendIcon = &bad
		if s.mapAppearance(5) {
			t.Fatal(bad)
		}
	}
}
