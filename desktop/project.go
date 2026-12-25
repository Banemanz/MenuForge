package main

import (
	"bytes"
	"context"
 "sync/atomic"
	"embed"
	"encoding/base64"
	"encoding/json"
	"errors"
	"fmt"
	"html"
	"image/png"
	"math"
	"os"
	"path/filepath"
	"regexp"
	"sort"
	"strconv"
	"strings"
)

//go:embed web/*
var web embed.FS

type Entry struct {
	Slot   int    `json:"slot"`
	Action int    `json:"action_id"`
	Key    string `json:"gxt_key"`
	Target int    `json:"target_page"`
	Type   int    `json:"entry_type"`
	X      int    `json:"x"`
	Y      int    `json:"y"`
	Align  int    `json:"align"`
}
type Page struct {
	ID      int     `json:"page_id"`
	Symbol  string  `json:"symbol"`
	Key     string  `json:"title_gxt_key"`
	Entries []Entry `json:"entries"`
}
type VisualEntry struct {
	Label   string      `json:"label"`
	X       float64     `json:"x"`
	Y       float64     `json:"y"`
	W       float64     `json:"w"`
	Size    float64     `json:"size"`
	Opacity float64     `json:"opacity"`
	Color   string      `json:"color"`
	Fill    string      `json:"fill"`
	Font    string      `json:"font"`
	Style   *EntryStyle `json:"style,omitempty"`
}
type VisualPage struct {
	Motion       *SceneMotion `json:"motion,omitempty"`
	Layers       []Layer      `json:"layers,omitempty"`
	stock        StockFaces
	Background   string                 `json:"background"`
	Image        string                 `json:"image"`
	FontData     string                 `json:"font_data"`
	FontFiles    map[string]string      `json:"font_files,omitempty"`
	Title        string                 `json:"title"`
	TitleColor   string                 `json:"title_color"`
	Entries      map[string]VisualEntry `json:"entries"`
	Style        *PageStyle             `json:"style,omitempty"`
	Map          *MapWidget             `json:"map_widget,omitempty"`
	PauseMap     *PauseMapWidget        `json:"pause_map_widget,omitempty"`
	MapEffects   *MapEffects            `json:"map_effects,omitempty"`
	RadioIcons   map[string]string      `json:"radio_icons,omitempty"`
	Radio        *MapWidget             `json:"radio_widget,omitempty"`
	Content      *MapWidget             `json:"content_widget,omitempty"`
	Helper       *MapWidget             `json:"helper_widget,omitempty"`
	ContentRoles []ContentTextRole      `json:"content_roles,omitempty"`
	KeyRows      []KeyRowStyle          `json:"key_rows,omitempty"`
	BriefBlocks  []BriefBlock           `json:"brief_blocks,omitempty"`
}
type Theme struct {
	Shared     []Layer               `json:"shared_layers,omitempty"`
	StockFonts StockFaces            `json:"stock_fonts,omitempty"`
	Cursor     *CursorStyle          `json:"cursor,omitempty"`
	Schema     int                   `json:"schema"`
	NativeSHA  string                `json:"native_sha256"`
	Pages      map[string]VisualPage `json:"pages"`
}
type NativeData struct {
	Pages []Page `json:"pages"`
}

var native NativeData
var nativeJSON struct {
	Pages []json.RawMessage `json:"pages"`
}
var nativeRaw []byte
var fonts = map[string]string{"sans": "Arial, sans-serif", "serif": "Georgia, serif", "mono": "monospace", "custom": "ThemeCustom, sans-serif", "custom2": "ThemeCustom2, sans-serif", "custom3": "ThemeCustom3, sans-serif", "custom4": "ThemeCustom4, sans-serif", "stock_gothic": "Arial, sans-serif", "stock_menu": "Arial, sans-serif", "stock_subtitles": "Arial, sans-serif", "stock_pricedown": "Arial, sans-serif"}
var colorRE = regexp.MustCompile(`^#[a-fA-F0-9]{6}$`)

// Per-page imported font slots. Legacy custom is unchanged; extra slots are
// independently referenced by labels, titles, values and live content roles.
type FontSources map[string]string

func (v VisualPage) fontSources() FontSources {
	m := FontSources{"custom": v.FontData}
	for k := range v.stock {
		m[k] = "stock"
	}
	for k, b := range v.FontFiles {
		m[k] = b
	}
	return m
}
func (v VisualPage) validFontFiles() bool {
	if len(v.FontFiles) > 3 {
		return false
	}
	total := len(v.FontData)
	for k, b := range v.FontFiles {
		if !oneOf(k, "custom2", "custom3", "custom4") || b == "" {
			return false
		}
		if _, _, e := assetData(b, fontTypes); e != nil {
			return false
		}
		total += len(b)
	}
	return total <= 48000000
}
func init() {
	b, _ := web.ReadFile("web/native.json")
	nativeRaw, _ = web.ReadFile("web/menu_table.bin")
	if json.Unmarshal(b, &native) != nil || json.Unmarshal(b, &nativeJSON) != nil || len(native.Pages) != 44 || hash(nativeRaw) != baseline {
		panic("invalid embedded native data")
	}
	for i, p := range native.Pages {
		if p.ID != i || len(p.Entries) != 12 {
			panic("invalid native page")
		}
		for j, e := range p.Entries {
			if e.Slot != j || e.Action != int(nativeRaw[i*226+10+j*18]) {
				panic("native table mismatch")
			}
		}
	}
}
func defaultTheme() Theme {
	var t Theme
	b, _ := web.ReadFile("web/default-theme.json")
	if e := json.Unmarshal(b, &t); e != nil {
		panic(e)
	}
	return t
}

