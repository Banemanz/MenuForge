package main

import "testing"

func TestNavigationAndReadout38(t *testing.T) {
	v := referenceTheme().Pages["34"]
	a := &ElementMotion{Click: 2, Source: 11, Effect: 8, Period: 1000, Scale: 100, Opacity: 100}
	v.Layers = []Layer{{Animation: a, Front: true}}
	if !v.validSprites(34) {
		t.Fatal("valid alias")
	}
	b := links(v, spriteIDs(v))
	if linkVersion(b) != '4' || linkVersion([]byte{0, 12, 135, 0}) != '3' || len(b) != 4 || b[1] != 43 || b[2] != 8 {
		t.Fatal(b)
	}
	a.Effect = 9
	if !v.validSprites(34) || v.validSprites(9) {
		t.Fatal("navigation scope")
	}
	a.Click = 13
	if v.validSprites(34) {
		t.Fatal("slot overflow")
	}
}
func TestStockRows38(t *testing.T) {
	th, _ := stockPresentation(referenceTheme(), nil)
	if err := th.validate(); err != nil {
		t.Fatal(err)
	}
	for _, k := range []string{"9", "10", "16"} {
		a := th.Pages[k].Entries["1"]
		if a.X != 12.5 || a.Y != 15000.0/448 || !a.Style.NoFill {
			t.Fatal(k, a)
		}
	}
	if th.Pages["2"].Entries["0"].Y != 41000.0/448 {
		t.Fatal("brief")
	}
}
