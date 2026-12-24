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

func TestNativeTable(t *testing.T) {
	if hash(nativeRaw) != baseline || len(nativeRaw) != 9944 {
		t.Fatal("native bytes")
	}
	count := 0
	for _, p := range native.Pages {
		for _, e := range p.Entries {
			if e.Action != 0 {
				count++
			}
		}
	}
	if count != 169 {
		t.Fatal(count)
	}
	if e := referenceTheme().validate(); e != nil {
		t.Fatal(e)
	}
	v := defaultTheme()
	delete(v.Pages["34"].Entries, "0")
	if v.validate() == nil {
		t.Fatal("missing slot accepted")
	}
}
func syntheticPE(t *testing.T, path string, table []byte) {
	t.Helper()
	b := make([]byte, 0x200+len(table))
	copy(b, "MZ")
	le.PutUint32(b[0x3c:], 0x80)
	copy(b[0x80:], "PE\x00\x00")
	le.PutUint16(b[0x84:], 0x14c)
	le.PutUint16(b[0x86:], 1)
	le.PutUint16(b[0x94:], 224)
	opt := 0x98
	le.PutUint16(b[opt:], 0x10b)
	le.PutUint32(b[opt+28:], 0x400000)
	le.PutUint32(b[opt+92:], 16)
	s := opt + 224
	copy(b[s:], ".data")
	le.PutUint32(b[s+8:], uint32(len(table)))
	le.PutUint32(b[s+12:], 0x4ce008)
	le.PutUint32(b[s+16:], uint32(len(table)))
	le.PutUint32(b[s+20:], 0x200)
	copy(b[0x200:], table)
	if e := os.WriteFile(path, b, 0444); e != nil {
		t.Fatal(e)
	}
}
func TestPEImport(t *testing.T) {
	d := t.TempDir()
	p := filepath.Join(d, "gta_sa.exe")
	syntheticPE(t, p, nativeRaw)
	before, _ := os.ReadFile(p)
	r, e := importSource(p)
	if e != nil || !r.Verified {
		t.Fatal(e)
	}
	after, _ := os.ReadFile(p)
	if !bytes.Equal(before, after) {
		t.Fatal("source modified")
	}
	if _, e = exportWorkspace(context.Background(), "", d, defaultTheme(), r, 640, 360); e == nil {
		t.Fatal("game destination accepted")
	}
	b := append([]byte{}, nativeRaw...)
	b[100] ^= 1
	bad := filepath.Join(d, "bad.exe")
	syntheticPE(t, bad, b)
	if _, e = peTable(bad); e == nil {
		t.Fatal("bad table accepted")
	}
}
func TestSampleTXD(t *testing.T) {
	path := os.Getenv("MENUFORGE_SAMPLE_TXD")
	if path == "" {
		t.Skip("set sample TXD path")
	}
	b, e := os.ReadFile(path)
	if e != nil {
		t.Fatal(e)
	}
	r, e := importSource(path)
	if e != nil {
		t.Fatal(e)
	}
	if len(r.Assets) != 13 || len(r.Warnings) != 0 {
		t.Fatalf("assets=%d warnings=%v", len(r.Assets), r.Warnings)
	}
	for _, a := range r.Assets {
		if a.Name == "arrow" {
			if a.Format != "DXT3" || a.Width != 64 || a.Height != 128 {
				t.Fatal(a.Name)
			}
		} else if a.Format != "DXT1" || a.Width != 128 || a.Height != 128 {
			t.Fatal(a.Name)
		}
	}
	if !bytes.Equal(r.SourceFiles[filepath.Base(path)], b) {
		t.Fatal("raw copy differs")
	}
	if d := os.Getenv("MENUFORGE_ASSET_PREVIEWS"); d != "" {
		os.MkdirAll(d, 0755)
		for _, a := range r.Assets {
			if e = os.WriteFile(filepath.Join(d, a.Name+".png"), a.PNG, 0644); e != nil {
				t.Fatal(e)
			}
		}
	}
	after, _ := os.ReadFile(path)
	if !bytes.Equal(b, after) {
		t.Fatal("source modified")
	}
}
func TestTXDCodec(t *testing.T) {
	pixels := []byte{4, 3, 2, 255, 8, 7, 6, 255}
	b := encodeTXD("page_34", 2, 1, pixels)
	if len(b) != 176 || !bytes.Equal(b[144:len(b)-24], pixels) {
		t.Fatal("TXD byte layout")
	}
	a, e := txdAssets(b, "menu.txd")
	if e != nil || len(a) != 1 {
		t.Fatal(e)
	}
	for _, n := range []int{0, 11, 12, len(b) - 1} {
		if _, e = txdAssets(b[:n], "x"); e == nil {
			t.Fatal("truncation accepted", n)
		}
	}
}
func TestDesktopExport(t *testing.T) {
	if os.Getenv("MENUFORGE_INTEGRATION") != "1" {
		t.Skip("integration disabled")
	}
	browser, e := browserPath()
	if e != nil {
		t.Fatal(e)
	}
	d := os.Getenv("MENUFORGE_EXPORT_PARENT")
	if d == "" {
		d = t.TempDir()
	}
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Minute)
	defer cancel()
	v := defaultTheme()
	p := v.Pages["34"]
	a := p.Entries["0"]
	a.Label = "Begin Journey"
	p.Entries["0"] = a
	v.Pages["34"] = p
	imp := Imported{}
	if path := os.Getenv("MENUFORGE_SAMPLE_TXD"); path != "" {
		imp, e = importSource(path)
		if e != nil {
			t.Fatal(e)
		}
	}
	dest, e := exportWorkspace(ctx, browser, d, v, imp, 640, 360)
	if e != nil {
		t.Fatal(e)
	}
	fmt.Println("exported", dest)
	b, e := os.ReadFile(filepath.Join(dest, "menu_table.bin"))
	if e != nil || !bytes.Equal(b, nativeRaw) {
		t.Fatal("roundtrip")
	}
	var m struct {
		Pages []map[string]any `json:"pages"`
	}
	b, e = os.ReadFile(filepath.Join(dest, "manifest.json"))
	if e != nil || json.Unmarshal(b, &m) != nil || len(m.Pages) != 44 {
		t.Fatal("manifest")
	}
	for i := 0; i < 44; i++ {
		f := filepath.Join(dest, fmt.Sprintf("%02d", i), "menu.txd")
		b, e = readCompiledAsset(f, packedLimit)
		if e != nil || len(b) < 168 || hash(b[144:len(b)-24]) != m.Pages[i]["pixel_sha256"] {
			t.Fatal("page", i, e)
		}
		a, e := txdAssets(b, "menu.txd")
		if e != nil || len(a) != 1 {
			t.Fatal(i, e)
		}
	}
	if _, e = exportWorkspace(ctx, browser, d, v, imp, 640, 360); e == nil {
		t.Fatal("overwrite accepted")
	}
}