// Raw native positions only when present. Zero/inherited coordinates are not known effective positions.
func fullStatic(p int) bool {
	switch p {
	case 1, 6, 15, 19, 22, 23, 24, 25, 28, 29, 30, 32, 33, 34, 35, 37, 41:
		return true
	}
	return false
}
func liveRows(p int) bool {
	switch p {
	case 0, 2, 3, 4, 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 18, 20, 21, 26, 27, 31, 33, 36, 39, 40:
		return true
	}
	return false
}
func nativeBackground(p int) bool {
	switch p {
	case 0, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 18, 20, 21, 26, 27, 31, 33, 36, 38, 39, 40:
		return true
	}
	return false
}
func referenceTheme() Theme {
	t := defaultTheme()
	for _, p := range native.Pages {
		key := strconv.Itoa(p.ID)
		v := t.Pages[key]
		for _, e := range p.Entries {
			if e.Action == 0 {
				continue
			}
			s := strconv.Itoa(e.Slot)
			r := v.Entries[s]
			if !fullStatic(p.ID) && !liveRows(p.ID) && (e.X != 0 || e.Y != 0) {
				r.X = float64(e.X) * 100 / 640
				r.Y = float64(e.Y) * 100 / 448
				if e.Align == 3 {
					r.X -= r.W / 2
				}
				// Keep imported action regions visible. Raw positions are not effective
				// layout when the native code supplies a dynamic offset.
				r.X = math.Max(0, math.Min(100-r.W, r.X))
				r.Y = math.Max(0, math.Min(90, r.Y))
			}
			v.Entries[s] = r
		}
		t.Pages[key] = v
	}
	return t
}
func assetData(s string, allowed map[string]string) (string, []byte, error) {
	if s == "" {
		return "", nil, nil
	}
	if len(s) > 16000100 {
		return "", nil, errors.New("asset too large")
	}
	prefix, payload, ok := strings.Cut(s, ",")
	if !ok || !strings.HasPrefix(prefix, "data:") || !strings.HasSuffix(prefix, ";base64") {
		return "", nil, errors.New("invalid asset")
	}
	mime := strings.TrimSuffix(strings.TrimPrefix(prefix, "data:"), ";base64")
	ext, ok := allowed[mime]
	if !ok {
		return "", nil, errors.New("unsupported asset type")
	}
	b, e := base64.StdEncoding.Strict().DecodeString(payload)
	if e != nil || len(b) == 0 {
		return "", nil, errors.New("invalid base64 asset")
	}
	return ext, b, nil
}

var imageTypes = map[string]string{"image/png": "png", "image/jpeg": "jpg", "image/webp": "webp", "image/gif": "gif"}
var fontTypes = map[string]string{"font/ttf": "ttf", "font/otf": "otf", "font/woff": "woff", "font/woff2": "woff2"}

func num(v, lo, hi float64) bool { return v >= lo && v <= hi }
// A live marker is calibrated for square, north-up full-world map artwork.
func validOverviewSpriteIDs(ids []int) bool {
	var seen [64]bool
	for _, id := range ids {
		if id < 1 || id > 63 || id == 41 || seen[id] { return false }
		seen[id]=true
	}
	return true
}

func validOverviewMarker(p int, v VisualPage) bool {
	s := v.Style
	if s == nil { return true }
	if !(s.MapOverviewZoom != 0 || s.MapOverviewPanX != nil || s.MapOverviewPanY != nil || s.MapOverviewPlayer || s.MapOverviewWaypoint || s.MapOverviewBlips || s.MapOverviewCentered || s.MapOverviewSize != 0 || s.MapOverviewColor != "" || s.MapOverviewWaypointColor != "" || s.MapOverviewBlipColor != "" || s.MapOverviewBlipSize != 0 || len(s.MapOverviewSpriteIDs) != 0) { return true }
	if p != 41 || (s.MapOverviewSize != 0 && (s.MapOverviewSize < 1 || s.MapOverviewSize > 8)) || !optionalColor(s.MapOverviewColor) || !optionalColor(s.MapOverviewWaypointColor) || !optionalColor(s.MapOverviewBlipColor) || (s.MapOverviewBlipSize != 0 && (s.MapOverviewBlipSize < 1 || s.MapOverviewBlipSize > 8)) || !validOverviewSpriteIDs(s.MapOverviewSpriteIDs) { return false }
	zoom, x, y := s.overviewCrop()
	if zoom < 100 || zoom > 400 || x < 0 || x > 100 || y < 0 || y > 100 { return false }
	if !s.MapOverviewPlayer && !s.MapOverviewWaypoint && !s.MapOverviewBlips && zoom == 100 { return true }
	a, ok := v.Entries["2"]
	if !ok || a.Style == nil || a.Style.ButtonHeight == 0 || a.Style.LabelImage == "" { return false }
	ext, b, err := assetData(a.Style.LabelImage, imageTypes)
	if err != nil || ext != "png" { return false }
	cfg, err := png.DecodeConfig(bytes.NewReader(b))
	return err == nil && cfg.Width > 0 && cfg.Width == cfg.Height
}

