package main

import (
	"bytes"
	"errors"
	"fmt"
	"image"
	"image/color"
	"image/png"
	"os"
	"path/filepath"
	"strconv"
	"strings"
)

// One frame per element. The runtime interpolates between the authored
// geometry and the target, then back. No per-frame texture sequence.
type MotionKey struct {
	At      int `json:"at"`
	DX      int `json:"dx"`
	DY      int `json:"dy"`
	Scale   int `json:"scale"`
	Opacity int `json:"opacity"`
}
type ElementMotion struct {
	Node     int         `json:"node,omitempty"`
	Parent   int         `json:"parent,omitempty"`
	Source   int         `json:"source,omitempty"`
	Effect   int         `json:"effect,omitempty"`
	Level    int         `json:"level,omitempty"`
	Once     bool        `json:"once,omitempty"`
	Order    int         `json:"focus_order,omitempty"`
	Accent   string      `json:"caption_accent,omitempty"`
	Ink      string      `json:"caption_color,omitempty"`
	Align    string      `json:"caption_align,omitempty"`
	Template string      `json:"template,omitempty"`
	Click    int         `json:"click_slot,omitempty"`
	Trigger  int         `json:"trigger,omitempty"`
	Keys     []MotionKey `json:"keys,omitempty"`
	DX       int         `json:"dx"`
	DY       int         `json:"dy"`
	Period   int         `json:"period_ms"`
	Scale    int         `json:"scale"`
	Opacity  int         `json:"opacity"`
}

func (a ElementMotion) valid() bool {
	if a.Node < 0 || a.Node > 65535 || a.Parent < 0 || a.Parent > 65535 || a.Source < 0 || a.Source > 12 || a.Effect < 0 || a.Effect > 9 || a.Click < 0 || a.Click > 12 || a.Level < 0 || a.Level > 100 {
		return false
	}
	if n := len(a.Keys); n != 0 {
		if n < 2 || n > 32 || a.Keys[0].At != 0 || a.Keys[n-1].At != 100 {
			return false
		}
		last := -1
		for _, k := range a.Keys {
			if k.At <= last || k.DX < -100 || k.DX > 100 || k.DY < -100 || k.DY > 100 || k.Scale < 10 || k.Scale > 300 || k.Opacity < 0 || k.Opacity > 100 {
				return false
			}
			last = k.At
		}
	}
	return a.DX >= -100 && a.DX <= 100 && a.DY >= -100 && a.DY <= 100 && a.Period >= 250 && a.Period <= 120000 && a.Scale >= 10 && a.Scale <= 300 && a.Opacity >= 0 && a.Opacity <= 100
}

// MFQ2 appends a compact timeline per tile before the pixels.
// Parent IDs are stable while editing. Export resolves them to preceding
// tiles, so the ASI can evaluate the hierarchy in one bounded pass.
// Do not reinterpret malformed MFQ3 source bytes as commands.
func linkVersion(b []byte) byte {
	for i := 0; i+3 < len(b); i += 4 {
		if b[i+1] > 15 || b[i+2]&127 > 7 {
			return '4'
		}
	}
	return '3'
}
func links(v VisualPage, ids []int) []byte {
	var b []byte
	nodes := map[int]byte{}
	enabled := false
	for i, id := range ids {
		if id < 256 {
			return nil
		}
		a := v.Layers[id-256].Animation
		effect := byte(a.Effect)
		if a.Once {
			effect |= 128
		}
		enabled = enabled || a.Template != "" || a.Click != 0 || a.Parent != 0 || a.Source != 0 || effect != 0
		b = append(b, nodes[a.Parent], byte(a.Source|a.Click<<4), effect, byte(a.Level))
		if a.Node != 0 {
			nodes[a.Node] = byte(i + 1)
		}
	}
	if !enabled {
		return nil
	}
	return b
}
func timelines(v VisualPage, ids []int) []byte {
	var b []byte
	b = links(v, ids)
	anyKeys := len(b) > 0
	for _, id := range ids {
		if id < 256 {
			return nil
		}
		keys := v.Layers[id-256].Animation.Keys
		trigger := v.Layers[id-256].Animation.Trigger
		anyKeys = anyKeys || len(keys) > 0 || trigger != 0
		if trigger < 0 {
			trigger = 16 - trigger
		}
		b = append(b, byte(trigger))
		b = append(b, byte(len(keys)))
		for _, k := range keys {
			b = append(b, byte(k.At), byte(k.DX+100), byte(k.DY+100), byte(k.Opacity))
			b = le.AppendUint16(b, uint16(k.Scale))
		}
	}
	if !anyKeys {
		return nil
	}
	return b
}

