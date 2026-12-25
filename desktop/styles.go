package main

import (
	"fmt"
	"math"
	"strconv"
	"strings"
)

// Optional presentation extensions preserve schema-1 legacy workspaces byte-for-byte
// when omitted. Native identities remain independent of these fields.
type EntryStyle struct {
	ButtonHeight   float64 `json:"button_height,omitempty"` // static page hit-box height, percent of canvas
	NoFill         bool    `json:"no_fill,omitempty"`
	Gradient       string  `json:"gradient,omitempty"`
	Angle          int     `json:"angle,omitempty"`
	Weight         int     `json:"weight,omitempty"`
	Italic         bool    `json:"italic,omitempty"`
	Align          string  `json:"align,omitempty"`
	Radius         float64 `json:"radius,omitempty"`
	Tracking       float64 `json:"tracking,omitempty"`
	Border         string  `json:"border,omitempty"`
	BorderWidth    float64 `json:"border_width,omitempty"`
	NativeLabel    bool    `json:"native_label,omitempty"`
	NativeFont     int     `json:"native_font,omitempty"`
	NativeScale    int     `json:"native_scale,omitempty"`
	NativeColor    string  `json:"native_color,omitempty"`
	KeepNativeText bool    `json:"keep_native_text,omitempty"`
	LabelImage     string  `json:"label_image,omitempty"`
	ValueImage     string  `json:"value_image,omitempty"`
	LabelOverride  bool    `json:"label_override,omitempty"`
	ValueText      string  `json:"value_text,omitempty"`
	ValueFont      string  `json:"value_font,omitempty"`
	ValueColor     string  `json:"value_color,omitempty"`
	ValueSize      float64 `json:"value_size,omitempty"`
	ValueWeight    int     `json:"value_weight,omitempty"`
	ValueItalic    bool    `json:"value_italic,omitempty"`
}
type RadarStyle struct {
	Scale int `json:"scale"`
	Opacity int `json:"opacity"`
	Tint string `json:"tint"`
}

func (r RadarStyle) valid() bool {
	return r.Scale >= 50 && r.Scale <= 200 && r.Opacity >= 0 && r.Opacity <= 100 && colorRE.MatchString(r.Tint)
}

