package main

import (
	"fmt"
	"math"
	"strconv"
)

// HWR2 is independent of native action identity. 12 slots, title, radio strip and data panel.
func widgetLayout(p Page, v VisualPage) []byte {
	count := 15
	if v.PauseMap != nil && v.PauseMap.Enabled {
		count = 16
	}
	if v.MapEffects != nil && ((v.PauseMap != nil && v.PauseMap.Enabled) || (p.ID == 5 && v.Map != nil && v.Map.Enabled)) { count = 17; if v.MapEffects.ReplacementColor != "" { count = 18 }; if v.MapEffects.Viewport {count=19} }
	b := make([]byte, 16+count*32)
	copy(b, "HWR2")
	if count == 16 {
		copy(b, "HWR3")
	} else if count == 17 { copy(b, "HWR4") } else if count == 18 { copy(b, "HWR5") } else if count==19 {copy(b,"HWR6")}
	le.PutUint32(b[4:], uint32(p.ID))
	le.PutUint32(b[8:], uint32(count))
	put := func(i int, n uint32) { le.PutUint32(b[i:], n) }
	norm := func(f float64) uint32 { return uint32(math.Round(math.Max(0, math.Min(100, f)) * 100)) }
	color := func(s string) uint32 {
		if s == "" {
			return 0
		}
		n, _ := strconv.ParseUint(s[1:], 16, 32)
		return 0xff000000 | uint32(n)
	}
	rect := func(i int, x, y, w, h float64) {
		at := 16 + i*32
		put(at, norm(x))
		put(at+4, norm(y))
		put(at+8, norm(math.Min(w, 100-x)))
		put(at+12, norm(math.Min(h, 100-y)))
	}
	for _, e := range p.Entries {
		if e.Action == 0 {
			continue
		}
		a := v.Entries[strconv.Itoa(e.Slot)]
		at := 16 + e.Slot*32
		if e.Action == 1 && a.X >= 0 && a.Y >= 0 && a.X < 100 && a.Y < 100 {
			rect(e.Slot, a.X, a.Y, a.W, math.Max(5, a.Size*2.6))
		}
		if a.Style != nil {
			put(at+16, color(a.Style.NativeColor))
			put(at+20, uint32(a.Style.NativeFont))
			put(at+24, uint32(a.Style.NativeScale))
		}
	}
	if v.Style != nil && (v.Style.TitleX != nil || v.Style.TitleY != nil) {
		x, y := 7.0, 5.0
		if v.Style.TitleX != nil {
			x = *v.Style.TitleX
		}
		if v.Style.TitleY != nil {
			y = *v.Style.TitleY
		}
		rect(12, x, y, 100-x, math.Min(12, 100-y))
		put(16+12*32+16, color(v.TitleColor))
	}
	if p.ID == 3 {
		if r := v.Radio; r != nil {
			rect(13, r.X, r.Y, r.W, r.H)
		} else {
			rect(13, 5, 87, 90, 10)
		}
	}
	if p.ID == 33 {
		if q := v.Content; q != nil {
			rect(14, q.X, q.Y, q.W, q.H)
		} else {
			rect(14, 7, 87, 86, 10)
		}
	}
	if p.ID == 5 || p.ID == 38 {
		if p.ID == 38 && v.Content != nil {
			q := v.Content
			rect(14, q.X, q.Y, q.W, q.H)
		}
		if p.ID == 5 && v.Map != nil && v.Map.Enabled || p.ID == 38 && v.Content != nil {
			c := v.Background
			if p.ID == 38 {
				c = "#24292e"
				if v.Style != nil && v.Style.PanelFill != "" {
					c = v.Style.PanelFill
				}
			}
			put(16+14*32+16, color(c))
		}
	}
	if p.ID == 0 || p.ID == 2 {
		if q := v.Content; q != nil {
			rect(14, q.X, q.Y, q.W, q.H)
		} else if p.ID == 0 {
			rect(14, 42, 12, 53, 76)
		} else {
			rect(14, 7, 18, 86, 60)
		}
	}
	if count >= 16 && v.PauseMap != nil && v.PauseMap.Enabled {
		q := v.PauseMap
		rect(15, q.X, q.Y, q.W, q.H)
		put(16+15*32+16, 0xffffffff)
		var flags uint32
		if q.Player {
			flags |= 1
		}
		if q.Waypoint {
			flags |= 2
		}
		if q.Blips {
			flags |= 4
		}
		if p.ID == 41 && q.ReadOnly { flags |= 8 }
		put(16+15*32+28, flags)
	}
 if count >= 17 {
  e := v.MapEffects
  flags := uint32(0)
  if e.Stretch { flags |= 1 }; if e.KeyWater { flags |= 2 }; if e.ReplacementColor!="" { flags |= 4; put(560,color(e.ReplacementColor)&0xffffff) }; if count==19 {flags|=8;z,x,y:=e.cropValues();put(592,uint32(z));put(596,uint32(x));put(600,uint32(y))}
  tol, alpha := 8, 0
  if e.Tolerance != nil { tol = *e.Tolerance }; if e.WaterAlpha != nil { alpha = *e.WaterAlpha }
  if e.WaterColor == "" { e0 := *e; e0.WaterColor = "#728cb0"; e = &e0 }
  for i,n := range []uint32{flags,(color(e.WaterColor)&0xffffff),uint32(tol),uint32(alpha),uint32(e.Left),uint32(e.Right),uint32(e.Top),uint32(e.Bottom)} { put(528+i*4,n) }
 }
 return b
}
func radioValid(r *MapWidget, p int) bool {
	return r == nil || (p == 3 && num(r.X, 0, 95) && num(r.Y, 0, 95) && num(r.W, 5, 100) && num(r.H, 5, 100) && r.X+r.W <= 100.00001 && r.Y+r.H <= 100.00001)
}