func (t Theme) validate() error {
	for _,l:=range t.Shared {if l.Animation!=nil{return errors.New("independent animations require page layers")}}
 if !(VisualPage{Layers: t.Shared}).validLayers() {
		return errors.New("invalid shared layer or page-specific font")
	}

	if len(t.StockFonts) > 4 {
		return errors.New("too many stock font faces")
	}
	for k, f := range t.StockFonts {
		if !stockName(k) {
			return errors.New("unknown stock font face")
		}
		if _, e := f.decode(); e != nil {
			return e
		}
	}
	if !cursorValid(t.Cursor) {
		return errors.New("invalid cursor asset or geometry")
	}
	if t.Schema != 1 || t.NativeSHA != baseline || len(t.Pages) != 44 {
		return errors.New("invalid theme fingerprint or page set")
	}
	for _, p := range native.Pages {
		v, ok := t.Pages[strconv.Itoa(p.ID)]
		v.stock = t.StockFonts
		if !ok || !v.validSprites(p.ID) || !v.Motion.valid(p.ID) || !v.validLayers() || !colorRE.MatchString(v.Background) || !colorRE.MatchString(v.TitleColor) || len([]rune(v.Title)) > 512 || !v.validFontFiles() || !v.Style.valid(v.fontSources()) || !v.Style.mapAppearance(p.ID) || !v.Map.valid(p.ID) || !v.PauseMap.valid(p.ID) || !v.MapEffects.valid(p.ID) || !radioValid(v.Radio, p.ID) || !radioIconsValid(v.RadioIcons, p.ID) || !contentValid(v.Content, p.ID) || !helperValid(v.Helper, p.ID) || !briefValid(v.BriefBlocks, p.ID, v.fontSources()) || !rolesValid(v.ContentRoles, p.ID, v.fontSources()) || !keyRowsValid(v.KeyRows, p.ID, v.fontSources()) {
			return fmt.Errorf("invalid page %d", p.ID)
		}
		if _, _, e := assetData(v.Image, imageTypes); e != nil {
			return e
		}
		if _, _, e := assetData(v.FontData, fontTypes); e != nil {
			return e
		}
		count := 0
		for _, e := range p.Entries {
			if e.Action == 0 {
				continue
			}
			count++
			a, ok := v.Entries[strconv.Itoa(e.Slot)]
			if a.Style != nil && a.Style.ButtonHeight != 0 && (!fullStatic(p.ID) || liveRows(p.ID) || a.X < 0 || a.Y < 0 || a.X+a.W > 100.00001 || a.Y+a.Style.ButtonHeight > 100.00001) {
				return fmt.Errorf("page %d slot %d: explicit button height requires an in-bounds static page", p.ID, e.Slot)
			}
			if !ok || len([]rune(a.Label)) > 512 || !colorRE.MatchString(a.Color) || !colorRE.MatchString(a.Fill) || !num(a.X, -100, 100) || !num(a.Y, -100, 100) || !num(a.W, 1, 200) || !num(a.Size, .5, 20) || !num(a.Opacity, 0, 1) || fonts[a.Font] == "" || !validLiveFont(a.Font, v.fontSources()) || !a.Style.valid() || (a.Style != nil && !validLiveFont(a.Style.ValueFont, v.fontSources())) {
				return fmt.Errorf("invalid entry %d:%d", p.ID, e.Slot)
			}
		}
		if !validOverviewMarker(p.ID, v) {
			return fmt.Errorf("page %d: live map marker requires pause slot 2 with a square PNG and explicit button height (or disable the marker)", p.ID)
		}
		if err := validateNativeLabels(p, v); err != nil {
			return err
		}
		if count != len(v.Entries) {
			return fmt.Errorf("page %d: native slots changed", p.ID)
		}
	}
	return nil
}

const commonCSS = `*{box-sizing:border-box}html,body{margin:0;width:100%;height:100%;background:#111;color:#eee;font-family:Arial,sans-serif}body{display:grid;place-items:center;overflow:hidden}.stage{position:relative;width:min(100vw,calc(100vh * 16 / 9));aspect-ratio:16/9;overflow:hidden;background-size:cover;background-position:center;container-type:inline-size}.title,.entry{position:absolute;margin:0;white-space:pre-wrap;overflow-wrap:anywhere}.title{font-family:Arial,sans-serif;line-height:1.2;font-weight:700}.entry{display:block;appearance:none;border:0;border-radius:0;margin:0;text-align:left;cursor:pointer;background:transparent;font:inherit;line-height:1.2;font-weight:400;text-decoration:none}.entry:disabled{opacity:1;cursor:default}*,*::before,*::after{animation:none!important;transition:none!important}`

