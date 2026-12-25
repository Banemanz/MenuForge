package main

import (
	"bytes"
	"encoding/base64"
	"encoding/json"
	"errors"
	"image/png"
	"strconv"
	"strings"
)

func dispatchable(a int) bool {
	switch a {
	case 2, 5, 7, 8, 9, 30, 31, 58, 54, 24, 25, 26, 33, 34, 35, 43, 46, 47, 48, 49, 50, 51, 52, 59, 60, 63, 64, 65:
		return true
	}
	return false
}

// Literal glyphs use ASCII indices or page-local codes. The low 32
// values are reserved for typed substitutions. No expressions are evaluated.
var tokens39 = map[string]byte{"value": 1, "health": 2, "armour": 3, "clock": 4, "page": 5, "slot": 6, "seconds": 7, "waypoint": 8, "accent": 9, "bold": 11, "reset": 12, "italic": 13, "dim": 14}

type templatePlan struct {
	rows   []byte
	styled bool
	rich   bool
	extras []byte
	glyphs [256]string
}

func (p *templatePlan) compile(s string) bool {
	if s == "" {
		p.rows = append(p.rows, 0)
		return true
	}
	if strings.Count(s, "\n") > 3 {
		return false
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
			if tokens39[key] >= 9 {
				p.rich = true
			}
			row = append(row, tokens39[key])
			s = tail
			continue
		}
		for _, r := range s {
			if r == '\n' {
				p.styled = true
			} else if r < 32 || r == 127 {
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
		a := v.Layers[id-256].Animation
		s := a.Template
		if a.Order < 0 || a.Order > 13 || !optionalColor(a.Accent) {
			return templatePlan{}, errors.New("invalid focus order or accent")
		}
		if a.Order > 0 && a.Click != 0 || a.Accent != "" && s != "" {
			p.rich = true
		}
		if !optionalColor(a.Ink) || !(a.Align == "" || a.Align == "center" || a.Align == "left" || a.Align == "right") {
			return templatePlan{}, errors.New("invalid caption appearance")
		}
		if s != "" && (a.Ink != "" || a.Align != "") {
			p.styled = true
		}
		active = active || s != ""
		if !p.compile(s) {
			return templatePlan{}, errors.New("invalid template token, length or glyph count")
		}
	}
	if p.rich {
		p.styled = true
		for _, id := range ids {
			a := v.Layers[id-256].Animation
			ink := uint32(0x83e5bc)
			if a.Accent != "" {
				n, _ := strconv.ParseUint(a.Accent[1:], 16, 24)
				ink = uint32(n)
			}
			if a.Click != 0 {
				ink |= uint32(a.Order) << 24
			}
			p.extras = le.AppendUint32(p.extras, ink)
		}
	}
	if !active && p.rich {
		p.rows = nil
		return p, nil
	}
	if !active {
		return templatePlan{}, nil
	}
	if p.styled {
		for _, id := range ids {
			a := v.Layers[id-256].Animation
			bits := uint32(0xffffff)
			if a.Ink != "" {
				n, _ := strconv.ParseUint(a.Ink[1:], 16, 24)
				bits = uint32(n)
			}
			if a.Align == "left" {
				bits |= 1 << 24
			} else if a.Align == "right" {
				bits |= 2 << 24
			}
			p.rows = le.AppendUint32(p.rows, bits)
		}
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
