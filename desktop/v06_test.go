package main

import (
	"bytes"
	"context"
	"encoding/json"
	"fmt"
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestAllStockSamples(t *testing.T) {
	root := os.Getenv("MENUFORGE_SAMPLE_DIR")
	if root == "" {
		t.Skip("set MENUFORGE_SAMPLE_DIR")
	}
	for i, want := range []int{13, 8, 2} {
		name := fmt.Sprintf("fronten%d.txd", i+1)
		p := filepath.Join(root, name)
		old, e := os.ReadFile(p)
		if e != nil {
			t.Fatal(e)
		}
		r, e := importSource(p)
		if e != nil || len(r.Assets) != want || len(r.Warnings) != 0 {
			t.Fatalf("%s: %v %v %d", name, e, r.Warnings, len(r.Assets))
		}
		now, e := os.ReadFile(p)
		if e != nil || !bytes.Equal(old, now) || !bytes.Equal(old, r.SourceFiles[name]) {
			t.Fatal("mutated source")
		}
		t.Log(name, want, "textures verified")
	}
}
func TestSmokeWorkspace(t *testing.T) {
	parent := os.Getenv("MENUFORGE_SMOKE_EXPORT")
	if parent == "" {
		t.Skip("set MENUFORGE_SMOKE_EXPORT")
	}
	b, e := os.ReadFile(filepath.Join("web", "example-theme.json"))
	if e != nil {
		t.Fatal(e)
	}
	var v Theme
	if e = json.Unmarshal(b, &v); e != nil {
		t.Fatal(e)
	}
	browser, e := browserPath()
	if e != nil {
		t.Fatal(e)
	}
	ctx, cancel := context.WithTimeout(context.Background(), 2*time.Minute)
	defer cancel()
	w, h := 640, 360
	if os.Getenv("MENUFORGE_HD_SAMPLE") == "1" {
		w, h = 1280, 720
	}
	dest, e := exportWorkspace(ctx, browser, parent, v, Imported{}, w, h)
	if e != nil {
		t.Fatal(e)
	}
	if _, e = reopenWorkspace(dest); e != nil {
		t.Fatal(e)
	}
	t.Log(dest)
}

func TestNativeBackgroundReference(t *testing.T) {
	root := os.Getenv("MENUFORGE_SAMPLE_DIR")
	if root == "" {
		t.Skip("set sample directory")
	}
	r, e := importSource(filepath.Join(root, "fronten2.txd"))
	if e != nil {
		t.Fatal(e)
	}
	v := applyNativeBackgrounds(referenceTheme(), r.Assets)
	if v.Pages["34"].Image == "" || v.Pages["33"].Image == "" || v.Pages["5"].Image != "" || v.Pages["38"].Image != "" {
		t.Fatal("background selection")
	}
	if v.Pages["34"].Image != v.Pages["41"].Image {
		t.Fatal("same base sprite")
	}
	if e = v.validate(); e != nil {
		t.Fatal(e)
	}
}