type PageStyle struct {
 MapRadarHidden []int `json:"map_radar_hidden,omitempty"`
 RouteOutline string `json:"route_outline,omitempty"`
 RouteEdge *int `json:"route_edge,omitempty"`
 RouteOpacity *int `json:"route_opacity,omitempty"`
 MapInfo bool `json:"map_info,omitempty"`
 RouteDash bool `json:"route_dash,omitempty"`
 RouteColor string `json:"route_color,omitempty"`
 RouteWidth int `json:"route_width,omitempty"`
 MainArt string `json:"main_art,omitempty"`
 FullMap bool `json:"full_map,omitempty"`
 HideDriving bool `json:"hide_driving,omitempty"`
 DrivingWidth int `json:"driving_width,omitempty"`
 GPS bool `json:"gps,omitempty"`
 ButtonPulse bool `json:"button_pulse,omitempty"`
 RadarArt map[string]string `json:"map_radar_art,omitempty"`
 MapLegendScale int `json:"map_legend_scale,omitempty"`
	MapLegendIcon *RadarStyle `json:"map_legend_icon,omitempty"`
	MapRadarIcons map[string]RadarStyle `json:"map_radar_icons,omitempty"`
	MapOverviewZoom int `json:"map_overview_zoom,omitempty"`
	MapOverviewPanX *int `json:"map_overview_pan_x,omitempty"`
	MapOverviewPanY *int `json:"map_overview_pan_y,omitempty"`
	MapOverviewBlips bool `json:"map_overview_blips,omitempty"`
	MapOverviewBlipColor string `json:"map_overview_blip_color,omitempty"`
	MapOverviewBlipSize int `json:"map_overview_blip_size,omitempty"`
	MapOverviewSpriteIDs []int `json:"map_overview_sprite_ids,omitempty"`
	MapOverviewCentered bool `json:"map_overview_centered,omitempty"`
	MapTerrainTint string `json:"map_terrain_tint,omitempty"`
	MapWaterColor string `json:"map_water_color,omitempty"`
	MapUnrevealedColor string `json:"map_unrevealed_color,omitempty"`
	MapUnrevealedOpacity *int `json:"map_unrevealed_opacity,omitempty"`
	MapOverviewWaypoint bool `json:"map_overview_waypoint,omitempty"`
	MapOverviewWaypointColor string `json:"map_overview_waypoint_color,omitempty"`
	MapLegendX *float64 `json:"map_legend_x,omitempty"`
	MapLegendY *float64 `json:"map_legend_y,omitempty"`
	MapLegendFill string `json:"map_legend_fill,omitempty"`
	MapLegendOpacity *int `json:"map_legend_opacity,omitempty"`
	MapBackground string  `json:"map_background,omitempty"`
	MapOverviewPlayer bool `json:"map_overview_player,omitempty"`
	MapOverviewSize int `json:"map_overview_size,omitempty"`
	MapOverviewColor string `json:"map_overview_color,omitempty"`
	MapHideLegend bool    `json:"map_hide_legend,omitempty"`
	MapHideBlips  bool    `json:"map_hide_blips,omitempty"`
	MapHideGangs  bool    `json:"map_hide_gangs,omitempty"`
	MapIconOpacity *int `json:"map_icon_opacity,omitempty"`
	CompactLegend bool `json:"compact_legend,omitempty"`
 MapLegendHidden []int `json:"map_legend_hidden,omitempty"`
	MapIconScale  int     `json:"map_icon_scale,omitempty"`
	MapIconTint   string  `json:"map_icon_tint,omitempty"`
	Hover       string   `json:"hover,omitempty"`
	Pressed     string   `json:"pressed,omitempty"`
	FocusTint   int      `json:"focus_tint,omitempty"`
	RevealMS    int      `json:"reveal_ms,omitempty"`
	Marker      string   `json:"marker,omitempty"`
	Gradient    string   `json:"gradient,omitempty"`
	Angle       int      `json:"angle,omitempty"`
	ImageFit    string   `json:"image_fit,omitempty"`
	ImageX      *float64 `json:"image_x,omitempty"`
	ImageY      *float64 `json:"image_y,omitempty"`
	TitleX      *float64 `json:"title_x,omitempty"`
	TitleY      *float64 `json:"title_y,omitempty"`
	TitleSize   float64  `json:"title_size,omitempty"`
	TitleFont   string   `json:"title_font,omitempty"`
	TitleWeight int      `json:"title_weight,omitempty"`
	TitleItalic bool     `json:"title_italic,omitempty"`
	Selection   string   `json:"selection,omitempty"`
	FadeCurve   string   `json:"fade_curve,omitempty"`
	FadeMS      int      `json:"fade_ms,omitempty"`
	// Native fonts retain native glyph mapping and dynamic strings. 0=unchanged, 1..4=game style 0..3.
	NativeFont   int     `json:"native_font,omitempty"`
	NativeScale  int     `json:"native_scale,omitempty"`
	NativeTint   string  `json:"native_tint,omitempty"`
	NativeTitle  bool    `json:"native_title,omitempty"`
	BakedTitle   bool    `json:"baked_title,omitempty"`
	PanelFill    string  `json:"panel_fill,omitempty"`
	TitleImage   string  `json:"title_image,omitempty"`
	TitleImageW  float64 `json:"title_image_w,omitempty"`
	TitleImageH  float64 `json:"title_image_h,omitempty"`
	PanelFont    string  `json:"panel_font,omitempty"`
	PanelSize    float64 `json:"panel_size,omitempty"`
	PanelColor   string  `json:"panel_color,omitempty"`
	PanelWeight  int     `json:"panel_weight,omitempty"`
	PanelItalic  bool    `json:"panel_italic,omitempty"`
	HelperFont   string  `json:"helper_font,omitempty"`
	HelperSize   float64 `json:"helper_size,omitempty"`
	HelperColor  string  `json:"helper_color,omitempty"`
	HelperWeight int     `json:"helper_weight,omitempty"`
	HelperItalic bool    `json:"helper_italic,omitempty"`
	HelperImage  string  `json:"helper_image,omitempty"`
	HelperText   string  `json:"helper_text,omitempty"`
	SliderFill   string  `json:"slider_fill,omitempty"`
	SliderEmpty  string  `json:"slider_empty,omitempty"`
	SliderHeight int     `json:"slider_height,omitempty"`
}

// BriefBlock is an ordinal visible native message, relative to the content panel.
// Empty text and image preserve the current game-supplied message.
type BriefBlock struct {
	X       float64 `json:"x"`
	Y       float64 `json:"y"`
	W       float64 `json:"w"`
	H       float64 `json:"h"`
	Font    string  `json:"font,omitempty"`
	Size    float64 `json:"size,omitempty"`
	Color   string  `json:"color,omitempty"`
	Weight  int     `json:"weight,omitempty"`
	Italic  bool    `json:"italic,omitempty"`
	Align   string  `json:"align,omitempty"`
	Leading int     `json:"leading,omitempty"`
	Text    string  `json:"text,omitempty"`
	Image   string  `json:"image,omitempty"`
}

