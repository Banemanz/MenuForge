package main

import (
	"os"
	"path/filepath"
	"testing"
)

func TestWorkspaceSaveLock(t *testing.T) {
	root := t.TempDir()
	release, err := acquireWorkspaceSave(root)
	if err != nil {
		t.Fatal(err)
	}
	defer func() { if release != nil { release() } }()
	if second, err := acquireWorkspaceSave(root); err == nil {
		second()
		t.Fatal("concurrent save accepted")
	}
	release()
	release = nil
	if _, err := os.Stat(filepath.Join(root, ".hudimizer-save.lock")); !os.IsNotExist(err) {
		t.Fatal("lock was not removed", err)
	}
	next, err := acquireWorkspaceSave(root)
	if err != nil {
		t.Fatal(err)
	}
	defer next()
}

func TestExportAIGuides(t *testing.T) {
	root := t.TempDir()
	if err := exportAIGuides(root); err != nil {
		t.Fatal(err)
	}
	for _, name := range []string{"README.md", "MODEL.md"} {
		data, err := os.ReadFile(filepath.Join(root, "For AI HTML", name))
		if err != nil || len(data) < 100 {
			t.Fatal(name, err)
		}
	}
}
