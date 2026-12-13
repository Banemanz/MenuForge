package main

import "testing"

func TestV20(t *testing.T) {
	v := referenceTheme().Pages["38"]
	v.KeyRows = make([]KeyRowStyle, 53)
	a := v.KeyRows
	a[0].Slot = 2
	if keyRowsValid(a, 38, nil) {
		t.Fatal("duplicate")
	}
	a[1].Slot = 1
	a[0].Columns = [4]int{-16, 0, 16, 5}
	a[0].LabelX = -30
	if !keyRowsValid(a, 38, nil) {
		t.Fatal("permutation")
	}
	req, _ := atlasPlan(native.Pages[38], v)
	if req.Extra[4].Rect != [4]uint32{2, 98} || req.Extra[5].Rect != [4]uint32{112, 0, 144, 133} {
		t.Fatal("geometry")
	}
	a[28].Slot = 26
	if keyRowsValid(a, 38, nil) {
		t.Fatal("vehicle range")
	}
	v.Style = &PageStyle{FadeMS: 250, FadeCurve: "smooth"}
	if le.Uint32(styleRecord(38, v)[12:]) != 65536+250 {
		t.Fatal("curve")
	}
	for i := 0; i < 47; i++ {
		s, ok := decodeMenuLabel([]byte{byte(128 + i)})
		if !ok || stockIndex([]rune(s)[0]) != 96+i {
			t.Fatal("glyph", i)
		}
	}
	if _, ok := decodeMenuLabel([]byte{175}); ok {
		t.Fatal("unknown code")
	}
	theme, err := applyStockAppearance(referenceTheme(), syntheticStockImport(t))
	if err != nil {
		t.Fatal(err)
	}
	if _, err = stockText(theme.StockFonts["stock_menu"], "Café", "#ffffff"); err != nil {
		t.Fatal(err)
	}
}