func briefValid(b []BriefBlock, p int, fontData FontSources) bool {
	if len(b) == 0 {
		return true
	}
	if p != 2 || len(b) != 4 {
		return false
	}
	for i, r := range b {
		if !num(r.X, 0, 100) || !num(r.Y, 0, 100) || !num(r.W, 5, 100) || !num(r.H, 5, 100) || r.X+r.W > 100.00001 || r.Y+r.H > 100.00001 || !validLiveFont(r.Font, fontData) || !optionalColor(r.Color) || !weight(r.Weight) || !(r.Size == 0 || num(r.Size, .5, 12)) || !oneOf(r.Align, "", "left", "center", "right") || !(r.Leading == 0 || r.Leading >= 80 && r.Leading <= 200) || len([]rune(r.Text)) > 512 || !validImageAsset(r.Image) {
			return false
		}
		for _, q := range b[:i] {
			if r.X < q.X+q.W && q.X < r.X+r.W && r.Y < q.Y+q.H && q.Y < r.Y+r.H {
				return false
			}
		}
	}
	return true
}

// Role-specific appearance for text emitted by audited native callsites.
type ContentTextRole struct {
	Text   string  `json:"text,omitempty"`
	Font   string  `json:"font,omitempty"`
	Size   float64 `json:"size,omitempty"`
	Color  string  `json:"color,omitempty"`
	Weight int     `json:"weight,omitempty"`
	Italic bool    `json:"italic,omitempty"`
	Image  string  `json:"image,omitempty"`
}

func roleCount(p int) int {
	switch p {
	case 0, 5:
		return 2
	case 38:
		return 4
	}
	return 0
}
func rolesValid(r []ContentTextRole, p int, data FontSources) bool {
	if len(r) == 0 {
		return true
	}
	if len(r) != roleCount(p) {
		return false
	}
	for _, v := range r {
		if !validLiveFont(v.Font, data) || !optionalColor(v.Color) || !weight(v.Weight) || !(v.Size == 0 || num(v.Size, .5, 12)) || !validImageAsset(v.Image) || len([]rune(v.Text)) > 512 {
			return false
		}
	}
	return true
}
func defaultBriefBlocks() []BriefBlock {
	b := make([]BriefBlock, 4)
	for i := range b {
		b[i] = BriefBlock{X: 2, Y: 2 + float64(i)*24, W: 96, H: 22, Leading: 120}
	}
	return b
}

type MapWidget struct {
	X float64 `json:"x"`
	Y float64 `json:"y"`
	W float64 `json:"w"`
	H float64 `json:"h"`
	// Capture is explicitly experimental. Native input is retained at full size in mouse mode.
	Enabled bool `json:"enabled"`
}

func optionalColor(s string) bool { return s == "" || colorRE.MatchString(s) }
func oneOf(s string, a ...string) bool {
	for _, x := range a {
		if x == s {
			return true
		}
	}
	return false
}
func optNum(v *float64, lo, hi float64) bool { return v == nil || num(*v, lo, hi) }
func weight(v int) bool                      { return v == 0 || (v >= 100 && v <= 900 && v%100 == 0) }
func validImageAsset(s string) bool          { _, _, err := assetData(s, imageTypes); return err == nil }
func validLiveFont(s string, data FontSources) bool {
	return (s == "" || s == "native" || fonts[s] != "") && (!(strings.HasPrefix(s, "custom") || stockName(s)) || data[s] != "")
}
func (s *EntryStyle) valid() bool {
	return s == nil || ((s.ButtonHeight == 0 || num(s.ButtonHeight, 1, 100)) && validImageAsset(s.LabelImage) && validImageAsset(s.ValueImage) && len([]rune(s.ValueText)) <= 512 && optionalColor(s.ValueColor) && (s.ValueSize == 0 || num(s.ValueSize, .5, 20)) && weight(s.ValueWeight) && optionalColor(s.Gradient) && optionalColor(s.Border) && optionalColor(s.NativeColor) && s.NativeFont >= 0 && s.NativeFont <= 4 && (s.NativeScale == 0 || (s.NativeScale >= 50 && s.NativeScale <= 150)) && s.Angle >= 0 && s.Angle <= 360 && weight(s.Weight) && oneOf(s.Align, "", "left", "center", "right") && num(s.Radius, 0, 5) && num(s.Tracking, -.25, 1) && num(s.BorderWidth, 0, 1))
}
func (s *PageStyle) valid(fontData FontSources) bool {
	return s == nil || (optionalColor(s.Hover) && optionalColor(s.Pressed) && s.FocusTint >= 0 && s.FocusTint <= 60 && s.RevealMS >= 0 && s.RevealMS <= 1000 && oneOf(s.Marker, "", "underline", "rail", "corners", "none", "top") && validImageAsset(s.TitleImage) && validImageAsset(s.HelperImage) && len([]rune(s.HelperText)) <= 512 && (s.TitleImageW == 0 || num(s.TitleImageW, 1, 100)) && (s.TitleImageH == 0 || num(s.TitleImageH, 1, 100)) && validLiveFont(s.PanelFont, fontData) && validLiveFont(s.HelperFont, fontData) && optionalColor(s.PanelColor) && optionalColor(s.HelperColor) && (s.PanelSize == 0 || num(s.PanelSize, .5, 12)) && (s.HelperSize == 0 || num(s.HelperSize, .5, 12)) && weight(s.PanelWeight) && weight(s.HelperWeight) && optionalColor(s.PanelFill) && optionalColor(s.Gradient) && optionalColor(s.Selection) && optionalColor(s.NativeTint) && optionalColor(s.SliderFill) && optionalColor(s.SliderEmpty) && (s.SliderHeight == 0 || (s.SliderHeight >= 30 && s.SliderHeight <= 100)) && s.Angle >= 0 && s.Angle <= 360 && oneOf(s.ImageFit, "", "cover", "contain", "stretch") && optNum(s.ImageX, 0, 100) && optNum(s.ImageY, 0, 100) && optNum(s.TitleX, 0, 95) && optNum(s.TitleY, 0, 95) && (s.TitleSize == 0 || num(s.TitleSize, .5, 12)) && (s.TitleFont == "" || fonts[s.TitleFont] != "") && validLiveFont(s.TitleFont, fontData) && weight(s.TitleWeight) && oneOf(s.FadeCurve, "", "smooth", "in", "out") && s.FadeMS >= 0 && s.FadeMS <= 1000 && s.NativeFont >= 0 && s.NativeFont <= 4 && (s.NativeScale == 0 || (s.NativeScale >= 75 && s.NativeScale <= 125)))
}
func (s *PageStyle) hasMapTerrain() bool {
	return s != nil && (s.MapTerrainTint != "" || s.MapWaterColor != "" || s.MapUnrevealedColor != "" || s.MapUnrevealedOpacity != nil)
}

