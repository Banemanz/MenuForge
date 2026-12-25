package main

import (
	"strings"
	"testing"
)

func TestTemplates39(t *testing.T) {
	for _, s := range []string{"{invalid}", "{", "a\nb\nc\nd\ne", strings.Repeat("x", 65)} {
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

func TestCaptionCompatibility40(t *testing.T) {
	a := &ElementMotion{Template: "{health}%", Period: 1000, Scale: 100, Click: 3}
	v := referenceTheme().Pages["3"]
	v.Layers = []Layer{{Animation: a, Front: true}}
	if !v.validSprites(3) {
		t.Fatal("radio EQ")
	}
	plan, err := planFor(v, []int{256})
	if err != nil || plan.styled || len(plan.rows) != 3 {
		t.Fatal("legacy", err)
	}
	a.Template = "a\nb\nc\nd"
	a.Align = "left"
	a.Ink = "#112233"
	plan, err = planFor(v, []int{256})
	if err != nil || !plan.styled || le.Uint32(plan.rows[8:]) != 0x01112233 {
		t.Fatal("style", err)
	}
	a.Align = "invalid"
	if v.validSprites(3) {
		t.Fatal("alignment")
	}
	a.Align = "right"
	a.Ink = "not a colour"
	if v.validSprites(3) {
		t.Fatal("color")
	}
}

func TestRichLabels41(t *testing.T) {
	a := &ElementMotion{Template: "{accent}{bold}{value}%{reset}", Period: 1000, Scale: 100, Click: 1, Order: 1, Accent: "#aabbcc"}
	v := referenceTheme().Pages["34"]
	v.Layers = []Layer{{Animation: a, Front: true}}
	p, err := planFor(v, []int{256})
	if err != nil || !p.rich || !p.styled || le.Uint32(p.extras) != 0x01aabbcc || p.rows[1] != 9 || p.rows[2] != 11 || p.rows[5] != 12 {
		t.Fatal("bad rich label", err)
	}
	a.Template = ""
	p, err = planFor(v, []int{256})
	if err != nil || !p.rich || len(p.rows) != 0 || len(p.extras) != 4 {
		t.Fatal("focus-only alias")
	}
	a.Order = 13
	a.Template = "{italic}{dim}{clock}{reset}"
	p, err = planFor(v, []int{256})
	if err != nil || p.extras[3] != 13 || p.rows[1] != 13 || p.rows[2] != 14 {
		t.Fatal("spatial and styling", err)
	}
	a.Template = ""
	a.Order = 14
	if v.validSprites(34) {
		t.Fatal("order overflow")
	}
	a.Order = 0
	a.Accent = ""
	p, err = planFor(v, []int{256})
	if err != nil || p.rich || len(p.extras) != 0 {
		t.Fatal("legacy alias")
	}
}