func contentValid(m *MapWidget, p int) bool {
	if p == 33 {
		return m == nil || (num(m.X, 0, 95) && num(m.Y, 0, 95) && num(m.W, 5, 100) && num(m.H, 5, 100) && m.X+m.W <= 100.00001 && m.Y+m.H <= 100.00001)
	}
	return m == nil || ((p == 0 || p == 2 || p == 38) && num(m.X, 0, 80) && num(m.Y, 0, 80) && num(m.W, 20, 100) && num(m.H, 20, 100) && m.X+m.W <= 100.00001 && m.Y+m.H <= 100.00001)
}

// The runtime uses this same extension rectangle for third-party navigation rows.
func extensionLayoutClear(sfm, hwr []byte) bool {
	if len(sfm) < 24 || len(hwr) != 496 {
		return false
	}
	w, h, n := le.Uint32(sfm[8:]), le.Uint32(sfm[12:]), le.Uint32(sfm[16:])
	if w == 0 || h == 0 || n > 12 || len(sfm) != 24+int(n)*20 {
		return false
	}
	b := hwr[16+14*32:]
	x, y, bw, bh := le.Uint32(b), le.Uint32(b[4:]), le.Uint32(b[8:]), le.Uint32(b[12:])
	if x > 10000 || y > 10000 || bw > 10000 || bh > 10000 || x+bw > 10000 || y+bh > 10000 || bw == 0 || bh == 0 {
		return false
	}
	l, t, r, bot := w*x/10000, h*y/10000, w*(x+bw)/10000, h*(y+bh)/10000
	if l >= r || t >= bot {
		return false
	}
	for i := uint32(0); i < n; i++ {
		q := sfm[24+i*20:]
		if l < le.Uint32(q[12:]) && le.Uint32(q[4:]) < r && t < le.Uint32(q[16:]) && le.Uint32(q[8:]) < bot {
			return false
		}
	}
	return true
}

// Conservative overlap check, independent of window aspect ratio.
func mapLayoutClear(sfm []byte, m *MapWidget) bool {
	if m == nil || !m.Enabled {
		return true
	}
	if len(sfm) < 24 {
		return false
	}
	w, h, n := le.Uint32(sfm[8:]), le.Uint32(sfm[12:]), le.Uint32(sfm[16:])
	if w == 0 || h == 0 || n > 12 || len(sfm) != 24+int(n)*20 {
		return false
	}
	l, t, r, b := m.X*float64(w)/100, m.Y*float64(h)/100, (m.X+m.W)*float64(w)/100, (m.Y+m.H)*float64(h)/100
	for i := uint32(0); i < n; i++ {
		q := sfm[24+i*20:]
		if l < float64(le.Uint32(q[12:])) && float64(le.Uint32(q[4:])) < r && t < float64(le.Uint32(q[16:])) && float64(le.Uint32(q[8:])) < b {
			return false
		}
	}
	return true
}