func TestGXT(t *testing.T) {
	if gxtHash("123456789") != 0x340bc6d9 || gxtHash("fep_stg") != gxtHash("FEP_STG") {
		t.Fatal("JAMCRC")
	}
	chunk := func(tag string, b []byte) []byte {
		a := append([]byte(tag), 0, 0, 0, 0)
		le.PutUint32(a[4:], uint32(len(b)))
		return append(a, b...)
	}
	tabl := make([]byte, 12)
	copy(tabl, "MAIN")
	le.PutUint32(tabl[8:], 24)
	keys := make([]byte, 8)
	le.PutUint32(keys[4:], gxtHash("FEP_STG"))
	b := append([]byte{4, 0, 8, 0}, chunk("TABL", tabl)...)
	b = append(b, chunk("TKEY", keys)...)
	b = append(b, chunk("TDAT", []byte("Start Game\x00"))...)
	r, e := gxtMenuText(b)
	if e != nil || r["FEP_STG"].Label != "Start Game" || applyText(referenceTheme(), r).Pages["34"].Entries["0"].Label != "Start Game" {
		t.Fatal(r, e)
	}
	if _, e = gxtMenuText(b[:len(b)-1]); e == nil {
		t.Fatal("truncated GXT accepted")
	}
}

func TestWorkspaceImport(t *testing.T) {
	dir := t.TempDir()
	v := defaultTheme()
	if e := writeJSON(filepath.Join(dir, "theme.json"), v); e != nil {
		t.Fatal(e)
	}
	if e := write(filepath.Join(dir, "menu_table.bin"), nativeRaw); e != nil {
		t.Fatal(e)
	}
	for _, p := range native.Pages {
		d := filepath.Join(dir, fmt.Sprintf("%02d", p.ID))
		if e := os.Mkdir(d, 0755); e != nil {
			t.Fatal(e)
		}
		if e := write(filepath.Join(d, "native.json"), nativeJSON.Pages[p.ID]); e != nil {
			t.Fatal(e)
		}
		if _, e := pageHTML(p, v.Pages[fmt.Sprint(p.ID)], d); e != nil {
			t.Fatal(e)
		}
	}
	if _, e := reopenWorkspace(dir); e != nil {
		t.Fatal(e)
	}
	if e := write(filepath.Join(dir, "34", "style.css"), []byte("/* hand edit */")); e != nil {
		t.Fatal(e)
	}
	if _, e := reopenWorkspace(dir); e == nil {
		t.Fatal("silent loss of edited HTML/CSS")
	}
}

