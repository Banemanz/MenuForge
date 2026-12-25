package main

import (
	"bytes"
	"encoding/base64"
	"encoding/json"
	"errors"
	"image/png"
	"strings"
)

func dispatchable(a int) bool {
	switch a {
	case 2, 5, 54, 24, 25, 26, 33, 34, 35, 43, 46, 47, 48, 49, 50, 51, 52, 59, 60, 63, 64, 65:
		return true
	}
	return false
}

// Literal glyphs use ASCII indices or page-local codes. The low 32
// values are reserved for typed substitutions. No expressions are evaluated.
var tokens39 = map[string]byte{"value": 1, "health": 2, "armour": 3, "clock": 4, "page": 5, "slot": 6, "seconds": 7, "waypoint": 8}

type templatePlan struct {
	rows   []byte
	glyphs [256]string
}

func (p *templatePlan) compile(s string) bool {
	if s == "" {
		p.rows = append(p.rows, 0)
		return true
	}
	var row []byte
	if p.glyphs[32] == "" {
		for i := 32; i < 127; i++ {
			p.glyphs[i] = string(rune(i))
		}
	}
	for len(s) > 0 {
		if len(row) >= 64 {
			return false
		}
		if strings.HasPrefix(s, "{{") {
			row = append(row, '{')
			s = s[2:]
			continue
		}
		if s[0] == '{' {
			key, tail, ok := strings.Cut(s[1:], "}")
			if !ok || tokens39[key] == 0 {
				return false
			}
			row = append(row, tokens39[key])
			s = tail
			continue
		}
		for _, r := range s {
			if r < 32 || r == 127 {
				return false
			}
			n := int(r)
			if n >= 128 {
				n = 128
				for n < 256 && p.glyphs[n] != "" && p.glyphs[n] != string(r) {
					n++
				}
				if n >= 256 {
					return false
				}
				p.glyphs[n] = string(r)
			}
			row = append(row, byte(n))
			s = s[len(string(r)):]
			break
		}
	}

	p.rows = append(p.rows, byte(len(row)))
	p.rows = append(p.rows, row...)
	return true
}
func planFor(v VisualPage, ids []int) (templatePlan, error) {
	var p templatePlan
	active := false
	for _, id := range ids {
		if id < 256 {
			return templatePlan{}, nil
		}
		s := v.Layers[id-256].Animation.Template
		active = active || s != ""
		if !p.compile(s) {
			return templatePlan{}, errors.New("invalid template token, length or glyph count")
		}
	}
	if !active {
		return templatePlan{}, nil
	}
	return p, nil
}
func (p *templatePlan) paint(c *cdp, pixels []byte, width int) error {
	symbols, _ := json.Marshal(p.glyphs)
	var url string
	err := c.eval(`(()=>{const canvas=document.createElement('canvas');canvas.width=384;canvas.height=576;
 const ctx=canvas.getContext('2d');ctx.fillStyle='#fff';ctx.textAlign='center';ctx.textBaseline='middle';ctx.font='bold 28px monospace';
 `+string(symbols)+`.forEach((s,i)=>{if(s)ctx.fillText(s,(i%16)*24+12,Math.floor(i/16)*36+18,21)});
 return canvas.toDataURL()})()`, &url)
	if err != nil {
		return err
	}
	data, err := base64.StdEncoding.DecodeString(strings.TrimPrefix(url, "data:image/png;base64,"))
	if err != nil {
		return err
	}
	img, err := png.Decode(bytes.NewReader(data))
	if err != nil {
		return err
	}
	if img.Bounds().Dx() != 384 || img.Bounds().Dy() != 576 {
		return errors.New("bad template glyph sheet")
	}
	for y := 0; y < 576; y++ {
		for x := 0; x < 384; x++ {
			_, _, _, a := img.At(x, y).RGBA()
			i := 4 * (y*width + x)
			pixels[i], pixels[i+1], pixels[i+2], pixels[i+3] = 255, 255, 255, byte(a>>8)
		}
	}
	return nil
}
