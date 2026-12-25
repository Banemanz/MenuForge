package main

// Base sprite reconstruction only. Hoodlum DrawBackground selects these slots
// and rectangles before it draws text, special widgets and overlay fragments.
// Coordinates below are in 640x448 reference space, transformed to the editor's
// current surface at presentation time. This is not a native pixel-equivalence claim.
import (
	"bytes"
	"encoding/base64"
	"image"
	"image/color"
	"image/draw"
	"image/png"
	"strconv"
	"strings"
)

type stockBG struct {
	Name       string
	X, Y, W, H int
}

func nativeBaseBackground(p int) stockBG {
	switch p {
	case 5, 38:
		return stockBG{}
	case 2, 9, 10, 16:
		return stockBG{"back2", 384, 0, 256, 256}
	case 1, 26, 33:
		return stockBG{"back3", 384, 0, 256, 256}
	case 0, 28, 35:
		return stockBG{"back4", 384, 0, 256, 256}
	case 3:
		return stockBG{"back5", 192, 0, 256, 256}
	case 36, 39:
		return stockBG{"back6", 384, 0, 256, 256}
	case 4, 27:
		return stockBG{"back7", 384, 0, 256, 256}
	default:
		return stockBG{"back8", 340, 0, 300, 200}
	}
}
func applyNativeBackgrounds(t Theme, assets []Asset) Theme {
	src := map[string]image.Image{}
	for _, a := range assets {
		if !strings.EqualFold(a.Source, "fronten2.txd") {
			continue
		}
		im, e := png.Decode(bytes.NewReader(a.PNG))
		if e == nil {
			src[strings.ToLower(a.Name)] = im
		}
	}
	// Reuse identical rendered artwork across pages, not repeat decoding.
	cache := map[stockBG]string{}
	for _, p := range native.Pages {
		spec := nativeBaseBackground(p.ID)
		im, ok := src[spec.Name]
		if !ok {
			continue
		}
		data, ok := cache[spec]
		if !ok {
			// Preserve all rows of ordinary 256px sprites. Use a double-size
			// canvas for high-resolution replacements within the import budget.
			scale := 1
			if im.Bounds().Dx() > spec.W || im.Bounds().Dy() > spec.H {
				scale = 2
			}
			canvas := image.NewRGBA(image.Rect(0, 0, 640*scale, 448*scale))
			draw.Draw(canvas, canvas.Bounds(), image.NewUniform(color.RGBA{0, 0, 0, 255}), image.Point{}, draw.Src)
			r := image.Rect(spec.X*scale, spec.Y*scale, (spec.X+spec.W)*scale, (spec.Y+spec.H)*scale)
			b := im.Bounds()
			scaled := image.NewNRGBA(image.Rect(0, 0, r.Dx(), r.Dy()))
			for y := 0; y < r.Dy(); y++ {
				for x := 0; x < r.Dx(); x++ {
					scaled.Set(x, y, im.At(b.Min.X+x*b.Dx()/r.Dx(), b.Min.Y+y*b.Dy()/r.Dy()))
				}
			}
			draw.Draw(canvas, r, scaled, image.Point{}, draw.Over)
			var out bytes.Buffer
			if png.Encode(&out, canvas) != nil {
				continue
			}
			data = "data:image/png;base64," + base64.StdEncoding.EncodeToString(out.Bytes())
			cache[spec] = data
		}
		key := strconv.Itoa(p.ID)
		v := t.Pages[key]
		v.Background = "#000000"
		v.Image = data
		if v.Style == nil {
			v.Style = &PageStyle{}
		}
		v.Style.ImageFit = "stretch"
		t.Pages[key] = v
	}
	return t
}