func (s *PageStyle) hasMapLegend() bool {
	return s != nil && (s.MapLegendX != nil || s.MapLegendY != nil || s.MapLegendFill != "" || s.MapLegendOpacity != nil)
}

func (s *PageStyle) routeExtras() bool {
 return s.CompactLegend||len(s.MapRadarHidden)>0||s.RouteOutline!=""||s.RouteEdge!=nil||s.RouteOpacity!=nil
}
func (s *PageStyle) legendMask() (uint64, bool) {return iconMask(s.MapLegendHidden)}
func iconMask(ids []int)(uint64,bool){
	var mask uint64
	for _, id := range ids {
		if id < 1 || id > 63 || mask&(1<<id) != 0 { return 0, false }
		mask |= 1 << id
	}
	return mask, true
}

func (s *PageStyle) extendedMap() bool {
	return s.routeExtras() || s.HideDriving || s.DrivingWidth!=0 || s.MapInfo || s.RouteDash || s.RouteColor!="" || s.RouteWidth!=0 || s.FullMap || s.GPS || s.MainArt!="" || s.MapLegendScale != 0 || s.MapLegendIcon != nil || len(s.MapRadarIcons) != 0 || s.MapIconOpacity != nil || len(s.MapLegendHidden) != 0
}

func (s *PageStyle) mapAppearance(p int) bool {
	if s == nil {
		return true
	}
	if !(s.extendedMap() || s.MapHideLegend || s.MapHideBlips || s.MapHideGangs || s.MapIconScale != 0 || s.MapIconTint != "" || s.MapBackground != "" || s.hasMapLegend() || s.hasMapTerrain()) {
		return true
	}
	if _,ok:=iconMask(s.MapRadarHidden);!ok{return false}
 if !optionalColor(s.RouteOutline)||s.RouteEdge!=nil&&(*s.RouteEdge<0||*s.RouteEdge>5)||s.RouteOpacity!=nil&&(*s.RouteOpacity<0||*s.RouteOpacity>100){return false}
 if s.DrivingWidth<0||s.DrivingWidth>10||!optionalColor(s.RouteColor)||s.RouteWidth<0||s.RouteWidth>10||!validMapArt(s.MainArt){return false}
 if s.MapLegendScale!=0 && (s.MapLegendScale<50 || s.MapLegendScale>175) {return false}
 if s.MapLegendIcon != nil && !s.MapLegendIcon.valid() { return false }
	for key, icon := range s.MapRadarIcons {
		id, err := strconv.Atoi(key)
		if err != nil || id < 1 || id > 63 || strconv.Itoa(id) != key || !icon.valid() { return false }
	}
	if _, ok := s.legendMask(); !ok { return false }
	if a := s.MapIconOpacity; a != nil && (*a < 0 || *a > 100) { return false }
	return p == 5 && (s.MapIconScale == 0 || (s.MapIconScale >= 50 && s.MapIconScale <= 200)) && optionalColor(s.MapIconTint) && optionalColor(s.MapBackground) && optNum(s.MapLegendX, 0, 100) && optNum(s.MapLegendY, 0, 100) && optionalColor(s.MapLegendFill) && optionalColor(s.MapTerrainTint) && optionalColor(s.MapWaterColor) && optionalColor(s.MapUnrevealedColor) && (s.MapUnrevealedOpacity == nil || (*s.MapUnrevealedOpacity >= 0 && *s.MapUnrevealedOpacity <= 100)) && (s.MapLegendOpacity == nil || (*s.MapLegendOpacity >= 0 && *s.MapLegendOpacity <= 100))
}