func write(path string, b []byte) error { return os.WriteFile(path, b, 0644) }
func writeJSON(path string, v any) error {
	b, e := json.MarshalIndent(v, "", "  ")
	if e != nil {
		return e
	}
	return write(path, append(b, '\n'))
}
func pageHTML(p Page, v VisualPage, dir string) (string, error) {
	esc := html.EscapeString
	var css, inline, items strings.Builder
	fmt.Fprintf(&css, ".stage{background-color:%s}.title{left:7%%;top:5%%;font-size:4cqw;color:%s}\n", v.Background, v.TitleColor)
	for _, a := range []struct {
		data, filename string
		allowed        map[string]string
		format         string
	}{{v.Image, "background", imageTypes, `.stage{background-image:url("%s")}`}, {v.FontData, "custom", fontTypes, `@font-face{font-family:ThemeCustom;src:url("%s")}`}} {
		ext, b, e := assetData(a.data, a.allowed)
		if e != nil {
			return "", e
		}
		if b != nil {
			file := a.filename + "." + ext
			if e = write(filepath.Join(dir, file), b); e != nil {
				return "", e
			}
			fmt.Fprintf(&inline, a.format, a.data)
			fmt.Fprintf(&css, a.format, file)
		}
	}
	for _, slot := range []string{"custom2", "custom3", "custom4"} {
		if data := v.FontFiles[slot]; data != "" {
			ext, b, e := assetData(data, fontTypes)
			if e != nil {
				return "", e
			}
			file := slot + "." + ext
			if e = write(filepath.Join(dir, file), b); e != nil {
				return "", e
			}
			family := strings.Split(fonts[slot], ",")[0]
			fmt.Fprintf(&css, "@font-face{font-family:%s;src:url(\"%s\")}\n", family, file)
			fmt.Fprintf(&inline, "@font-face{font-family:%s;src:url(\"%s\")}\n", family, data)
		}
	}
	if v.Style != nil {
		ext, _, _ := assetData(v.Image, imageTypes)
		file := ""
		if ext != "" {
			file = "background." + ext
		}
		css.WriteString(pageStyleCSS(v, file))
		inline.WriteString(pageStyleCSS(v, v.Image))
	}
	// Image elements retain the text box geometry and accessible source label.
	addImage := func(data, name, selector string) error {
		if data == "" {
			return nil
		}
		ext, b, err := assetData(data, imageTypes)
		if err != nil {
			return err
		}
		file := name + "." + ext
		if err = write(filepath.Join(dir, file), b); err != nil {
			return err
		}
		fmt.Fprintf(&css, "%s{background-image:url(\"%s\")}\n", selector, file)
		fmt.Fprintf(&inline, "%s{background-image:url(\"%s\")}\n", selector, data)
		return nil
	}
	stockMarkup := func(face, text, col, name, selector string) (string, error) {
		f, ok := v.stock[face]
		if !ok || text == "" {
			return esc(text), nil
		}
		data, e := stockText(f, text, col)
		if e != nil {
			return esc(text), nil
		}
		if e = addImage(data, name, selector); e != nil {
			return "", e
		}
		width := 16
		for _, ch := range text {
			width += int((f.Advances[stockIndex(ch)] + 32) / 64)
		}
		fmt.Fprintf(&css, "%s{display:inline-block;vertical-align:middle;width:%gem;max-width:100%%;height:1.2em;background-size:100%% 100%%;background-repeat:no-repeat;color:transparent!important;overflow:hidden;white-space:nowrap}\n", selector, float64(width)/64*1.2)
		return `<span class="stock-label ` + name + `" aria-label="` + esc(text) + `">` + esc(text) + `</span>`, nil
	}
	titleText := esc(v.Title)
	titleClass := "title"
	if v.Style != nil && v.Style.TitleImage != "" {
		titleClass += " text-image-title"
		w, h := v.Style.TitleImageW, v.Style.TitleImageH
		if w == 0 {
			w = 35
		}
		if h == 0 {
			h = 10
		}
		fmt.Fprintf(&css, ".text-image-title{width:%g%%;height:%g%%;color:transparent!important;background-size:contain;background-position:left center;background-repeat:no-repeat}\n", w, h)
		if err := addImage(v.Style.TitleImage, "title-image", ".text-image-title"); err != nil {
			return "", err
		}
	}
	if v.Style != nil && v.Style.TitleImage == "" && stockName(v.Style.TitleFont) {
		var err error
		titleText, err = stockMarkup(v.Style.TitleFont, v.Title, v.TitleColor, "stock-title", ".stock-title")
		if err != nil {
			return "", err
		}
	}
	for _, e := range p.Entries {
		if e.Action == 0 {
			continue
		}
		a := v.Entries[strconv.Itoa(e.Slot)]
		fmt.Fprintf(&css, "#slot-%d{left:%g%%;top:%g%%;width:%g%%;font-size:%gcqw;color:%s;background:%s;opacity:%g;font-family:%s;padding:.45cqw 1cqw%s}\n", e.Slot, a.X, a.Y, a.W, a.Size, a.Color, a.Fill, a.Opacity, fonts[a.Font], func() string {
			if x := entryCSS(a); x != "" {
				return ";" + x
			}
			return ""
		}())
		if a.Style != nil && a.Style.LabelImage != "" {
			if err := addImage(a.Style.LabelImage, fmt.Sprintf("slot-%d-label", e.Slot), fmt.Sprintf("#slot-%d .label-image", e.Slot)); err != nil {
				return "", err
			}
		}
		label := esc(a.Label)
		if stockName(a.Font) && (a.Style == nil || a.Style.LabelImage == "") {
			var err error
			name := fmt.Sprintf("stock-slot-%d", e.Slot)
			label, err = stockMarkup(a.Font, a.Label, a.Color, name, "."+name)
			if err != nil {
				return "", err
			}
		}
		if a.Style != nil && a.Style.LabelImage != "" {
			label = `<span class="label-source" style="visibility:hidden">` + label + `</span><span class="label-image" aria-hidden="true"></span>`
			pos := "left"
			if p.ID == 41 && e.Slot == 2 && v.Style != nil && v.Style.MapOverviewCentered { pos = "center" }
			fmt.Fprintf(&css, "#slot-%d .label-image{position:absolute;inset:8%% 3%%;background-size:contain;background-repeat:no-repeat;background-position:%s center;pointer-events:none}\n", e.Slot,pos)
			if zoom, x, y := v.Style.overviewCrop(); p.ID == 41 && e.Slot == 2 && zoom > 100 && a.Style.ButtonHeight > 0 {
				// A square viewport fits inside the original label-image area on the 16:9 canvas.
				side := math.Min(a.W*.94,a.Style.ButtonHeight*9/16*.84)
				left := "3%"
				if v.Style.MapOverviewCentered { left = fmt.Sprintf("calc(50%% - %.6fcqw)",side/2) }
				fmt.Fprintf(&css,"#slot-%d .label-image{inset:auto;left:%s;top:50%%;transform:translateY(-50%%);width:%.6fcqw;height:%.6fcqw;background-size:%d%% %d%%;background-position:%d%% %d%%}\n",e.Slot,left,side,side,zoom,zoom,x,y)
			}
		}
		fmt.Fprintf(&items, `<button id="slot-%d" class="entry" data-page="%d" data-slot="%d" data-action-id="%d" data-gxt-key="%s" data-target-page="%d" data-entry-type="%d" data-x="%d" data-y="%d" data-align="%d" disabled>%s</button>`, e.Slot, p.ID, e.Slot, e.Action, esc(e.Key), e.Target, e.Type, e.X, e.Y, e.Align, label)
	}
	content := `<main class="stage">` + layerMarkup(v.Layers) + pauseMapMarkup(v.PauseMap) + `<h1 class="` + titleClass + `">` + titleText + `</h1>` + items.String() + `</main>`
	head := `<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">`
	end := `</head><body>` + content + `</body></html>`
	if e := write(filepath.Join(dir, "style.css"), []byte(commonCSS+"\n"+css.String())); e != nil {
		return "", e
	}
	if e := write(filepath.Join(dir, "index.html"), []byte(head+`<link rel="stylesheet" href="style.css">`+end)); e != nil {
		return "", e
	}
	return head + `<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; img-src data:; font-src data:"><style>` + commonCSS + css.String() + inline.String() + `</style>` + end, nil
}