func iconPNG(s string) ([]byte, error) {
	_, b, e := assetData(s, map[string]string{"image/png": "png"})
	if e != nil {
		return nil, e
	}
	cfg, e := png.DecodeConfig(bytes.NewReader(b))
	if e != nil || cfg.Width != cfg.Height || cfg.Width < 1 || cfg.Width > 256 {
		return nil, errors.New("choose a square radar PNG up to 256 pixels")
	}
	return b, nil
}

func (v VisualPage) validSprites(page int) bool {
	if v.Style != nil {
		if page != 5 && len(v.Style.RadarArt) > 0 {
			return false
		}
		for k, data := range v.Style.RadarArt {
			id, e := strconv.Atoi(k)
			if e != nil || id < 1 || id > 63 || strconv.Itoa(id) != k {
				return false
			}
			if _, ok := v.Style.MapRadarIcons[k]; !ok {
				return false
			}
			if _, e := iconPNG(data); e != nil {
				return false
			}
		}
	}
	nodes := map[int]bool{}
	n := 0
	for _, l := range v.Layers {
		if l.Animation == nil {
			continue
		}
		n++
		a := l.Animation
		if a.Parent != 0 && !nodes[a.Parent] || a.Node != 0 && nodes[a.Node] {
			return false
		}
		if a.Node != 0 {
			nodes[a.Node] = true
		}
		if a.Click != 0 {
			if page < 0 || page >= len(native.Pages) {
				return false
			}
			ok := false
			for _, entry := range native.Pages[page].Entries {
				if entry.Slot == a.Click-1 && (dispatchable(entry.Action)) {
					ok = true
				}
			}
			if _, exists := v.Entries[strconv.Itoa(a.Click-1)]; !ok || !exists {
				return false
			}
		}
		if t := l.Animation.Trigger; t != 0 {
			if t < -13 || t > 13 {
				return false
			}
			if t < 0 {
				t = -t
			}
			if _, ok := v.Entries[strconv.Itoa(t-1)]; !ok {
				return false
			}
		}
		if n > 16 || !motionPage(page) || !l.Animation.valid() || !l.Front || l.MoveWithScene {
			return false
		}
	}
	_, err := planFor(v, spriteIDs(v))
	return err == nil
}

type spriteTile struct {
	id, x, y, ox, oy int
	motion           ElementMotion
	pixels           *image.NRGBA
}

func spriteIDs(v VisualPage) []int {
	var ids []int
	if v.Style != nil {
		for i := 1; i <= 63; i++ {
			if v.Style.RadarArt[strconv.Itoa(i)] != "" {
				ids = append(ids, i)
			}
		}
	}
	hidden := map[int]bool{}
	for i, l := range v.Layers {
		if l.Animation == nil {
			continue
		}
		off := l.Hidden || hidden[l.Animation.Parent]
		if l.Animation.Node != 0 {
			hidden[l.Animation.Node] = off
		}
		if !off {
			ids = append(ids, 256+i)
		}
	}
	return ids
}

func captureElement(c *cdp, p Page, doc string, w, h, index int) ([]byte, error) {
	css := fmt.Sprintf("html,body,.stage{background:transparent!important}.stage::before,.stage::after{display:none!important}.stage>*{visibility:hidden!important}.stage>.art[data-layer='%d']{visibility:visible!important}", index)
	if err := c.call("Emulation.setDefaultBackgroundColorOverride", map[string]any{"color": map[string]int{"r": 0, "g": 0, "b": 0, "a": 0}}, nil); err != nil {
		return nil, err
	}
	_, _, shot, err := rasterPass(c, strings.Replace(doc, "</style>", css+"</style>", 1), p, w, h, true, false)
	reset := c.call("Emulation.setDefaultBackgroundColorOverride", map[string]any{}, nil)
	if err != nil {
		return nil, err
	}
	return shot, reset
}