func (m *MapWidget) valid(p int) bool {
	return m == nil || (p == 5 && num(m.X, 0, 80) && num(m.Y, 0, 80) && num(m.W, 20, 100) && num(m.H, 20, 100) && m.X+m.W <= 100.00001 && m.Y+m.H <= 100.00001)
}
func gradient(a, b string, angle int) string {
	return fmt.Sprintf("linear-gradient(%ddeg,%s,%s)", angle, a, b)
}
func entryCSS(a VisualEntry) string {
	s := a.Style
	if s == nil {
		return ""
	}
	var b strings.Builder
	if s.ButtonHeight != 0 {
		fmt.Fprintf(&b, "height:%g%%;overflow:hidden;", s.ButtonHeight)
	}
	if s.NoFill {
		b.WriteString("background:transparent;")
	} else if s.Gradient != "" {
		fmt.Fprintf(&b, "background:%s;", gradient(a.Fill, s.Gradient, s.Angle))
	}
	if s.Weight != 0 {
		fmt.Fprintf(&b, "font-weight:%d;", s.Weight)
	}
	if s.Italic {
		b.WriteString("font-style:italic;")
	}
	if s.Align != "" {
		fmt.Fprintf(&b, "text-align:%s;", s.Align)
	}
	if s.Radius != 0 {
		fmt.Fprintf(&b, "border-radius:%gcqw;", s.Radius)
	}
	if s.Tracking != 0 {
		fmt.Fprintf(&b, "letter-spacing:%gcqw;", s.Tracking)
	}
	if s.Border != "" && s.BorderWidth > 0 {
		fmt.Fprintf(&b, "box-shadow:inset 0 0 0 %gcqw %s;", s.BorderWidth, s.Border)
	}
	return b.String()
}
func pageStyleCSS(v VisualPage, imageURL string) string {
	s := v.Style
	if s == nil {
		return ""
	}
	var b, t strings.Builder
	if s.Gradient != "" {
		g := gradient(v.Background, s.Gradient, s.Angle)
		if imageURL != "" {
			fmt.Fprintf(&b, "background-image:url(\"%s\"),%s;", imageURL, g)
		} else {
			fmt.Fprintf(&b, "background-image:%s;", g)
		}
	}
	if s.ImageFit != "" {
		fit := s.ImageFit
		if fit == "stretch" {
			fit = "100% 100%"
		}
		fmt.Fprintf(&b, "background-size:%s;", fit)
	}
	if s.ImageX != nil || s.ImageY != nil {
		x, y := 50.0, 50.0
		if s.ImageX != nil {
			x = *s.ImageX
		}
		if s.ImageY != nil {
			y = *s.ImageY
		}
		fmt.Fprintf(&b, "background-position:%g%% %g%%;", x, y)
	}
	if s.TitleX != nil {
		fmt.Fprintf(&t, "left:%g%%;", *s.TitleX)
	}
	if s.TitleY != nil {
		fmt.Fprintf(&t, "top:%g%%;", *s.TitleY)
	}
	if s.TitleSize != 0 {
		fmt.Fprintf(&t, "font-size:%gcqw;", s.TitleSize)
	}
	if s.TitleFont != "" {
		fmt.Fprintf(&t, "font-family:%s;", fonts[s.TitleFont])
	}
	if s.TitleWeight != 0 {
		fmt.Fprintf(&t, "font-weight:%d;", s.TitleWeight)
	}
	if s.TitleItalic {
		t.WriteString("font-style:italic;")
	}
	return ".stage{" + b.String() + "}.title{" + t.String() + "}\n"
}

