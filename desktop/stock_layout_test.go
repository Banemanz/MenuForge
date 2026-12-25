package main

import (
	"context"
	"os"
	"strings"
	"testing"
	"time"
)

func TestStockLayoutExport39(t *testing.T) {
	if os.Getenv("MENUFORGE_STOCK_LAYOUT") != "1" {
		t.Skip("synthetic stock layout export disabled")
	}
	browser, err := browserPath()
	if err != nil {
		t.Fatal(err)
	}
	th, _ := stockPresentation(referenceTheme(), nil)
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Minute)
	defer cancel()
	path, err := exportWorkspace(ctx, browser, t.TempDir(), th, Imported{}, 640, 360)
	if err != nil {
		t.Fatal(err)
	}
	got, err := reopenWorkspace(path)
	if err != nil {
		t.Fatal(err)
	}
	for _, k := range []string{"0", "3", "4", "7", "9", "10", "16", "26", "27", "33", "39", "40"} {
		for slot, entry := range th.Pages[k].Entries {
			b := got.Pages[k].Entries[slot]
			if entry.X != b.X || entry.Y != b.Y || entry.W != b.W {
				t.Fatal(k, slot)
			}
		}
	}
}

func TestStock42(t *testing.T) {
	th, _ := stockPresentation(referenceTheme(), nil)
	opts := th.Pages["33"].Entries
	if opts["0"].X != 2.8125 || opts["1"].Y != 182.0*100/448 || opts["4"].X != 76.5625 || opts["4"].Style.Align != "left" {
		t.Fatal(opts)
	}
	s := th.Pages["5"].Style
	if !s.GPS || s.DrivingWidth != 3 || s.RouteColor == "" {
		t.Fatal("missing stock GPS")
	}
}

func TestStock43(t *testing.T) {
	if !strings.Contains(defaultINI, "\nDrivingGPS=2\n") || !strings.Contains(defaultINI, "\nRoadRouting=1\n") {
		t.Fatal("stock radar defaults")
	}
	orig := referenceTheme()
	prompt := orig.Pages["7"].Entries["0"]
	th, _ := stockPresentation(orig, nil)
	rows := th.Pages["7"].Entries
	if rows["0"].Y != prompt.Y || rows["1"].Y != 150.0*100/448 || rows["11"].Y != 350.0*100/448 || rows["2"].Style.Align != "center" {
		t.Fatal("mission pack anchors", rows)
	}
}

func TestFileFooters44(t *testing.T) {
	th, _ := stockPresentation(referenceTheme(), nil)
	for k, x := range map[string]float64{"9": 490, "10": 490, "16": 470} {
		a := th.Pages[k].Entries["9"]
		if a.X+a.W/2 != x*100/640 || a.Y != 38000.0/448 || a.Style.Align != "center" || a.X+a.W > 100 {
			t.Fatal(k, a)
		}
	}
}