func TestKnownStockPaths(t *testing.T) {
	root := t.TempDir()
	syntheticPE(t, filepath.Join(root, "gta_sa.exe"), nativeRaw)
	for _, d := range []string{"MODELS/TXD", "DATA"} {
		if e := os.MkdirAll(filepath.Join(root, d), 0755); e != nil {
			t.Fatal(e)
		}
	}
	for _, n := range []string{"MODELS/PCBTNS.TXD", "MODELS/TXD/LOADSCS.TXD", "MODELS/FRONTEN_RANDOM.TXD"} {
		if e := os.WriteFile(filepath.Join(root, n), encodeTXD("test", 1, 1, []byte{1, 2, 3, 4}), 0444); e != nil {
			t.Fatal(e)
		}
	}
	if e := os.WriteFile(filepath.Join(root, "DATA/FONTS.DAT"), []byte("metrics"), 0444); e != nil {
		t.Fatal(e)
	}
	r, e := importSource(root)
	if e != nil {
		t.Fatal(e)
	}
	if len(r.SourceFiles) != 3 || len(r.Assets) != 2 || string(r.SourceFiles["FONTS.DAT"]) != "metrics" {
		t.Fatal(r.SourceFiles, r.Warnings)
	}
	if _, ok := r.SourceFiles["FRONTEN_RANDOM.TXD"]; ok {
		t.Fatal("unverified wildcard imported")
	}
}

func TestReferenceRoundTrip(t *testing.T) {
	root := t.TempDir()
	ref := filepath.Join(root, "reference")
	if e := os.Mkdir(ref, 0755); e != nil {
		t.Fatal(e)
	}
	data := encodeTXD("example", 1, 1, []byte{4, 3, 2, 255})
	p := filepath.Join(ref, "example.txd")
	if e := os.WriteFile(p, data, 0644); e != nil {
		t.Fatal(e)
	}
	if e := writeJSON(filepath.Join(ref, "manifest.json"), []map[string]string{{"file": "example.txd", "sha256": hash(data)}}); e != nil {
		t.Fatal(e)
	}
	r, e := reopenReferences(root)
	if e != nil || len(r.Assets) != 1 || !bytes.Equal(r.SourceFiles["example.txd"], data) {
		t.Fatal(r, e)
	}
	data[len(data)-25] ^= 1
	if e = os.WriteFile(p, data, 0644); e != nil {
		t.Fatal(e)
	}
	if _, e = reopenReferences(root); e == nil {
		t.Fatal("modified reference accepted")
	}
}
