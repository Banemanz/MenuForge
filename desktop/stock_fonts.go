package main

// Hoodlum 7187C0 loads 2 x 208 proportional widths. 719490 selects
// texture 0=font2, 1=font1; menu style 2 and pricedown style 1 remap
// glyph indices through 7192C0. 718A10 samples a 16 x 12.8 UV grid.
// Normalize the user's own texture to the existing alpha-glyph atlas;
// no Rockstar font or texture is bundled. This is not a pixel-parity claim.
import (
	"bytes"
	"encoding/base64"
	"fmt"
	"image"
	"image/color"
	"image/draw"
	"image/png"
	"math"
	"strconv"
	"strings"
)

type StockFace struct {
	Sheet    string   `json:"sheet"`
	Advances []uint32 `json:"advances"`
}
type StockFaces map[string]StockFace

var stockNames = []string{"stock_gothic", "stock_subtitles", "stock_menu", "stock_pricedown"}

func stockName(s string) bool { return oneOf(s, stockNames...) }

type stockMetrics struct {
	Prop          [208]int
	Space, Unprop int
}

func parseStockMetrics(raw []byte) ([2]stockMetrics, error) {
	var out [2]stockMetrics
	var done [2]uint8
	id := -1
	total := false
	lines := []string{}
	for _, l := range strings.Split(string(raw), "\n") {
		l = strings.TrimSpace(strings.SplitN(l, "#", 2)[0])
		if l != "" {
			lines = append(lines, l)
		}
	}
	number := func(s string) (int, error) {
		v, e := strconv.Atoi(s)
		if e != nil || v < 0 || v > 255 {
			return 0, fmt.Errorf("invalid font metric")
		}
		return v, nil
	}
	for i := 0; i < len(lines); i++ {
		tag := strings.ToUpper(lines[i])
		if !oneOf(tag, "[TOTAL_FONTS]", "[FONT_ID]", "[REPLACEMENT_SPACE_CHAR]", "[PROP]", "[UNPROP]") {
			return out, fmt.Errorf("unknown font metrics section %q", tag)
		}
		if i+1 >= len(lines) {
			return out, fmt.Errorf("truncated font metrics")
		}
		i++
		if tag == "[TOTAL_FONTS]" {
			n, e := number(lines[i])
			if e != nil || n != 2 || total {
				return out, fmt.Errorf("expected two font textures")
			}
			total = true
			continue
		}
		if tag == "[FONT_ID]" {
			n, e := number(lines[i])
			if e != nil || n > 1 {
				return out, fmt.Errorf("invalid font ID")
			}
			id = n
			continue
		}
		if id < 0 {
			return out, fmt.Errorf("font ID missing")
		}
		switch tag {
		case "[REPLACEMENT_SPACE_CHAR]", "[UNPROP]":
			n, e := number(lines[i])
			if e != nil {
				return out, e
			}
			bit := uint8(1)
			if tag == "[UNPROP]" {
				bit = 2
				out[id].Unprop = n
			} else {
				out[id].Space = n
			}
			if done[id]&bit != 0 {
				return out, fmt.Errorf("duplicate font metric")
			}
			done[id] |= bit
		case "[PROP]":
			if done[id]&4 != 0 {
				return out, fmt.Errorf("duplicate proportional metrics")
			}
			for j := 0; j < 26; j++ {
				if i+j >= len(lines) {
					return out, fmt.Errorf("truncated proportional metrics")
				}
				fields := strings.Fields(strings.ReplaceAll(lines[i+j], ",", " "))
				if len(fields) != 8 {
					return out, fmt.Errorf("expected eight proportional widths per row")
				}
				for k, s := range fields {
					n, e := number(s)
					if e != nil {
						return out, e
					}
					out[id].Prop[j*8+k] = n
				}
			}
			i += 25
			done[id] |= 4
		}
	}
	if !total || done[0] != 7 || done[1] != 7 {
		return out, fmt.Errorf("incomplete font metrics")
	}
	return out, nil
}
func stockGlyph(ch, style int) int {
	g := ch - 32
	if style == 0 {
		return g
	}
	if style == 1 {
		switch g {
		case 26:
			return 154
		case 8, 9:
			return g + 86
		case 4:
			return 93
		case 7:
			return 206
		case 14:
			return 207
		case 1:
			return 208
		}
	}
	switch {
	case g == 143:
		return 205
	case g == 31:
		return 91
	case g == 6:
		return 10
	case g == 62:
		return 32
	case g >= 16 && g <= 25:
		return g + 128
	case g >= 33 && g <= 58:
		return g + 122
	case g >= 65 && g <= 90:
		return g + 90
	case g >= 96 && g <= 118:
		return g + 85
	case g >= 119 && g <= 140:
		return g + 62
	case g == 141 || g == 142:
		return 204
	}
	return g
}
func stockSheet(src, mask image.Image, metrics stockMetrics, style int) (StockFace, error) {
	var f StockFace
	if src == nil {
		return f, fmt.Errorf("missing font texture")
	}
	b := src.Bounds()
	if b.Dx() < 128 || b.Dy() < 128 || b.Dx() > 4096 || b.Dy() > 4096 {
		return f, fmt.Errorf("invalid font texture size")
	}
	if mask != nil && (mask.Bounds().Dx() != b.Dx() || mask.Bounds().Dy() != b.Dy()) {
		return f, fmt.Errorf("font mask size mismatch")
	}
	// Reject opaque atlases without a separate mask; do not guess alpha from RGB.
	alpha := false
	for y := b.Min.Y; y < b.Max.Y && !alpha; y++ {
		for x := b.Min.X; x < b.Max.X; x++ {
			_, _, _, a := src.At(x, y).RGBA()
			if a < 65535 {
				alpha = true
				break
			}
		}
	}
	if !alpha && mask == nil {
		return f, fmt.Errorf("font alpha mask missing")
	}
	im := image.NewNRGBA(image.Rect(0, 0, 2048, 320))
	f.Advances = make([]uint32, 143)
	for i := 0; i < len(f.Advances); i++ {
		g := stockGlyph(i+32, style)
		if g < 0 || g > 208 {
			return f, fmt.Errorf("invalid glyph index")
		}
		adv := 0
		if g == 208 {
			adv = metrics.Space
		} else if g == 63 {
			adv = metrics.Prop[0]
		} else {
			adv = metrics.Prop[g]
		}
		if adv == 0 {
			adv = metrics.Unprop
		}
		if adv == 0 {
			adv = 8
		}
		f.Advances[i] = uint32(math.Max(1, math.Min(3840, float64(adv)*1.6*64)))
		if g == 0 || g == 63 || g == 208 {
			continue
		}
		l, t := i%32*64+8, i/32*64+15
		u := float64(g%16) / 16
		v := float64(g/16) / 12.8
		vh := .073925
		hh := 32
		if g >= 192 {
			vh = .060025
			hh = 26
		}
		for y := 0; y < hh; y++ {
			for x := 0; x < 51; x++ {
				sx := b.Min.X + int((u+(float64(x)+.5)/51*.0615)*float64(b.Dx()))
				sy := b.Min.Y + int((v+.0021+(float64(y)+.5)/float64(hh)*vh)*float64(b.Dy()))
				if !image.Pt(sx, sy).In(b) {
					continue
				}
				_, _, _, a := src.At(sx, sy).RGBA()
				if mask != nil && !alpha {
					m := mask.Bounds()
					r, g, bl, _ := mask.At(m.Min.X+sx-b.Min.X, m.Min.Y+sy-b.Min.Y).RGBA()
					a = (r + g + bl) / 3
				}
				im.SetNRGBA(l+x, t+y, color.NRGBA{255, 255, 255, uint8(a >> 8)})
			}
		}
	}
	var buf bytes.Buffer
	if err := png.Encode(&buf, im); err != nil {
		return f, err
	}
	f.Sheet = "data:image/png;base64," + base64.StdEncoding.EncodeToString(buf.Bytes())
	return f, nil
}
func loadStockFaces(imp Imported) (StockFaces, error) {
	var metrics []byte
	for name, b := range imp.SourceFiles {
		if strings.EqualFold(name, "fonts.dat") {
			metrics = b
			break
		}
	}
	if len(metrics) == 0 {
		return nil, fmt.Errorf("fonts.dat unavailable")
	}
	m, e := parseStockMetrics(metrics)
	if e != nil {
		return nil, e
	}
	textures := map[string]image.Image{}
	for _, a := range imp.Assets {
		if strings.EqualFold(a.Source, "fonts.txd") {
			im, e := png.Decode(bytes.NewReader(a.PNG))
			if e == nil {
				textures[strings.ToLower(a.Name)] = im
			}
		}
	}
	out := StockFaces{}
	for i, name := range stockNames {
		tex := i % 2
		style := 0
		if i == 2 {
			style = 2
		}
		if i == 3 {
			style = 1
		}
		key := []string{"font2", "font1"}[tex]
		f, e := stockSheet(textures[key], textures[key+"m"], m[tex], style)
		if e != nil {
			return nil, fmt.Errorf("%s: %w", key, e)
		}
		out[name] = f
	}
	return out, nil
}
func (f StockFace) decode() (image.Image, error) {
	_, b, e := assetData(f.Sheet, map[string]string{"image/png": "png"})
	if e != nil || len(b) == 0 {
		return nil, fmt.Errorf("invalid stock glyph sheet")
	}
	cfg, e := png.DecodeConfig(bytes.NewReader(b))
	if e != nil || cfg.Width != 2048 || !((cfg.Height == 192 && len(f.Advances) == 95) || (cfg.Height == 320 && len(f.Advances) == 143)) {
		return nil, fmt.Errorf("invalid stock glyph geometry")
	}
	for _, n := range f.Advances {
		if n == 0 || n > 3840 {
			return nil, fmt.Errorf("invalid stock advance")
		}
	}
	return png.Decode(bytes.NewReader(b))
}
func (t Theme) page(id int) VisualPage {
	v := t.Pages[strconv.Itoa(id)]
	v.stock = t.StockFonts
	if len(t.Shared) > 0 {
		var layers []Layer
		for _, l := range t.Shared {
			include := len(l.Pages) == 0
			for _, p := range l.Pages {
				if p == id {
					include = true
					break
				}
			}
			if include {
				layers = append(layers, l)
			}
		}
		v.Layers = append(layers, v.Layers...)
	}
	return v
}

