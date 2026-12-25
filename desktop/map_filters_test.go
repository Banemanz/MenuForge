package main

import "testing"

func TestMapFilters37(t *testing.T) {
	v := defaultTheme().Pages["5"]
	zero, pct := 0, 85
	s := &PageStyle{MapRadarHidden: []int{1, 31, 32, 63}, MapLegendHidden: []int{2}, GPS: true, RouteEdge: &zero, RouteOpacity: &pct, RouteOutline: "#345678"}
	v.Style = s
	b := styleRecord(5, v)
	if !s.mapAppearance(5) || len(b) != 688 || le.Uint32(b[672:]) != 0x80000002 || le.Uint32(b[676:]) != 0x80000001 || le.Uint32(b[680:]) != 0x345678 || le.Uint32(b[684:]) != 85<<8 {
		t.Fatal(len(b), s)
	}
	for _, ids := range [][]int{{0}, {64}, {-1}, {1, 1}} {
		s.MapRadarHidden = ids
		if s.mapAppearance(5) {
			t.Fatal(ids)
		}
	}
	s.MapRadarHidden = nil
	pct = 101
	if s.mapAppearance(5) {
		t.Fatal("opacity")
	}
	pct = 0
	zero = 6
	if s.mapAppearance(5) {
		t.Fatal("edge")
	}
}