type Region struct{ Slot, L, T, R, B int }
type bakeInfo struct {
	X, Y, Width, Height float64
	Regions             []Region
}

func raster(c *cdp, doc string, p Page, w, h int, strict ...bool) ([]byte, []byte, []byte, error) {
	return rasterPass(c, doc, p, w, h, false, len(strict) > 0 && strict[0])
}
func rasterPass(c *cdp, doc string, p Page, w, h int, transparent, strict bool) ([]byte, []byte, []byte, error) {
	var frame struct {
		FrameTree struct {
			Frame struct {
				ID string `json:"id"`
			} `json:"frame"`
		} `json:"frameTree"`
	}
	if e := c.call("Page.getFrameTree", map[string]any{}, &frame); e != nil {
		return nil, nil, nil, e
	}
	if e := c.call("Page.setDocumentContent", map[string]any{"frameId": frame.FrameTree.Frame.ID, "html": doc}, nil); e != nil {
		return nil, nil, nil, e
	}
	var info bakeInfo
	expr := `(async()=>{await document.fonts.ready;await Promise.all([...document.images].map(i=>i.decode().catch(()=>{})));await new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)));const s=document.querySelector('.stage').getBoundingClientRect();return {X:s.x,Y:s.y,Width:s.width,Height:s.height,Regions:[...document.querySelectorAll('[data-slot]')].filter(e=>!['0','1'].includes(e.dataset.actionId)).map(e=>{const r=e.getBoundingClientRect();return {Slot:+e.dataset.slot,L:Math.max(0,Math.round(r.left-s.left)),T:Math.max(0,Math.round(r.top-s.top)),R:Math.min(Math.round(s.width),Math.round(r.right-s.left)),B:Math.min(Math.round(s.height),Math.round(r.bottom-s.top))}}).filter(r=>r.L<r.R&&r.T<r.B)}})()`
	if e := c.eval(expr, &info); e != nil {
		return nil, nil, nil, e
	}
	sw, sh := int(math.Round(info.Width)), int(math.Round(info.Height))
	if sw < 1 || sh < 1 || sw > w || sh > h || len(info.Regions) > 12 {
		return nil, nil, nil, errors.New("invalid stage layout")
	}
	var shot struct {
		Data string `json:"data"`
	}
	if e := c.call("Page.captureScreenshot", map[string]any{"format": "png", "captureBeyondViewport": false, "clip": map[string]any{"x": info.X, "y": info.Y, "width": sw, "height": sh, "scale": 1}}, &shot); e != nil {
		return nil, nil, nil, e
	}
	pngBytes, e := base64.StdEncoding.DecodeString(shot.Data)
	if e != nil {
		return nil, nil, nil, e
	}
	im, e := png.Decode(bytes.NewReader(pngBytes))
	if e != nil || im.Bounds().Dx() != sw || im.Bounds().Dy() != sh {
		return nil, nil, nil, errors.New("screenshot dimensions mismatch")
	}
	pixels := make([]byte, sw*sh*4)
	for y := 0; y < sh; y++ {
		for x := 0; x < sw; x++ {
			r, g, b, a := im.At(x+im.Bounds().Min.X, y+im.Bounds().Min.Y).RGBA()
			if !transparent && a != 65535 {
				return nil, nil, nil, errors.New("unexpected translucent stage")
			}
			i := (y*sw + x) * 4
			pixels[i], pixels[i+1], pixels[i+2], pixels[i+3] = byte(b>>8), byte(g>>8), byte(r>>8), byte(a>>8)
		}
	}
	meta := make([]byte, 24, 24+20*len(info.Regions))
	copy(meta, "SFM1")
	le.PutUint16(meta[4:], 1)
	le.PutUint16(meta[6:], uint16(p.ID))
	le.PutUint32(meta[8:], uint32(sw))
	le.PutUint32(meta[12:], uint32(sh))
	le.PutUint32(meta[16:], uint32(len(info.Regions)))
	le.PutUint32(meta[20:], uint32(len(pixels)))
	seen := map[int]bool{}
	for _, r := range info.Regions {
		if r.Slot < 0 || r.Slot >= 12 || seen[r.Slot] || p.Entries[r.Slot].Action <= 1 || r.L < 0 || r.T < 0 || r.R > sw || r.B > sh || r.L >= r.R || r.T >= r.B {
			return nil, nil, nil, errors.New("invalid hit region")
		}
		seen[r.Slot] = true
		for _, n := range []int{r.Slot, r.L, r.T, r.R, r.B} {
			meta = le.AppendUint32(meta, uint32(n))
		}
	}
	if fullStatic(p.ID) || strict {
		for i, r := range info.Regions {
			for _, q := range info.Regions[i+1:] {
				if r.L < q.R && q.L < r.R && r.T < q.B && q.T < r.B {
					return nil, nil, nil, fmt.Errorf("page %d: clickable slots %d and %d overlap; move them apart", p.ID, r.Slot, q.Slot)
				}
			}
		}
		for _, entry := range p.Entries {
			if entry.Action > 1 && !seen[entry.Slot] {
				return nil, nil, nil, fmt.Errorf("page %d: interactive button %d is outside viewport", p.ID, entry.Slot)
			}
		}
	}
	return encodeTXD(fmt.Sprintf("page_%02d", p.ID), sw, sh, pixels), meta, pngBytes, nil
}