// HST1 is a small verified runtime style record. No pointers or executable data.
func styleRecord(p int, v VisualPage) []byte {
	b := make([]byte, 64)
	copy(b, "HST1")
	le.PutUint32(b[4:], uint32(p))
	s := v.Style
	put := func(i int, n uint32) { le.PutUint32(b[i:], n) }
	rgb := func(s string, fallback uint32) uint32 {
		if s == "" {
			return fallback
		}
		n, _ := strconv.ParseUint(s[1:], 16, 32)
		return uint32(n)
	}
	put(8, 0xffffcc66)
	put(20, 100)
	put(24, 0xffffff)
	put(56, 100)
	if s != nil {
		put(8, 0xff000000|rgb(s.Selection, 0xffcc66))
		put(12, uint32(s.FadeMS)|map[string]uint32{"smooth": 1, "in": 2, "out": 3}[s.FadeCurve]<<16|map[string]uint32{"underline": 1, "rail": 2, "corners": 3, "none": 4, "top": 5}[s.Marker]<<18)
		if s.BakedTitle || s.TitleImage != "" {
			put(60, 1)
		}
		put(16, uint32(s.NativeFont))
		if s.NativeScale != 0 {
			put(20, uint32(s.NativeScale))
		}
		put(24, rgb(s.NativeTint, 0xffffff))
		if s.SliderFill != "" {
			put(48, 0xff000000|rgb(s.SliderFill, 0))
		}
		if s.SliderEmpty != "" {
			put(52, 0xff000000|rgb(s.SliderEmpty, 0))
		}
		if s.SliderHeight != 0 {
			put(56, uint32(s.SliderHeight))
		}
	}
	if s != nil && (s.Hover != "" || s.Pressed != "" || s.FocusTint != 0 || s.RevealMS != 0 || s.ButtonPulse) {
		b = append(b, make([]byte, 16)...)
		if s.Hover != "" {
			put(64, 0xff000000|rgb(s.Hover, 0))
		}
		if s.Pressed != "" {
			put(68, 0xff000000|rgb(s.Pressed, 0))
		}
		put(72, uint32(s.FocusTint))
		put(76, uint32(s.RevealMS))
  if s.ButtonPulse { b[79]|=128 }
	}
	if m := v.Map; m != nil && m.Enabled {
		put(28, 1)
		for i, f := range []float64{m.X, m.Y, m.W, m.H} {
			put(32+i*4, uint32(math.Round(f*100)))
		}
	}
	if p == 5 && v.Map != nil && v.Map.Enabled && s != nil && (s.extendedMap() || s.MapHideLegend || s.MapHideBlips || s.MapHideGangs || s.MapIconScale != 0 || s.MapIconTint != "" || s.MapBackground != "" || s.hasMapLegend() || s.hasMapTerrain()) {
		b = append(b, make([]byte, 96-len(b))...)
		var flags uint32
		if s.MapHideLegend { flags |= 1 }
		if s.MapHideBlips { flags |= 2 }
		if s.MapHideGangs { flags |= 4 }
		put(80, flags)
		scale := s.MapIconScale
		if scale == 0 { scale = 100 }
		put(84, uint32(scale))
		put(88, rgb(s.MapIconTint, 0xffffff))
		if s.MapBackground != "" { put(92, 0xff000000|rgb(s.MapBackground, 0)) }
		if s.extendedMap() || s.hasMapLegend() || s.hasMapTerrain() {
			b = append(b, make([]byte, 16)...)
			put(96, 0xffffffff)
			put(100, 0xffffffff)
			if s.MapLegendX != nil { put(96, uint32(math.Round(*s.MapLegendX*100))) }
			if s.MapLegendY != nil { put(100, uint32(math.Round(*s.MapLegendY*100))) }
			var flags uint32
			if s.MapLegendFill != "" { flags |= 0x100; put(104, rgb(s.MapLegendFill,0)) }
			if s.MapLegendOpacity != nil { flags |= 0x200 | uint32(math.Round(float64(*s.MapLegendOpacity)*255/100)) }
			put(108, flags)
		}
		if s.extendedMap() || s.hasMapTerrain() {
			b = append(b, make([]byte, 16)...)
			put(112, rgb(s.MapTerrainTint, 0xffffff))
			var flags uint32
			if s.MapWaterColor != "" { flags |= 0x100; put(116, rgb(s.MapWaterColor, 0)) }
			if s.MapUnrevealedColor != "" { flags |= 0x200; put(120, rgb(s.MapUnrevealedColor, 0)) }
			if s.MapUnrevealedOpacity != nil { flags |= 0x400 | uint32(math.Round(float64(*s.MapUnrevealedOpacity)*255/100)) }
			put(124, flags)
		}
		if s.extendedMap() {
			b = append(b, make([]byte, 528)...)
			a := 100
			if s.MapIconOpacity != nil { a = *s.MapIconOpacity }
			mask, _ := s.legendMask()
			put(128, uint32(a))
			put(132, uint32(mask))
			put(136, uint32(mask >> 32))
			legend := RadarStyle{100, 100, "#ffffff"}
			if s.MapLegendIcon != nil { legend = *s.MapLegendIcon }
			put(140, uint32(legend.Scale))
			put(144, uint32(legend.Opacity))
			put(148, rgb(legend.Tint, 0xffffff))
   flags:=uint32(0)
   if s.FullMap{flags|=1}
   if s.GPS{flags|=2}
   if s.routeExtras(){flags|=32}
   if s.HideDriving{flags|=64|32}
   if s.DrivingWidth!=0{flags|=uint32(s.DrivingWidth)<<8|32}
   if s.MainArt!=""{flags|=4}
   if s.MapLegendScale!=0||flags!=0||s.MapInfo||s.RouteDash||s.RouteWidth!=0||s.RouteColor!="" {scale:=s.MapLegendScale;if scale==0{scale=100};b=le.AppendUint32(b,uint32(scale))}
   if s.MapInfo{flags|=8}
   if s.RouteDash{flags|=16}
   if s.MapInfo||s.RouteDash||s.RouteWidth!=0||s.RouteColor!=""{flags|=32}
   if flags!=0{b=le.AppendUint32(b,flags)}
   if flags&32!=0{
    var color uint32
    if s.RouteColor!=""{color=0xff000000|rgb(s.RouteColor,0)}
    b=le.AppendUint32(b,color)
    b=le.AppendUint32(b,uint32(s.RouteWidth))
    if s.routeExtras(){
     mask,_:=iconMask(s.MapRadarHidden)
     b=le.AppendUint64(b,mask)
     b=le.AppendUint32(b,rgb(s.RouteOutline,0x0a141e))
     edge,opacity:=1,100
     if s.RouteEdge!=nil{edge=*s.RouteEdge}
     if s.RouteOpacity!=nil{opacity=*s.RouteOpacity}
     if s.CompactLegend{edge|=128}
     b=le.AppendUint32(b,uint32(edge|opacity<<8))
    }
   }
			for key, icon := range s.MapRadarIcons {
				id, err := strconv.Atoi(key)
				if err != nil || id < 1 || id > 63 { continue }
				offset := 152 + (id-1)*8
				put(offset, uint32(icon.Scale | icon.Opacity<<8))
				put(offset+4, rgb(icon.Tint, 0xffffff))
			}
		}
	}
	if p == 41 && s != nil && (s.MapOverviewPlayer || s.MapOverviewWaypoint || s.MapOverviewBlips) {
		zoom, panX, panY := s.overviewCrop()
		b = append(b, make([]byte, 96-len(b))...)
		var flags uint32
		if s.MapOverviewPlayer { flags |= 1 }
		if s.MapOverviewWaypoint { flags |= 2 }
		if s.MapOverviewBlips { flags |= 4 }
		if s.MapOverviewCentered { flags |= 8 }
		put(80, flags)
		size := s.MapOverviewSize
		if size == 0 { size = 3 }
		put(84, uint32(size))
		put(88, rgb(s.MapOverviewColor, 0x4deeff))
		a := v.Entries["2"]
		if a.Style != nil && a.Style.Border != "" { put(92, uint32(math.Round(a.Style.BorderWidth*100))) }
		if s.MapOverviewWaypoint || s.MapOverviewBlips || s.MapOverviewCentered || zoom > 100 {
			b = append(b, make([]byte,16)...)
			put(96, rgb(s.MapOverviewWaypointColor,0xffb44d))
		}
		if s.MapOverviewBlips || s.MapOverviewCentered || zoom > 100 {
			b = append(b, make([]byte,16)...)
			put(112, rgb(s.MapOverviewBlipColor,0xd9e7ef))
			size := s.MapOverviewBlipSize
			if size == 0 { size = 2 }
			put(116, uint32(size))
			low, high := overviewSpriteMasks(s.MapOverviewSpriteIDs)
			put(120, low)
			put(124, high)
		}
		if zoom > 100 {
			b = append(b, make([]byte,16)...)
			put(128,uint32(zoom));put(132,uint32(panX));put(136,uint32(panY))
		}
	}
	return b
}

