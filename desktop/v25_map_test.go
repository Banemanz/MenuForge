package main

import (
	"strings"
	"testing"
)

func TestStaticMapTileHeight(t *testing.T) {
	th := referenceTheme()
	p := th.Pages["41"]
	a := p.Entries["2"]
	a.X, a.Y, a.W = 62, 18, 32
	a.Style = &EntryStyle{ButtonHeight: 60}
	p.Entries["2"] = a
	th.Pages["41"] = p
	if err := th.validate(); err != nil {
		t.Fatal(err)
	}
	if !strings.Contains(entryCSS(a), "height:60%;") {
		t.Fatal("missing explicit height")
	}
	a.Style.ButtonHeight = 90
	p.Entries["2"] = a
	if th.validate() == nil {
		t.Fatal("out of bounds tile accepted")
	}
	p = th.Pages["3"]
	for k, a := range p.Entries {
		a.Style = &EntryStyle{ButtonHeight: 10}
		p.Entries[k] = a
		break
	}
	th = referenceTheme()
	th.Pages["3"] = p
	if th.validate() == nil {
		t.Fatal("live height accepted")
	}
}
