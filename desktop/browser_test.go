package main

import (
	"os"
	"path/filepath"
	"testing"
)

func TestBrowserPortableAndAlternateLocations(t *testing.T) {
	root := t.TempDir()
	app := filepath.Join(root, "editor")
	base := filepath.Join(root, "Program Files")
	p := filepath.Join(app, "browser", "chrome-win64", "chrome.exe")
	if e := os.MkdirAll(filepath.Dir(p), 0700); e != nil {
		t.Fatal(e)
	}
	if e := os.WriteFile(p, []byte("fixture"), 0700); e != nil {
		t.Fatal(e)
	}
	if got := firstBrowser(browserCandidates([]string{base}, app)); got != p {
		t.Fatalf("portable: %q", got)
	}
	q := filepath.Join(base, "BraveSoftware", "Brave-Browser", "Application", "brave.exe")
	if e := os.MkdirAll(filepath.Dir(q), 0700); e != nil {
		t.Fatal(e)
	}
	if e := os.WriteFile(q, []byte("fixture"), 0700); e != nil {
		t.Fatal(e)
	}
	if e := os.Remove(p); e != nil {
		t.Fatal(e)
	}
	if got := firstBrowser(browserCandidates([]string{base}, app)); got != q {
		t.Fatalf("alternate: %q", got)
	}
	if got := firstBrowser([]string{root, `"` + q + `"`}); got != q {
		t.Fatalf("registry-like: %q", got)
	}
	t.Setenv("HUDIMIZER_BROWSER", `"`+q+`"`)
	if got, e := browserPath(); e != nil || got != q {
		t.Fatalf("explicit: %q %v", got, e)
	}
	t.Setenv("HUDIMIZER_BROWSER", filepath.Join(root, "missing.exe"))
	if _, e := browserPath(); e == nil {
		t.Fatal("invalid override ignored")
	}
}