// Empty sprite allow-list uses all supported coordinate sprite IDs; CODEWAY
// belongs to the separately configurable waypoint. Model validation rejects
// duplicates and unsupported IDs before exporting.
func (s *PageStyle) overviewCrop() (zoom, x, y int) {
	zoom, x, y = 100, 50, 50
	if s != nil {
		if s.MapOverviewZoom != 0 { zoom = s.MapOverviewZoom }
		if s.MapOverviewPanX != nil { x = *s.MapOverviewPanX }
		if s.MapOverviewPanY != nil { y = *s.MapOverviewPanY }
	}
	return
}

func overviewSpriteMasks(ids []int) (uint32, uint32) {
	if len(ids)==0 { return 0xfffffffe, 0xfffffdff }
	var low, high uint32
	for _, id := range ids {
		if id < 1 || id > 63 || id == 41 { continue }
		if id < 32 { low |= uint32(1) << uint(id) } else { high |= uint32(1) << uint(id-32) }
	}
	return low, high
}

// Native text uses the game's 8-bit glyph mapping. Never substitute GXT tokens,
// non-ASCII text, embedded control codes or long strings into the native renderer.
func safeNativeLabel(s string) bool {
	if len(s) == 0 || len(s) > 95 {
		return false
	}
	for _, c := range []byte(s) {
		if c < 32 || c > 126 || c == '~' {
			return false
		}
	}
	return true
}
func labelRecord(p Page, v VisualPage) []byte {
	b := make([]byte, 12)
	copy(b, "HLT1")
	le.PutUint32(b[4:], uint32(p.ID))
	seen := map[string]bool{}
	duplicates := map[string]bool{}
	for _, e := range p.Entries {
		if e.Action > 0 && e.Key != "" {
			if seen[e.Key] {
				duplicates[e.Key] = true
			}
			seen[e.Key] = true
		}
	}
	if seen[p.Key] {
		duplicates[p.Key] = true
	}
	seen = map[string]bool{}
	add := func(key, label string) {
		if key == "" || len(key) > 7 || !safeNativeLabel(label) || seen[key] || duplicates[key] || label == key {
			return
		}
		seen[key] = true
		row := make([]byte, 104)
		copy(row, key)
		copy(row[8:], label)
		b = append(b, row...)
	}
	if v.Style != nil && v.Style.NativeTitle {
		add(p.Key, v.Title)
	}
	for _, e := range p.Entries {
		if e.Action == 0 {
			continue
		}
		a := v.Entries[strconv.Itoa(e.Slot)]
		if a.Style != nil && a.Style.NativeLabel {
			add(e.Key, a.Label)
		}
	}
	le.PutUint32(b[8:], uint32(len(seen)))
	return b
}

