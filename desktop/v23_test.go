package main

import (
	"context"
	"errors"
	"os"
	"path/filepath"
	"testing"
)

func TestReplaceGenerated(t *testing.T) {
	parent := t.TempDir()
	root, stage := filepath.Join(parent, "menuforge"), filepath.Join(parent, "stage")
	for _, d := range []string{root, stage} {
		if err := os.Mkdir(d, 0755); err != nil {
			t.Fatal(err)
		}
		for _, name := range []string{"index.html", "theme.json", "MenuForge.ini", "MenuForgeEditor.exe"} {
			if err := os.WriteFile(filepath.Join(d, name), []byte(d), 0644); err != nil {
				t.Fatal(err)
			}
		}
	}
	check := func(d, name, want string) {
		b, e := os.ReadFile(filepath.Join(d, name))
		if e != nil || string(b) != want {
			t.Fatal(d, name, e)
		}
	}
	n := 0
	if _, e := replaceGenerated(root, stage, func(from, to string) error {
		n++
		if n == 4 {
			return errors.New("locked")
		}
		return os.Rename(from, to)
	}); e == nil || n != 4 {
		t.Fatal(n, e)
	}
	for _, d := range []string{root, stage} {
		check(d, "index.html", d)
		check(d, "theme.json", d)
	}
	backup, e := replaceGenerated(root, stage, os.Rename)
	if e != nil {
		t.Fatal(e)
	}
	check(backup, "theme.json", root)
	check(root, "theme.json", stage)
	check(root, "MenuForge.ini", root)
	check(root, "MenuForgeEditor.exe", root)
}
func TestSaveCopy(t *testing.T) {
	fixture := os.Getenv("MENUFORGE_SAVE_FIXTURE")
	if fixture == "" {
		t.Skip("set fixture to a sample workspace")
	}
	root := filepath.Join(t.TempDir(), "menuforge")
	if e := os.CopyFS(root, os.DirFS(fixture)); e != nil {
		t.Fatal(e)
	}
	dest, e := bindSaveTarget(root)
	if e != nil {
		t.Fatal(e)
	}
	b, e := browserPath()
	if e != nil {
		t.Fatal(e)
	}
	th, e := reopenWorkspace(root)
	if e != nil {
		t.Fatal(e)
	}
	a, m := th.Pages["3"], th.Pages["5"]
	a.Radio = &MapWidget{75, 18, 22, 67, true}
	m.Map = &MapWidget{22, 15, 60, 60, true}
	th.Pages["3"], th.Pages["5"] = a, m
	backup, e := saveWorkspace(context.Background(), b, dest, th, Imported{})
	if e != nil {
		t.Fatal(e)
	}
	if dest.check() == nil {
		t.Fatal("stale revision accepted")
	}
	if _, e = reopenWorkspace(backup); e != nil {
		t.Fatal(e)
	}
	updated, e := reopenWorkspace(root)
	if e != nil || *updated.Pages["3"].Radio != *a.Radio || *updated.Pages["5"].Map != *m.Map {
		t.Fatal("lost layout", e)
	}
}
