package main

import (
	"bytes"
	"encoding/base64"
	"encoding/json"
	"fmt"
	"image/color"
	"image/png"
	"math"
	"path/filepath"
)

// Cursor art is optional, global, and never replaces the stock TXD on disk.
type CursorStyle struct {
	Image string  `json:"image"`
	Size  float64 `json:"size"`  // percent of viewport width
	HotX  float64 `json:"hot_x"` // fraction of image width, percent
	HotY  float64 `json:"hot_y"`
}

func cursorValid(c *CursorStyle) bool {
	return c == nil || (c.Image != "" && validImageAsset(c.Image) && num(c.Size, .5, 10) && num(c.HotX, 0, 100) && num(c.HotY, 0, 100))
}
func exportCursor(c *cdp, s *CursorStyle, dir string) error {
	if s == nil {
		return nil
	}
	raw, _ := json.Marshal(s.Image)
	var r struct {
		PNG string `json:"png"`
		W   int    `json:"w"`
		H   int    `json:"h"`
	}
	js := `(async()=>{const i=new Image();i.src=` + string(raw) + `;await i.decode();const f=Math.min(128/i.naturalWidth,128/i.naturalHeight);const c=document.createElement('canvas');c.width=Math.max(1,Math.round(i.naturalWidth*f));c.height=Math.max(1,Math.round(i.naturalHeight*f));c.getContext('2d').drawImage(i,0,0,c.width,c.height);return {png:c.toDataURL().split(',')[1],w:c.width,h:c.height}})()`
	if e := c.eval(js, &r); e != nil {
		return e
	}
	if r.W < 1 || r.W > 128 || r.H < 1 || r.H > 128 {
		return fmt.Errorf("invalid cursor dimensions")
	}
	b, e := base64.StdEncoding.DecodeString(r.PNG)
	if e != nil {
		return e
	}
	im, e := png.Decode(bytes.NewReader(b))
	if e != nil || im.Bounds().Dx() != r.W || im.Bounds().Dy() != r.H {
		return fmt.Errorf("invalid cursor PNG")
	}
	pixels := make([]byte, r.W*r.H*4)
	for y := 0; y < r.H; y++ {
		for x := 0; x < r.W; x++ {
			c := color.NRGBAModel.Convert(im.At(x, y)).(color.NRGBA)
			i := (y*r.W + x) * 4
			pixels[i], pixels[i+1], pixels[i+2], pixels[i+3] = c.B, c.G, c.R, c.A
		}
	}
	txd := encodeTXD("page_43", r.W, r.H, pixels)
	meta := []byte("HCR1")
	for _, v := range []uint32{uint32(r.W), uint32(r.H), uint32(math.Round(s.Size * 100)), uint32(math.Round(s.HotX * 100)), uint32(math.Round(s.HotY * 100))} {
		meta = le.AppendUint32(meta, v)
	}
	if e = write(filepath.Join(dir, "cursor.txd"), txd); e != nil {
		return e
	}
	return write(filepath.Join(dir, "cursor.hcr"), meta)
}