func validateNativeLabels(p Page, v VisualPage) error {
	counts := map[string]int{p.Key: 1}
	for _, e := range p.Entries {
		if e.Action != 0 {
			counts[e.Key]++
		}
	}
	check := func(k, s string) error {
		if k == "" || len(k) > 7 || counts[k] != 1 || !safeNativeLabel(s) {
			return fmt.Errorf("page %d: native label %q needs a unique GXT key and 1–95 plain ASCII characters (no ~ formatting)", p.ID, k)
		}
		return nil
	}
	if v.Style != nil && v.Style.NativeTitle {
		if e := check(p.Key, v.Title); e != nil {
			return e
		}
	}
	for _, e := range p.Entries {
		a := v.Entries[strconv.Itoa(e.Slot)]
		if e.Action != 0 && a.Style != nil && a.Style.NativeLabel {
			if err := check(e.Key, a.Label); err != nil {
				return err
			}
		}
	}
	return nil
}
func widgetKind(a int) string {
	switch a {
	case 1:
		return "information"
	case 27, 28, 29, 61, 62:
		return "slider"
	case 24, 25, 26, 30, 31, 33, 35, 43, 46, 47, 48, 49, 50, 51, 52, 59, 60, 64, 65:
		return "toggle"
	case 34, 32, 42, 44, 56, 58, 63:
		return "choice"
	case 13, 18:
		return "save-slot"
	case 21:
		return "statistics"
	case 2:
		return "back"
	default:
		return "button"
	}
}
func widgetRecords(p Page, v VisualPage) map[string]any {
	rows := []map[string]any{}
	for _, e := range p.Entries {
		if e.Action == 0 {
			continue
		}
		rows = append(rows, map[string]any{"slot": e.Slot, "action": e.Action, "gxt": e.Key, "kind": widgetKind(e.Action), "native_content": nativeBackground(p.ID)})
	}
	out := map[string]any{"page": p.ID, "elements": rows, "map_widget": v.Map, "note": "Native values and input remain game-owned; metadata describes authoring elements, not simulated game state."}
 if v.PauseMap!=nil {m:=*v.PauseMap;if m.Art!=""{out["map_preview_art"]=true;m.Art=""};out["pause_map_widget"]=&m};return out
}

// Key row overrides are presentation-only: foot rows 0..27, vehicle rows 28..52.
// Native action identity, order, input rectangles and binding values stay in GTA.
type KeyRowStyle struct {
	Height  int             `json:"height,omitempty"`
	Slot    int             `json:"slot,omitempty"`
	LabelX  int             `json:"label_x,omitempty"`
	Columns [4]int          `json:"columns,omitempty"`
	Label   ContentTextRole `json:"label"`
	Value   ContentTextRole `json:"value"`
}

func keyRowsValid(rows []KeyRowStyle, p int, data FontSources) bool {
	if len(rows) == 0 {
		return true
	}
	if p != 38 || len(rows) != 53 {
		return false
	}
	var used [53]bool
	for i, r := range rows {
		start, count := 0, 28
		if i >= 28 {
			start, count = 28, 25
		}
		slot := r.Slot
		if slot == 0 {
			slot = i - start + 1
		}
		if (r.Height != 0 && (r.Height < 50 || r.Height > 250)) || slot < 1 || slot > count || used[start+slot-1] || r.LabelX < -30 || r.LabelX > 100 {
			return false
		}
		used[start+slot-1] = true
		for _, dx := range r.Columns {
			if dx < -16 || dx > 16 {
				return false
			}
		}
		for _, v := range []ContentTextRole{r.Label, r.Value} {
			if !validLiveFont(v.Font, data) || !optionalColor(v.Color) || !weight(v.Weight) || !(v.Size == 0 || num(v.Size, .5, 12)) || !validImageAsset(v.Image) || len([]rune(v.Text)) > 512 {
				return false
			}
		}
	}
	return true
}