// Static label raster is derived from the same glyph sheet as live text.
// The actual authored text stays in HTML alt/JSON and can be edited at any time.
func stockIndex(ch rune) int {
	if ch >= 32 && ch <= 126 {
		return int(ch) - 32
	}
	for i, v := range []rune(stockLatin) {
		if v == ch {
			return 96 + i
		}
	}
	return -1
}
func stockText(f StockFace, text, hex string) (string, error) {
	src, e := f.decode()
	if e != nil {
		return "", e
	}
	width := 16
	for _, ch := range text {
		i := stockIndex(ch)
		if i < 0 || i >= len(f.Advances) {
			return "", fmt.Errorf("stock glyph unavailable")
		}
		width += int((f.Advances[i] + 32) / 64)
	}
	if width > 32768 || width <= 16 {
		return "", fmt.Errorf("stock text too wide or empty")
	}
	im := image.NewNRGBA(image.Rect(0, 0, width, 64))
	pen := 8
	for _, ch := range text {
		i := stockIndex(ch)
		if ch != ' ' {
			draw.Draw(im, image.Rect(pen-8, 0, pen+56, 64), src, image.Pt(i%32*64, i/32*64), draw.Over)
		}
		pen += int((f.Advances[i] + 32) / 64)
	}
	col := atlasColor(hex)
	for i := 0; i < len(im.Pix); i += 4 {
		im.Pix[i] = byte(col >> 16)
		im.Pix[i+1] = byte(col >> 8)
		im.Pix[i+2] = byte(col)
	}
	var b bytes.Buffer
	if e = png.Encode(&b, im); e != nil {
		return "", e
	}
	return "data:image/png;base64," + base64.StdEncoding.EncodeToString(b.Bytes()), nil
}
func applyStockAppearance(t Theme, imp Imported) (Theme, error) {
	f, e := loadStockFaces(imp)
	if e != nil {
		return t, e
	}
	t.StockFonts = f
	for _, p := range native.Pages {
		if p.ID == 5 || p.ID == 38 || p.ID >= 42 {
			continue
		}
		k := strconv.Itoa(p.ID)
		v := t.Pages[k]
		if v.Style == nil {
			v.Style = &PageStyle{}
		}
		v.Style.TitleFont = "stock_gothic"
		v.Style.TitleWeight = 400
		v.Style.BakedTitle = true
		v.TitleColor = "#accbf1"
		x, y := 6.25, 6.25
		v.Style.TitleX = &x
		v.Style.TitleY = &y
		v.Style.TitleSize = 4.7
		for k, a := range v.Entries {
			a.Font = "stock_menu"
			a.Color = "#accbf1"
			if a.Style == nil {
				a.Style = &EntryStyle{}
			}
			a.Style.NativeFont = 0
			a.Style.KeepNativeText = false
			a.Style.NativeColor = ""
			a.Style.ValueFont = "stock_menu"
			v.Entries[k] = a
		}
		applyStockAnchors(p, &v)
		v.Style.PanelFont = "stock_subtitles"
		v.Style.HelperFont = "stock_menu"
		t.Pages[k] = v
	}
	return t, nil
}