func exportSprites(c *cdp, p Page, v VisualPage, doc, dir string, w, h int) (string, error) {
	ids := spriteIDs(v)
	if len(ids) == 0 {
		return doc, nil
	}
	var tiles []spriteTile
	cw, ch := 0, 0
	width := 1
	area := 0
	for _, id := range ids {
		tile := spriteTile{id: id}
		var data []byte
		var err error
		if id < 256 {
			data, err = iconPNG(v.Style.RadarArt[strconv.Itoa(id)])
		} else {
			tile.motion = *v.Layers[id-256].Animation
			data, err = captureElement(c, p, doc, w, h, id-256)
		}
		if err != nil {
			return "", err
		}
		im, err := png.Decode(bytes.NewReader(data))
		if err != nil {
			return "", err
		}
		box := im.Bounds()
		if id >= 256 {
			cw, ch = box.Dx(), box.Dy()
			box = image.Rectangle{}
			for y := 0; y < ch; y++ {
				for x := 0; x < cw; x++ {
					if _, _, _, a := im.At(x, y).RGBA(); a != 0 {
						box = box.Union(image.Rect(x, y, x+1, y+1))
					}
				}
			}
			if box.Empty() {
				return "", fmt.Errorf("page %d animated layer %d is invisible", p.ID, id-256)
			}
			tile.ox, tile.oy = box.Min.X, box.Min.Y
		}
		area += (box.Dx() + 2) * (box.Dy() + 2)
		if area > 4096*4096 {
			return "", errors.New("animated artwork exceeds 4096 square atlas")
		}
		for width < box.Dx()+2 || width*width < area {
			width *= 2
		}
		if width > 4096 {
			return "", errors.New("sprite too wide for atlas")
		}
		tile.pixels = image.NewNRGBA(image.Rect(0, 0, box.Dx(), box.Dy()))
		for y := 0; y < box.Dy(); y++ {
			for x := 0; x < box.Dx(); x++ {
				tile.pixels.SetNRGBA(x, y, color.NRGBAModel.Convert(im.At(x+box.Min.X, y+box.Min.Y)).(color.NRGBA))
			}
		}
		tiles = append(tiles, tile)
	}
	plan, err := planFor(v, ids)
	if err != nil {
		return "", err
	}
	top := 0
	if len(plan.rows) > 0 {
		top = 576
		if width < 512 {
			width = 512
		}
	}
	var height int
	for {
		x, y := 0, top
		height = top
		for i := range tiles {
			t := &tiles[i]
			sw, sh := t.pixels.Rect.Dx()+2, t.pixels.Rect.Dy()+2
			if x+sw > width {
				x = 0
				y = height
			}
			t.x, t.y = x+1, y+1
			x += sw
			if y+sh > height {
				height = y + sh
			}
		}
		if height <= 4096 {
			break
		}
		if width >= 4096 {
			return "", errors.New("reduce animated artwork dimensions")
		}
		width *= 2
	}
	raw := []byte("MFQ1")
	put := func(vals ...int) {
		for _, v := range vals {
			raw = le.AppendUint32(raw, uint32(v))
		}
	}
	put(p.ID, width, height, cw, ch, len(tiles))
	pixels := make([]byte, width*height*4)
	for _, t := range tiles {
		sw, sh := t.pixels.Rect.Dx(), t.pixels.Rect.Dy()
		a := t.motion
		put(t.id, t.x, t.y, sw, sh, t.ox, t.oy, a.DX+100, a.DY+100, a.Period, a.Scale, a.Opacity)
		for y := -1; y <= sh; y++ {
			for x := -1; x <= sw; x++ {
				c := t.pixels.NRGBAAt(max(0, min(sw-1, x)), max(0, min(sh-1, y)))
				i := 4 * ((t.y+y)*width + t.x + x)
				pixels[i], pixels[i+1], pixels[i+2], pixels[i+3] = c.B, c.G, c.R, c.A
			}
		}
	}
	if len(plan.rows) > 0 {
		if err := plan.paint(c, pixels, width); err != nil {
			return "", err
		}
	}
	if keys := timelines(v, ids); keys != nil {
		raw[3] = '2'
		if b := links(v, ids); b != nil {
			raw[3] = linkVersion(b)
		}
		raw = append(raw, keys...)
		raw = append(raw, plan.extras...)
		if len(plan.rows) > 0 {
			raw[3] = '5'
			if plan.styled {
				raw[3] = '6'
			}
			raw = append(raw, plan.rows...)
		}
		if plan.rich {
			raw[3] = '7'
		}
	}
	if len(raw)+len(pixels) > int(packedLimit) {
		return "", errors.New("sprite atlas exceeds storage limit")
	}
	if err := write(filepath.Join(dir, "sprites.mfq"), append(raw, pixels...)); err != nil {
		return "", err
	}
	return strings.Replace(doc, "</style>", ".stage>.art[data-animated]{display:none!important}</style>", 1), nil
}

