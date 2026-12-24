package main

import (
	"context"
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestBriefAndContentRoles(t *testing.T) {
	v := referenceTheme().Pages["2"]
	p := native.Pages[2]
	v.BriefBlocks = defaultBriefBlocks()
	v.BriefBlocks[0].Font = "serif"
	v.BriefBlocks[0].Color = "#c0ffee"
	v.BriefBlocks[0].Align = "center"
	v.BriefBlocks[0].Leading = 150
	v.BriefBlocks[1].Text = "First line\nSecond line"
	v.BriefBlocks[1].Font = "mono"
	if !briefValid(v.BriefBlocks, 2, nil) {
		t.Fatal("valid blocks rejected")
	}
	req, rec := atlasPlan(p, v)
	if len(req.Extra) != 4 || req.Extra[0].Style.Color != 0xffc0ffee || req.Extra[0].Style.Align != 1 || req.Extra[0].Leading != 150 || req.Extra[1].Style.LabelImage == 0 || !req.Images[req.Extra[1].Style.LabelImage-1].Wrap {
		t.Fatal("brief style / wrapping not wired")
	}
	h := len(req.Fonts)*192 + (len(req.Images)+3)/4*128
	meta := atlasHeader(p, v, req, rec, h)
	if le.Uint32(meta[28:]) != 4 || len(meta) != 48+27*32+4*52 {
		t.Fatal("extended atlas records")
	}
	bad := append([]BriefBlock(nil), v.BriefBlocks...)
	bad[1].Y = bad[0].Y
	if briefValid(bad, 2, nil) || briefValid(v.BriefBlocks, 3, nil) {
		t.Fatal("invalid brief accepted")
	}
	for _, id := range []int{0, 5, 38} {
		p := native.Pages[id]
		v := referenceTheme().Pages[itoa16(id)]
		v.ContentRoles = make([]ContentTextRole, roleCount(id))
		v.ContentRoles[1] = ContentTextRole{Font: "mono", Color: "#112233", Size: 2}
		if !rolesValid(v.ContentRoles, id, nil) {
			t.Fatal("role validation")
		}
		req, _ := atlasPlan(p, v)
		if len(req.Extra) != roleCount(id) || req.Extra[1].Style.Color != 0xff112233 || req.Extra[1].Style.Font == 0 {
			t.Fatal("role not compiled")
		}
	}
	if os.Getenv("MENUFORGE_INTEGRATION") == "1" {
		browser, e := browserPath()
		if e != nil {
			t.Fatal(e)
		}
		ctx, cancel := context.WithTimeout(context.Background(), time.Minute)
		defer cancel()
		c, close, e := openRenderer(ctx, browser, 640, 360)
		if e != nil {
			t.Fatal(e)
		}
		defer close()
		dir := t.TempDir()
		if e = textAtlas(c, p, v, dir); e != nil {
			t.Fatal(e)
		}
		if _, e = os.Stat(filepath.Join(dir, "text.txd")); e != nil {
			t.Fatal(e)
		}
	}
}
func itoa16(i int) string {
	if i == 0 {
		return "0"
	}
	if i == 5 {
		return "5"
	}
	return "38"
}