// Ordinary navigation pages only: 579AF5..579B60, spacing 30/20 from
// 5798F9..579916. Dynamic conditional entries retain the tested layout.
func applyStockAnchors(p Page, v *VisualPage) {
	// Dialog prompts are separate from the centered choice anchors.
	switch p.ID {
	case 0:
		// Stats keeps its native right-hand detail panel. Reserve the left column.
		for _, e := range p.Entries {
			if e.Action != 21 && e.Action != 2 {
				continue
			}
			k := strconv.Itoa(e.Slot)
			a, ok := v.Entries[k]
			if !ok {
				continue
			}
			if a.Style == nil {
				a.Style = &EntryStyle{}
			}
			a.X = 57.0 * 100 / 640
			a.Y = float64(120+30*e.Slot) * 100 / 448
			a.W = 36
			a.Size = 1.45
			a.Style.Align = "left"
			a.Style.NoFill = true
			if e.Action == 2 {
				a.X = 20
				a.W = 60
				a.Y = float64(e.Y) * 100 / 448
				a.Style.Align = "center"
			}
			v.Entries[k] = a
		}
		return
	case 3, 4, 26, 27, 39, 40:
		// Settings pages alternate left-aligned option rows and centered links.
		// Native zero anchors continue the previous row.
		x, y := 57, 100
		for _, e := range p.Entries {
			if e.Action == 0 || e.Action == 1 {
				continue
			}
			if e.Y != 0 {
				x, y = e.X, e.Y
			} else {
				y += 30
			}
			k := strconv.Itoa(e.Slot)
			a, ok := v.Entries[k]
			if !ok {
				continue
			}
			if a.Style == nil {
				a.Style = &EntryStyle{}
			}
			a.X = float64(x) * 100 / 640
			a.Y = float64(y) * 100 / 448
			a.Size = 1.55
			a.W = 82
			if x == 40 {
				a.W = 87.5
			}
			a.Style.NoFill = true
			a.Style.Align = "left"
			if e.Align == 3 {
				a.W = 60
				a.X -= 30
				a.Style.Align = "center"
			}
			v.Entries[k] = a
		}
		return
	case 7:
		// Keep the prompt independent. Mission names are populated by GTA.
		y := 0
		for _, e := range p.Entries {
			if e.Align != 3 || (e.Action != 5 && e.Action != 11) {
				continue
			}
			if e.Y != 0 {
				y = e.Y
			} else if y != 0 && e.Type == 9 {
				y += 20
			} else {
				continue
			}
			k := strconv.Itoa(e.Slot)
			a, ok := v.Entries[k]
			if !ok {
				continue
			}
			if a.Style == nil {
				a.Style = &EntryStyle{}
			}
			a.X, a.Y, a.W, a.Size = 15, float64(y)*100/448, 70, 1.3
			a.Style.Align = "center"
			a.Style.NoFill = true
			v.Entries[k] = a
		}
		return
	case 2, 9, 10, 16:
		// Brief Back and file rows have explicit 640 x 448 anchors.
		// Leave the unpositioned prompt and native slot labels intact.
		for _, e := range p.Entries {
			if e.Action == 0 || e.Y == 0 || (e.Align != 1 && e.Align != 3) {
				continue
			}
			k := strconv.Itoa(e.Slot)
			a, ok := v.Entries[k]
			if !ok {
				continue
			}
			a.X = float64(e.X) * 100 / 640
			a.Y = float64(e.Y) * 100 / 448
			a.W = math.Min(75, 98-a.X)
			a.Size = 1.45
			if a.Style == nil {
				a.Style = &EntryStyle{}
			}
			a.Style.Align = "left"
			if e.Align == 3 {
				a.W = math.Min(40, 2*math.Min(a.X, 98-a.X))
				a.X -= a.W / 2
				a.Style.Align = "center"
			}
			a.Style.NoFill = true
			v.Entries[k] = a
		}
		return
	case 6, 8, 11, 12, 15, 17, 19, 20, 21, 22, 23, 24, 25, 35:
		for _, e := range p.Entries {
			if e.Action == 0 || e.Align != 3 || e.Y == 0 {
				continue
			}
			k := strconv.Itoa(e.Slot)
			a := v.Entries[k]
			a.X = float64(e.X)*100/640 - 30
			a.Y = float64(e.Y) * 100 / 448
			a.W = 60
			a.Size = 1.5
			a.Style.NoFill = true
			a.Style.Align = "center"
			v.Entries[k] = a
		}
		return
	}
	if !oneOf(strconv.Itoa(p.ID), "1", "28", "33", "34", "36", "37", "39", "40", "41") {
		return
	}
	if p.ID == 33 {
		// Reserve the left column below the options, clear of the native Back row.
		v.Content = &MapWidget{X: 3, Y: 74, W: 60, H: 10, Enabled: true}
	}
	x, y := 320, 130
	for _, e := range p.Entries {
		if e.Action == 0 {
			continue
		}
		if (e.X == 0 && e.Y == 0) || e.Type == 9 {
			if e.Slot > 0 {
				if e.Type == 9 {
					y += 20
				} else {
					y += 30
				}
			}
		} else {
			x, y = e.X, e.Y
		}
		a := v.Entries[strconv.Itoa(e.Slot)]
		a.Size = 1.9
		a.W = 60
		a.X = float64(x) * 100 / 640
		a.Y = float64(y) * 100 / 448
		a.Style.NoFill = true
		a.Style.Align = "left"
		if e.Align == 3 {
			a.X -= a.W / 2
			a.Style.Align = "center"
		} else {
			a.W = math.Min(a.W, 100-a.X)
		}
		v.Entries[strconv.Itoa(e.Slot)] = a
	}
}
