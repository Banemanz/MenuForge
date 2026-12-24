package main

import (
	"fmt"
	"html"
	"strings"
)

// Decorative layers are flattened by the existing page rasterizer. Only native
// buttons contribute layout regions, even when a layer covers the whole page.
type Layer struct {
 Animation *ElementMotion `json:"animation,omitempty"`
	Pages     []int   `json:"pages,omitempty"`
	Name      string  `json:"name"`
	Kind      string  `json:"kind"`
	X         float64 `json:"x"`
	Y         float64 `json:"y"`
	W         float64 `json:"w"`
	H         float64 `json:"h"`
	Opacity   float64 `json:"opacity"`
	Rotate    float64 `json:"rotate,omitempty"`
	Radius    float64 `json:"radius,omitempty"`
	Color     string  `json:"color,omitempty"`
	End       string  `json:"end,omitempty"`
	Angle     float64 `json:"angle,omitempty"`
	Stroke    string  `json:"stroke,omitempty"`
	Thickness float64 `json:"thickness,omitempty"`
	Text      string  `json:"text,omitempty"`
	Font      string  `json:"font,omitempty"`
	Size      float64 `json:"size,omitempty"`
	Weight    int     `json:"weight,omitempty"`
	Tracking  float64 `json:"tracking,omitempty"`
	Align     string  `json:"align,omitempty"`
	Image     string  `json:"image,omitempty"`
	Fit       string  `json:"fit,omitempty"`
	Hidden    bool    `json:"hidden,omitempty"`
	Locked    bool    `json:"locked,omitempty"`
	MoveWithScene bool `json:"move_with_scene,omitempty"`
	Front     bool    `json:"front,omitempty"`
}

func (v VisualPage) validLayers() bool {
	if len(v.Layers) > 64 {
		return false
	}
	for _, a := range v.Layers {
		if len(a.Pages) > 44 || (a.Front && a.MoveWithScene) {
			return false
		}
		for _, id := range a.Pages {
			if id < 0 || id > 43 {
				return false
			}
		}
		if !oneOf(a.Kind, "panel", "ellipse", "wedge", "text", "image") || len([]rune(a.Name)) > 512 || len([]rune(a.Text)) > 512 ||
			!num(a.X, -150, 150) || !num(a.Y, -150, 150) || !num(a.W, .05, 250) || !num(a.H, .05, 250) || !num(a.Opacity, 0, 1) || !num(a.Rotate, -360, 360) || !num(a.Radius, 0, 50) || !num(a.Angle, 0, 360) || !num(a.Thickness, 0, 5) || !num(a.Tracking, -1, 3) ||
			!optionalColor(a.Color) || !optionalColor(a.Stroke) || !optionalColor(a.End) || !oneOf(a.Align, "", "left", "center", "right") || !oneOf(a.Fit, "", "cover", "contain", "fill") ||
			!validImageAsset(a.Image) || !weight(a.Weight) || !num(a.Size, 0, 40) || !oneOf(a.Font, "", "sans", "serif", "mono", "custom", "custom2", "custom3", "custom4") || (a.Font != "" && !validLiveFont(a.Font, v.fontSources())) {
			return false
		}
	}
	return true
}
func layerMarkup(layers []Layer) string {
	var out strings.Builder
	for i, a := range layers {
		if a.Hidden {
			continue
		}
		z := 0
		if a.Front {
			z = 2
		}
		attr := ""
  if a.Animation!=nil {attr=" data-animated"}
		if a.MoveWithScene { attr = " data-motion" }
		fmt.Fprintf(&out, `<div class="art"%s data-layer="%d" style="position:absolute;display:flex;align-items:center;overflow:hidden;pointer-events:none;white-space:pre-wrap;overflow-wrap:anywhere;z-index:%d;left:%g%%;top:%g%%;width:%g%%;height:%g%%;opacity:%g;transform:rotate(%gdeg);`, attr, i, z, a.X, a.Y, a.W, a.H, a.Opacity, a.Rotate)
		if a.Kind == "ellipse" {
			out.WriteString("border-radius:50%;")
		} else {
			fmt.Fprintf(&out, "border-radius:%gcqw;", a.Radius)
		}
		if a.Kind == "wedge" {
			out.WriteString("clip-path:polygon(0 0,100% 0,80% 100%,0 100%);")
		}
		if a.Stroke != "" {
			fmt.Fprintf(&out, "border:%gcqw solid %s;", a.Thickness, a.Stroke)
		}
		content := ""
		switch a.Kind {
		case "text":
			if a.Font == "" {
				a.Font = "sans"
			}
			if a.Size == 0 {
				a.Size = 2
			}
			if a.Weight == 0 {
				a.Weight = 400
			}
			if a.Color == "" {
				a.Color = "#ffffff"
			}
			if a.Align == "" {
				a.Align = "left"
			}
			fmt.Fprintf(&out, "color:%s;font-family:%s;font-size:%gcqw;font-weight:%d;letter-spacing:%gcqw;line-height:1.1;text-align:%s;", a.Color, fonts[a.Font], a.Size, a.Weight, a.Tracking, a.Align)
			content = `<span style="width:100%">` + html.EscapeString(a.Text) + `</span>`
		case "image":
			if a.Fit == "" {
				a.Fit = "cover"
			}
			if a.Image != "" {
				content = `<img style="width:100%;height:100%;object-fit:` + a.Fit + `" src="` + html.EscapeString(a.Image) + `" alt="">`
			}
		default:
			if a.Color != "" {
				if a.End != "" {
					fmt.Fprintf(&out, "background:linear-gradient(%gdeg,%s,%s);", a.Angle, a.Color, a.End)
				} else {
					fmt.Fprintf(&out, "background:%s;", a.Color)
				}
			}
		}
		out.WriteString(`">` + content + `</div>`)
	}
	return out.String()
}