func radioIconsValid(icons map[string]string, p int) bool {
	if len(icons) == 0 {
		return true
	}
	if p != 3 || len(icons) > 12 {
		return false
	}
	for k, data := range icons {
		i, e := strconv.Atoi(k)
		if e != nil || i < 1 || i > 12 || strconv.Itoa(i) != k || data == "" || !validImageAsset(data) {
			return false
		}
	}
	return true
}

// Independent read-only native map widget; absent by default and never a new action.
type PauseMapWidget struct {
	MapWidget
	Art string `json:"art,omitempty"`
	ReadOnly bool `json:"read_only,omitempty"`
	Player   bool `json:"player,omitempty"`
	Waypoint bool `json:"waypoint,omitempty"`
	Blips    bool `json:"blips,omitempty"`
}

func (m *PauseMapWidget) valid(p int) bool {
	return m == nil || (fullStatic(p) && !liveRows(p) && num(m.X, 0, 95) && num(m.Y, 0, 95) && num(m.W, 5, 100) && num(m.H, 5, 100) && m.X+m.W <= 100.00001 && m.Y+m.H <= 100.00001 && validMapArt(m.Art) && (!m.ReadOnly || p == 41))
}
func pauseMapLayoutClear(sfm []byte, m *PauseMapWidget) bool {
	if m == nil || !m.Enabled {
		return true
	}
	return mapLayoutClear(sfm, &m.MapWidget)
}
func pauseMapMarkup(m *PauseMapWidget) string {
	if m == nil || !m.Enabled {
		return ""
	}
	// Baked fallback deliberately uses no map or placeholder text: the native
	// texture is drawn independently at runtime and never appears in theme assets.
	return fmt.Sprintf(`<div aria-hidden="true" style="position:absolute;left:%g%%;top:%g%%;width:%g%%;height:%g%%;pointer-events:none"></div>`, m.X, m.Y, m.W, m.H)
}

// Map-only postprocessing shared by the native preview and page 05 capture.
// Omitting it preserves original HWR2/HWR3 records and presets.
type MapEffects struct {
 Stretch bool `json:"stretch,omitempty"`
 Viewport bool `json:"viewport,omitempty"`
 Zoom int `json:"zoom,omitempty"`
 PanX *int `json:"pan_x,omitempty"`
 PanY *int `json:"pan_y,omitempty"`
 KeyWater bool `json:"key_water,omitempty"`
 WaterColor string `json:"water_color,omitempty"`
 ReplacementColor string `json:"replacement_color,omitempty"`
 Tolerance *int `json:"tolerance,omitempty"`
 WaterAlpha *int `json:"water_alpha,omitempty"`
 Left int `json:"left,omitempty"`
 Right int `json:"right,omitempty"`
 Top int `json:"top,omitempty"`
 Bottom int `json:"bottom,omitempty"`
}
func (e *MapEffects) cropValues()(z,x,y int){z,x,y=180,50,50;if e.Zoom!=0{z=e.Zoom};if e.PanX!=nil{x=*e.PanX};if e.PanY!=nil{y=*e.PanY};return}
func (e *MapEffects) valid(p int) bool {
 if e == nil { return true }
 if p != 5 && (!fullStatic(p)||liveRows(p)) {return false}
 z,x,y:=e.cropValues();if e.Viewport&&(p==5||e.Stretch)||z<50||z>400||x<0||x>100||y<0||y>100{return false}
 if !optionalColor(e.WaterColor)||!optionalColor(e.ReplacementColor)||(e.Tolerance!=nil&&(*e.Tolerance<0||*e.Tolerance>64))||(e.WaterAlpha!=nil&&(*e.WaterAlpha<0||*e.WaterAlpha>100)){return false}
 for _,v:=range []int{e.Left,e.Right,e.Top,e.Bottom}{if v<0||v>50{return false}}
 return true
}