// Reference files are copies, never the user's installation. Relative names are generated locally.
type Imported struct {
	GameRoot    string
	SourceFiles map[string][]byte
	Assets      []Asset
	Warnings    []string
	ExeHash     string
	Verified    bool
	Text        map[string]TextRecord
}

func under(path, root string) bool {
	r, e := filepath.Rel(root, path)
	return e == nil && r != ".." && !strings.HasPrefix(r, ".."+string(os.PathSeparator))
}
const defaultINI = "[MenuForge]\nEnabled=1\nToggleVK=120\nTextureCache=1\nFullStaticMenus=1\nNativeContentBackgrounds=0\nLiveNativeStyles=1\nLiveRows=1\nLiveTextAtlas=1\nExperimentalMapWidget=1\nNativeMap=0\nSharedRadarOverlay=0\nRoadRouting=1\nDrivingGPS=1\nDrivingGPSWidth=0\nNativeCursorShadow=0\nHideWindowsCursor=1\nDirectRadioSelection=1\n; F9: toggle custom/vanilla. TextureCache=0 uses transient textures.\n"

func exportWorkspace(ctx context.Context, browser, parent string, t Theme, imported Imported, w, h int) (string, error) {
	return compileWorkspace(ctx, browser, parent, t, imported, w, h, false)
}
type progressKey struct{}
func compileWorkspace(ctx context.Context, browser, parent string, t Theme, imported Imported, w, h int, staging bool) (string, error) {
	if e := t.validate(); e != nil {
		return "", e
	}
	if w < 320 || h < 180 || w > 4096 || h > 4096 || w%16 != 0 || h%9 != 0 || w*9 != h*16 {
		return "", errors.New("choose exact 16:9 output, 320x180 through 4096 limit")
	}
	parent, e := filepath.Abs(parent)
	if e != nil {
		return "", e
	}
	parent, e = filepath.EvalSymlinks(parent)
	if e != nil {
		return "", e
	}
	if !staging {
		if imported.GameRoot != "" && under(parent, imported.GameRoot) {
			return "", errors.New("export outside original game folder, then copy the completed workspace manually")
		}
		for dir := parent; ; dir = filepath.Dir(dir) {
			if _, e = os.Stat(filepath.Join(dir, "gta_sa.exe")); e == nil {
				return "", errors.New("export outside GTA installation")
			}
			if filepath.Dir(dir) == dir {
				break
			}
		}
	}
	final := filepath.Join(parent, "menuforge")
	if _, err := os.Lstat(final); !os.IsNotExist(err) {
		return "", errors.New("export destination already exists; choose a new parent folder")
	}
	dest, e := os.MkdirTemp(parent, ".menuforge-export-")
	if e != nil {
		return "", e
	}
	success := false
	defer func() {
		if !success {
			os.RemoveAll(dest)
		}
	}()
	c, cleanup, e := openRenderer(ctx, browser, w, h)
	if e != nil {
		return "", e
	}
	defer func(){ cleanup() }()
	if e = exportCursor(c, t.Cursor, dest); e != nil {
		return "", e
	}
	if e = writeJSON(filepath.Join(dest, "theme.json"), t); e != nil {
		return "", e
	}
	if e = write(filepath.Join(dest, "menu_table.bin"), nativeRaw); e != nil {
		return "", e
	}
	var manifest []map[string]any
	var index strings.Builder
	index.WriteString("<!doctype html><meta charset=utf-8><title>MenuForge workspace</title><h1>MenuForge pages</h1><p>Offline previews only</p><ul>")
	for _, p := range native.Pages {
		// Bound renderer lifetime so Chromium does not accumulate page/atlas state.
		if p.ID > 0 && p.ID%11 == 0 {
			cleanup()
			c, cleanup, e = openRenderer(ctx, browser, w, h)
			if e != nil { cleanup = func(){}; return "", e }
		}
		if e = ctx.Err(); e != nil {
			return "", e
		}
		name := fmt.Sprintf("%02d", p.ID)
		dir := filepath.Join(dest, name)
		if e = os.Mkdir(dir, 0755); e != nil {
			return "", e
		}
		if e = write(filepath.Join(dir, "native.json"), nativeJSON.Pages[p.ID]); e != nil {
			return "", e
		}
		doc, e := pageHTML(p, t.page(p.ID), dir)
		if e != nil {
			return "", e
		}
		doc,e=exportSprites(c,p,t.page(p.ID),doc,dir,w,h)
  if e!=nil{return "",fmt.Errorf("page %s artwork: %w",name,e)}
  txd, layout, _, e := raster(c, doc, p, w, h)
		if e != nil {
			return "", fmt.Errorf("page %s: %w", name, e)
		}
		if e = write(filepath.Join(dir, "menu.txd"), txd); e != nil {
			return "", e
		}
		if e = write(filepath.Join(dir, "layout.sfm"), layout); e != nil {
			return "", e
		}
		if e = write(filepath.Join(dir, "style.hst"), styleRecord(p.ID, t.Pages[strconv.Itoa(p.ID)])); e != nil {
			return "", e
		}
		if e = write(filepath.Join(dir, "labels.hlt"), labelRecord(p, t.Pages[strconv.Itoa(p.ID)])); e != nil {
			return "", e
		}
		if e = write(filepath.Join(dir, "widgets.hwr"), widgetLayout(p, t.Pages[strconv.Itoa(p.ID)])); e != nil {
			return "", e
		}
		if e = writeJSON(filepath.Join(dir, "widgets.json"), widgetRecords(p, t.Pages[strconv.Itoa(p.ID)])); e != nil {
			return "", e
		}
		if !pauseMapLayoutClear(layout, t.Pages[strconv.Itoa(p.ID)].PauseMap) {
			return "", fmt.Errorf("page %02d: keep live map preview clear of clickable buttons",p.ID)
		}
		if p.ID == 5 && !mapLayoutClear(layout, t.Pages[strconv.Itoa(p.ID)].Map) {
			return "", fmt.Errorf("page 05: keep the Back button outside the interactive map viewport")
		}
		motionDoc, motionLayout := doc, layout
		if liveRows(p.ID) {
			liveDoc := strings.Replace(doc, "</style>", `.stage .entry .stock-label,.stage .label-image{visibility:hidden!important}.stage .entry{color:transparent!important;text-shadow:none!important;white-space:nowrap!important;overflow:hidden!important;line-height:1.05!important;padding:.25cqw .6cqw!important}.stage .entry[data-action-id="1"]{visibility:hidden!important}</style>`, 1)
			v := t.Pages[strconv.Itoa(p.ID)]
			if v.Style == nil || (!v.Style.BakedTitle && v.Style.TitleImage == "") {
				liveDoc = strings.Replace(liveDoc, "</style>", ".stage .title{visibility:hidden!important}</style>", 1)
			}
			if v.Style != nil && v.Style.PanelFill != "" && (p.ID == 0 || p.ID == 2) {
				q := v.Content
				if q == nil {
					if p.ID == 0 {
						q = &MapWidget{X: 42, Y: 12, W: 53, H: 76}
					} else {
						q = &MapWidget{X: 7, Y: 18, W: 86, H: 60}
					}
				}
				panel := fmt.Sprintf(".stage::before{content:'';position:absolute;left:%g%%;top:%g%%;width:%g%%;height:%g%%;background:%s;border:1px solid #ffffff22;border-radius:.3cqw}", q.X, q.Y, q.W, q.H, v.Style.PanelFill)
				liveDoc = strings.Replace(liveDoc, "</style>", panel+"</style>", 1)
			}
			lt, lm, _, err := raster(c, liveDoc, p, w, h, true)
			if err != nil {
				return "", fmt.Errorf("page %s live row layout: %w", name, err)
			}
			motionDoc, motionLayout = liveDoc, lm
			if p.ID == 33 && !extensionLayoutClear(lm, widgetLayout(p, t.Pages[strconv.Itoa(p.ID)])) {
				return "", fmt.Errorf("page 33: reserve a nonoverlapping extension area for Mod Loader")
			}
			if err = write(filepath.Join(dir, "live.txd"), lt); err != nil {
				return "", err
			}
			if err = write(filepath.Join(dir, "live.sfm"), lm); err != nil {
				return "", err
			}
		}
		if atlasPage(p.ID) {
			if err := textAtlas(c, p, t.page(p.ID), dir); err != nil {
				return "", fmt.Errorf("page %s text atlas: %w", name, err)
			}
		}
		if nativeBackground(p.ID) {
			hide := ".stage .title,.stage .entry{display:none!important}</style>"
			v := t.Pages[strconv.Itoa(p.ID)]
			if (p.ID == 33 || p.ID == 7) && v.Style != nil && (v.Style.BakedTitle || v.Style.TitleImage != "") {
				hide = ".stage .entry{display:none!important}</style>"
			}
			bgDoc := strings.Replace(doc, "</style>", hide, 1)
			bgPage := p
			bgPage.Entries = nil
			bgTXD, bgLayout, _, err := raster(c, bgDoc, bgPage, w, h)
			if err != nil {
				return "", fmt.Errorf("page %s background: %w", name, err)
			}
			if err = write(filepath.Join(dir, "background.txd"), bgTXD); err != nil {
				return "", err
			}
			if err = write(filepath.Join(dir, "background.sfm"), bgLayout); err != nil {
				return "", err
			}
		}
		record := map[string]any{"page": p.ID, "width": w, "height": h, "txd_sha256": hash(txd), "layout_sha256": hash(layout), "pixel_sha256": hash(txd[144 : len(txd)-24])}
		if atlasPage(p.ID) {
			for _, a := range []struct{ name, key string }{{"text.txd", "text_sha256"}, {"text.hat", "text_layout_sha256"}} {
				b, err := os.ReadFile(filepath.Join(dir, a.name))
				if err != nil {
					return "", err
				}
				record[a.key] = hash(b)
			}
		}
		if m := t.Pages[strconv.Itoa(p.ID)].Motion; m != nil {
			if err := exportMotion(c, p, *m, motionDoc, dir, w, h, motionLayout, record); err != nil {
				return "", err
			}
		}
		if m:=t.Pages[strconv.Itoa(p.ID)].compiledArt();m!="" {
            art,err:=encodeMapArt(m);if err!=nil{return "",fmt.Errorf("page %s map artwork: %w",name,err)}
            if err=write(filepath.Join(dir,"map-preview.hmp"),art);err!=nil{return "",err};record["map_preview_sha256"]=hash(art)
        }
		manifest = append(manifest, record)
  if done,ok:=ctx.Value(progressKey{}).(*atomic.Int32);ok{done.Store(int32(len(manifest)))}
		fmt.Fprintf(&index, `<li><a href="%s/index.html">%s %s</a></li>`, name, name, html.EscapeString(p.Symbol))
	}
	index.WriteString("</ul><p><a href=\"For%20AI%20HTML/README.md\">AI-assisted theme editing guide</a></p>")
	if e = write(filepath.Join(dest, "index.html"), []byte(index.String())); e != nil {
		return "", e
	}
	if len(imported.SourceFiles) > 0 {
		ref := filepath.Join(dest, "reference")
		if e = os.Mkdir(ref, 0755); e != nil {
			return "", e
		}
		var records []map[string]any
		keys := make([]string, 0, len(imported.SourceFiles))
		for k := range imported.SourceFiles {
			keys = append(keys, k)
		}
		sort.Strings(keys)
		for _, k := range keys {
			b := imported.SourceFiles[k]
			if e = write(filepath.Join(ref, k), b); e != nil {
				return "", e
			}
			records = append(records, map[string]any{"file": k, "sha256": hash(b), "role": assetRole(k)})
		}
		if imported.Text != nil {
			if e = writeJSON(filepath.Join(ref, "gxt-menu-keys.json"), imported.Text); e != nil {
				return "", e
			}
		}
		if e = writeJSON(filepath.Join(ref, "manifest.json"), records); e != nil {
			return "", e
		}
	}
	manifestRoot := map[string]any{"schema": 7, "native_sha256": baseline, "pages": manifest, "source_exe_sha256": imported.ExeHash, "native_exe_verified": imported.Verified, "limitations": "Static replacement, live native row capture, and special native viewports; not vanilla visual parity."}
	if t.Cursor != nil {
		for _, f := range []string{"cursor.txd", "cursor.hcr"} {
			b, err := os.ReadFile(filepath.Join(dest, f))
			if err != nil {
				return "", err
			}
			manifestRoot[f+"_sha256"] = hash(b)
		}
	}
	sums, err := compactGenerated(dest)
	if err != nil { return "", err }
	manifestRoot["asset_storage"] = "MFC1-or-raw"
	manifestRoot["asset_sha256"] = sums
	if e = writeJSON(filepath.Join(dest, "manifest.json"), manifestRoot); e != nil {
		return "", e
	}
	if e = write(filepath.Join(dest, "menuforge.ini"), []byte(defaultINI)); e != nil {
		return "", e
	}
	if e = write(filepath.Join(dest, "INSTALL.txt"), []byte(workspaceInstall)); e != nil {
		return "", e
	}
	// Include portable instructions even when the workspace is shared without source.
	if e = exportAIGuides(dest); e != nil {
		return "", e
	}
	// Publish only when the entire workspace and its native identity exist.
	if raw, err := os.ReadFile(filepath.Join(dest, "menu_table.bin")); err != nil || !bytes.Equal(raw, nativeRaw) {
		return "", errors.New("export native identity verification failed")
	}
	if _, err := os.Lstat(final); !os.IsNotExist(err) {
		return "", errors.New("export destination appeared during compilation")
	}
	if e = os.Rename(dest, final); e != nil {
		return "", e
	}
	success = true
	return final, nil
}
