package main

import (
	"context"
	"encoding/json"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"
)

func TestArtLayers(t *testing.T) {
	v := Layer{Kind: "text", Text: "<unsafe>", W: 50, H: 6, Opacity: .95, Pages: []int{41, 34}}
	th := referenceTheme()
	th.Shared = []Layer{v}
	if th.validate() != nil || len(th.page(41).Layers) != 1 || len(th.page(0).Layers) != 0 {
		t.Fatal("scope")
	}
	if strings.Contains(layerMarkup(th.Shared), "<unsafe>") {
		t.Fatal("escaping")
	}
	th.Shared[0].Color = "red;background:url(x)"
	if th.validate() == nil {
		t.Fatal("injected style")
	}
	th.Shared[0] = v
	th.Shared[0].Pages = []int{44}
	if th.validate() == nil {
		t.Fatal("bad scope")
	}
	th.Shared = make([]Layer, 65)
	if th.validate() == nil {
		t.Fatal("count")
	}
	stock, err := applyStockAppearance(referenceTheme(), syntheticStockImport(t))
	if err != nil {
		t.Fatal(err)
	}
	p := stock.page(41)
	p.Title = "Café"
	if _, err := pageHTML(native.Pages[41], p, t.TempDir()); err != nil {
		t.Fatal(err)
	}
}

func TestCompositions(t *testing.T) {
	root := os.Getenv("MENUFORGE_TEST_DIR")
	if root == "" {
		t.Skip("run tools/test_editor_ui_v21.py first")
	}
	browser, err := browserPath()
	if err != nil {
		t.Fatal(err)
	}
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Minute)
	defer cancel()
	c, close, err := openRenderer(ctx, browser, 1280, 720)
	if err != nil {
		t.Fatal(err)
	}
	defer close()
	names := []string{"metro", "range", "signal"}
	if os.Getenv("MENUFORGE_V22") == "1" {
		names = []string{"iv", "rdr", "v"}
	}
	for _, name := range names {
		b, err := os.Open(filepath.Join(root, name+".json"))
		if err != nil {
			t.Fatal(err)
		}
		var th Theme
		dec := json.NewDecoder(b)
		dec.DisallowUnknownFields()
		err = dec.Decode(&th)
		b.Close()
		if err != nil {
			t.Fatal(err)
		}
		if err = th.validate(); err != nil {
			t.Fatal(err)
		}
		doc, err := pageHTML(native.Pages[41], th.page(41), t.TempDir())
		if err != nil {
			t.Fatal(err)
		}
		_, layout, shot, err := raster(c, doc, native.Pages[41], 1280, 720)
		if err != nil || len(layout) != 24+7*20 {
			t.Fatalf("%s: %v layout %d", name, err, len(layout))
		}
		if err = os.WriteFile(filepath.Join(root, name+".png"), shot, 0644); err != nil {
			t.Fatal(err)
		}
		if os.Getenv("MENUFORGE_V22") != "1" && len(th.Shared) != 4 {
			t.Fatal("missing shared trim")
		}
		{
			dir := t.TempDir()
			if os.Getenv("MENUFORGE_V22") == "1" {
				dir = filepath.Join(root, name)
				if err := os.MkdirAll(dir, 0755); err != nil {
					t.Fatal(err)
				}
			}
			dest, err := exportWorkspace(ctx, browser, dir, th, Imported{}, 640, 360)
			if err != nil {
				t.Fatal(err)
			}
			reopened, err := reopenWorkspace(dest)
			if err != nil || len(reopened.Shared) != len(th.Shared) || len(reopened.page(41).Layers) != len(th.page(41).Layers) {
				t.Fatal("roundtrip", err)
			}
		}
	}
}
