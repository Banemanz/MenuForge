package main

import (
	"context"
	"os"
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
	for _, k := range []string{"0", "3", "4", "26", "27", "33", "39", "40"} {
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
