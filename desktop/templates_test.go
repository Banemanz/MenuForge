package main

import (
	"strings"
	"testing"
)

func TestTemplates39(t *testing.T) {
	for _, s := range []string{"{invalid}", "{", "a\nb", strings.Repeat("x", 65)} {
		var p templatePlan
		if p.compile(s) {
			t.Fatal(s)
		}
	}
	var plan templatePlan
	if !plan.compile("{{{clock} {slot} {value} €€") || plan.rows[1] != '{' || plan.rows[2] != 4 || plan.glyphs[128] != "€" || plan.glyphs[129] != "" {
		t.Fatal(plan.rows)
	}
	th, _ := stockPresentation(referenceTheme(), nil)
	for _, k := range []string{"3", "4", "27"} {
		v := th.Pages[k]
		if v.Entries["0"].X != 57.0*100/640 || v.Entries["1"].Y <= v.Entries["0"].Y {
			t.Fatal(k)
		}
	}
	v := th.Pages["4"]
	a := &ElementMotion{Period: 1000, Scale: 100, Click: 5, Template: "HP {health}%"}
	v.Layers = []Layer{{Animation: a, Front: true}}
	if !v.validSprites(4) {
		t.Fatal("subtitles rejected")
	}
	a.Click = 1
	if v.validSprites(4) {
		t.Fatal("slider allowed")
	}
}
