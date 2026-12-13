package main

import (
	"archive/zip"
	"bytes"
	"context"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"testing"
)

func browserZip(t *testing.T, extra string) []byte {
	t.Helper()
	var b bytes.Buffer
	z := zip.NewWriter(&b)
	for _, n := range []string{"chrome-win/chrome.exe", "chrome-win/chrome.dll", "chrome-win/icudtl.dat", extra} {
		if n == "" {
			continue
		}
		w, e := z.Create(n)
		if e != nil {
			t.Fatal(e)
		}
		w.Write([]byte("fixture"))
	}
	if e := z.Close(); e != nil {
		t.Fatal(e)
	}
	return b.Bytes()
}
func TestPortableProvision(t *testing.T) {
	var requests int
	data := browserZip(t, "")
	s := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		requests++
		switch r.URL.Path {
		case "/LAST_CHANGE":
			w.Write([]byte("1234567\n"))
		case "/1234567/chrome-win.zip":
			w.Write(data)
		default:
			http.NotFound(w, r)
		}
	}))
	defer s.Close()
	root := t.TempDir()
	p, e := installPortable(context.Background(), s.Client(), root, s.URL)
	if e != nil || p != portableExe(root) || !portableReady(root) {
		t.Fatal(p, e)
	}
	if _, e = installPortable(context.Background(), s.Client(), root, s.URL); e != nil || requests != 2 {
		t.Fatal(requests, e)
	}
	b, _ := os.ReadFile(filepath.Join(root, "chromium", "revision.txt"))
	if string(b) != "1234567\n" {
		t.Fatal(string(b))
	}
}
func TestPortableRejectUnsafe(t *testing.T) {
	for _, name := range []string{"chrome-win/../outside", "chrome-win/CHROME.EXE", "chrome-win/NUL.txt", "chrome-win/a:stream"} {
		t.Run(name, func(t *testing.T) {
			data := browserZip(t, name)
			root := t.TempDir()
			p := filepath.Join(root, "bad.zip")
			os.WriteFile(p, data, 0600)
			if unpackPortable(p, filepath.Join(root, "out")) == nil {
				t.Fatal("accepted unsafe entry")
			}
		})
	}
}
func TestPortableInterrupted(t *testing.T) {
	s := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path == "/LAST_CHANGE" {
			w.Write([]byte("1234567"))
			return
		}
		w.Write([]byte("not zip"))
	}))
	defer s.Close()
	root := t.TempDir()
	if _, e := installPortable(context.Background(), s.Client(), root, s.URL); e == nil || portableReady(root) {
		t.Fatal("accepted broken archive")
	}
	ents, _ := os.ReadDir(root)
	if len(ents) != 0 {
		t.Fatal("staging left behind")
	}
}
