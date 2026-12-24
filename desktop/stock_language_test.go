package main

import (
	"os"
	"path/filepath"
	"testing"
)

func TestStockLanguagePaths(t *testing.T) {
	root := t.TempDir()
	dir := filepath.Join(root, "TeXt")
	if err := os.Mkdir(dir, 0700); err != nil {
		t.Fatal(err)
	}
	file := filepath.Join(dir, "French.GXT")
	if err := os.WriteFile(file, nil, 0600); err != nil {
		t.Fatal(err)
	}
	if got, err := stockGXT(root, "french"); err != nil || got != file {
		t.Fatal(got, err)
	}
	for _, lang := range []string{"../French", "unknown", ""} {
		if _, err := stockGXT(root, lang); err == nil {
			t.Fatal(lang)
		}
	}
	if err := os.Symlink(t.TempDir(), filepath.Join(dir, "american.gxt")); err == nil {
		if _, err := stockGXT(root, "american"); err == nil {
			t.Fatal("accepted external link")
		}
	}
	if _, err := os.Stat(filepath.Join(dir, "french.gxt")); os.IsNotExist(err) {
		if err := os.WriteFile(filepath.Join(dir, "french.gxt"), nil, 0600); err != nil {
			t.Fatal(err)
		}
		if _, err := stockGXT(root, "french"); err == nil {
			t.Fatal("ambiguous source")
		}
	}
}
