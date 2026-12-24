package main

import (
	"bytes"
	"context"
	"fmt"
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestImportedVanillaWorkspace(t *testing.T) {
	root := os.Getenv("MENUFORGE_SAMPLE_DIR")
	if root == "" || os.Getenv("MENUFORGE_INTEGRATION") != "1" {
		t.Skip("sample integration disabled")
	}
	game := t.TempDir()
	models := filepath.Join(game, "models")
	if e := os.Mkdir(models, 0755); e != nil {
		t.Fatal(e)
	}
	exe := filepath.Join(game, "gta_sa.exe")
	syntheticPE(t, exe, nativeRaw)
	for i := 1; i <= 3; i++ {
		n := fmt.Sprintf("fronten%d.txd", i)
		b, e := os.ReadFile(filepath.Join(root, n))
		if e != nil {
			t.Fatal(e)
		}
		if e = os.WriteFile(filepath.Join(models, n), b, 0444); e != nil {
			t.Fatal(e)
		}
	}
	imp, e := importSource(game)
	if e != nil || !imp.Verified || len(imp.Assets) != 23 {
		t.Fatal(e, len(imp.Assets))
	}
	theme := applyNativeBackgrounds(applyText(referenceTheme(), imp.Text), imp.Assets)
	// Exercise the exact import -> edit -> export path reported by user.
	v := theme.Pages["41"]
	a := v.Entries["0"]
	a.Label = "Return to San Andreas"
	v.Entries["0"] = a
	theme.Pages["41"] = v
	browser, e := browserPath()
	if e != nil {
		t.Fatal(e)
	}
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Minute)
	defer cancel()
	parent := os.Getenv("MENUFORGE_V09_IMPORT_EXPORT")
	if parent == "" {
		parent = t.TempDir()
	}
	out, e := exportWorkspace(ctx, browser, parent, theme, imp, 640, 360)
	if e != nil {
		t.Fatal(e)
	}
	raw, e := os.ReadFile(filepath.Join(out, "menu_table.bin"))
	if e != nil || !bytes.Equal(raw, nativeRaw) {
		t.Fatal("export table differs")
	}
	reopened, e := reopenWorkspace(out)
	if e != nil || reopened.Pages["41"].Entries["0"].Label != a.Label {
		t.Fatal(e, "reopen")
	}
	restored, e := reopenReferences(out)
	if e != nil || len(restored.Assets) != 23 {
		t.Fatal(e, "references")
	}
	for _, p := range native.Pages {
		if !nativeBackground(p.ID) {
			continue
		}
		d := filepath.Join(out, fmt.Sprintf("%02d", p.ID))
		b, e := os.ReadFile(filepath.Join(d, "background.sfm"))
		if e != nil || len(b) != 24 || le.Uint32(b[16:]) != 0 {
			t.Fatal(p.ID, "background layout", e)
		}
		b, e = readCompiledAsset(filepath.Join(d, "background.txd"), packedLimit)
		if e != nil {
			t.Fatal(e)
		}
		a, e := txdAssets(b, "background.txd")
		if e != nil || len(a) != 1 {
			t.Fatal(e)
		}
	}
	for n, b := range imp.SourceFiles {
		got, e := os.ReadFile(filepath.Join(models, n))
		if e != nil || !bytes.Equal(got, b) {
			t.Fatal("stock modified", n, e)
		}
	}
	t.Log("verified import, edit, 44-page export, background layers and reopen:", out)
}