func verifySprites(v VisualPage, page int, dir, sum string) error {
	ids := spriteIDs(v)
	path := filepath.Join(dir, "sprites.mfq")
	if len(ids) == 0 {
		if _, e := os.Lstat(path); os.IsNotExist(e) && sum == "" {
			return nil
		}
		return errors.New("unexpected sprite atlas")
	}
	b, e := readCompiledAsset(path, packedLimit)
	bad := fmt.Errorf("page %d invalid sprite atlas", page)
	keys := timelines(v, ids)
	magic := "MFQ1"
	if keys != nil {
		magic = "MFQ2"
		if rows := links(v, ids); rows != nil {
			magic = "MFQ" + string(linkVersion(rows))
		}
	}
	plan, err := planFor(v, ids)
	if err != nil {
		return bad
	}
	if len(plan.rows) > 0 {
		magic = "MFQ5"
		if plan.styled {
			magic = "MFQ6"
		}
		keys = append(keys, plan.extras...)
		keys = append(keys, plan.rows...)
	}
	if plan.rich {
		magic = "MFQ7"
		if len(plan.rows) == 0 {
			keys = append(keys, plan.extras...)
		}
	}
	off := 28 + 48*len(ids)
	if e != nil || len(b) < off+len(keys) || !bytes.Equal(b[off:off+len(keys)], keys) || hash(b) != sum || string(b[:4]) != magic {
		return bad
	}
	get := func(i int) int { return int(le.Uint32(b[i:])) }
	w, h := get(8), get(12)
	if len(plan.rows) > 0 && (w < 384 || h <= 576) {
		return bad
	}
	if get(4) != page || get(24) != len(ids) || w < 1 || h < 1 || w > 4096 || h > 4096 || len(b) != off+len(keys)+4*w*h {
		return bad
	}
	cw, ch := get(16), get(20)
	if page == 5 {
		if cw != 0 || ch != 0 {
			return bad
		}
	} else if cw < 1 || ch < 1 || cw > 4096 || ch > 4096 {
		return bad
	}
	for i, id := range ids {
		off := 28 + i*48
		if len(plan.rows) > 0 && get(off+8) <= 576 {
			return bad
		}
		if get(off) != id || get(off+4) < 1 || get(off+8) < 1 || get(off+12) < 1 || get(off+16) < 1 || get(off+4)+get(off+12) >= w || get(off+8)+get(off+16) >= h {
			return bad
		}
		if id >= 256 {
			if get(off+20)+get(off+12) > cw || get(off+24)+get(off+16) > ch {
				return bad
			}
			a := v.Layers[id-256].Animation
			if get(off+28) != a.DX+100 || get(off+32) != a.DY+100 || get(off+36) != a.Period || get(off+40) != a.Scale || get(off+44) != a.Opacity {
				return bad
			}
		} else {
			if get(off+20) != 0 || get(off+24) != 0 || get(off+28) != 100 || get(off+32) != 100 || get(off+36) != 0 || get(off+40) != 0 || get(off+44) != 0 {
				return bad
			}
			data, err := iconPNG(v.Style.RadarArt[strconv.Itoa(id)])
			if err != nil {
				return bad
			}
			im, err := png.Decode(bytes.NewReader(data))
			if err != nil || im.Bounds().Dx() != get(off+12) || im.Bounds().Dy() != get(off+16) {
				return bad
			}
			for y := 0; y < im.Bounds().Dy(); y++ {
				for x := 0; x < im.Bounds().Dx(); x++ {
					j := 28 + 48*len(ids) + 4*((get(off+8)+y)*w+get(off+4)+x)
					c := color.NRGBAModel.Convert(im.At(x, y)).(color.NRGBA)
					if b[j] != c.B || b[j+1] != c.G || b[j+2] != c.R || b[j+3] != c.A {
						return bad
					}
				}
			}
		}
	}
	return nil
}
