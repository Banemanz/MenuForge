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
	"strconv"
)

// HTA1 uses a white alpha glyph atlas and optional RGBA image cells in a private
// TXD. Per-element records are presentation only; no actions or game addresses.
// 0..11 native labels; 12 title, 13 helper, 14 content; 15..26 live values.
const textCell = 64
const textAtlasWidth = 2048

// Extended atlases retain the native byte - 32 indexing, including the
// unused 0x7f cell. Keep legacy geometry for older faces or very dense pages.
func atlasGeometry(req atlasRequest) (stride, glyphs int) {
	if len(req.Fonts) == 0 || len(req.Fonts)*320+(len(req.Images)+3)/4*128 > 4096 {
		return 192, 95
	}
	for _, font := range req.Fonts {
		if face, ok := req.Stock[font.Family]; ok && len(face.Advances) != 143 {
			return 192, 95
		}
	}
	return 320, 143
}

const textStyleRows = 3
const textRecords = 27

type atlasFont struct {
	Family string `json:"family"`
	Weight int    `json:"weight"`
	Italic bool   `json:"italic"`
}
type atlasRecord struct{ Font, Size, Color, Align, LabelImage, ValueImage, Flags, Tracking uint32 }
type atlasImage struct {
	Data    string `json:"data,omitempty"`
	Square  bool   `json:"square,omitempty"`
	Text    string `json:"text,omitempty"`
	Family  string `json:"family,omitempty"`
	Weight  int    `json:"weight,omitempty"`
	Italic  bool   `json:"italic,omitempty"`
	Color   string `json:"color,omitempty"`
	Wrap    bool   `json:"wrap,omitempty"`
	Align   uint32 `json:"align,omitempty"`
	Leading uint32 `json:"leading,omitempty"`
}
type extraTextRecord struct {
	Style   atlasRecord
	Rect    [4]uint32
	Leading uint32
}
type atlasRequest struct {
	Stride    int               `json:"stride"`
	Latin     string            `json:"latin"`
	Extra     []extraTextRecord `json:"-"`
	Fonts     []atlasFont       `json:"fonts"`
	Images    []atlasImage      `json:"images"`
	Custom    string            `json:"custom"`
	FontFiles map[string]string `json:"font_files,omitempty"`
	Stock     StockFaces        `json:"stock,omitempty"`
}
type atlasResult struct {
	PNG      string   `json:"png"`
	Advances []uint32 `json:"advances"`
	Width    int      `json:"width"`
	Height   int      `json:"height"`
}

func atlasColor(s string) uint32 {
	n, _ := strconv.ParseUint(s[1:], 16, 32)
	return 0xff000000 | uint32(n)
}
func atlasPage(p int) bool { return liveRows(p) || p == 5 || p == 38 }
func helperValid(q *MapWidget, p int) bool {
	return q == nil || (liveRows(p) && num(q.X, 0, 95) && num(q.Y, 0, 95) && num(q.W, 5, 100) && num(q.H, 3, 100) && q.X+q.W <= 100.00001 && q.Y+q.H <= 100.00001)
}
func helperRect(v VisualPage) [4]uint32 {
	q := v.Helper
	if q == nil {
		q = &MapWidget{X: 45, Y: 93, W: 52, H: 6}
	}
	return [4]uint32{uint32(math.Round(q.X * 100)), uint32(math.Round(q.Y * 100)), uint32(math.Round(q.W * 100)), uint32(math.Round(q.H * 100))}
}
func atlasPlan(p Page, v VisualPage) (atlasRequest, [textRecords]atlasRecord) {
	req := atlasRequest{Fonts: []atlasFont{}, Images: []atlasImage{}, Custom: v.FontData, FontFiles: v.FontFiles, Stock: v.stock}
	var rec [textRecords]atlasRecord
	family := func(name string) string {
		if stockName(name) {
			return name
		}
		if len(name) >= 6 && name[:6] == "custom" && fonts[name] != "" {
			return "AtlasCustom" + name[6:] + ", sans-serif"
		}
		if fonts[name] == "" {
			return fonts["sans"]
		}
		return fonts[name]
	}
	addFont := func(name string, weight int, italic bool) uint32 {
		if name == "native" {
			return 0
		}
		if weight == 0 {
			weight = 400
		}
		if stockName(name) {
			weight = 400
			italic = false
		}
		f := atlasFont{family(name), weight, italic}
		for i, x := range req.Fonts {
			if x == f {
				return uint32(i + 1)
			}
		}
		req.Fonts = append(req.Fonts, f)
		return uint32(len(req.Fonts))
	}
	addImage := func(data, text, name string, weight int, italic bool, color string) uint32 {
		if data == "" && text == "" {
			return 0
		}
		if weight == 0 {
			weight = 400
		}
		if data == "" && stockName(name) {
			if f, ok := v.stock[name]; ok {
				if d, e := stockText(f, text, color); e == nil {
					data = d
				}
			}
		}
		im := atlasImage{Data: data, Text: text, Family: family(name), Weight: weight, Italic: italic, Color: color}
		if data != "" {
			im = atlasImage{Data: data}
		}
		for i, x := range req.Images {
			if x == im {
				return uint32(i + 1)
			}
		}
		req.Images = append(req.Images, im)
		return uint32(len(req.Images))
	}
	style := v.Style
	if style == nil {
		style = &PageStyle{}
	}
	for _, e := range p.Entries {
		if e.Action == 0 {
			continue
		}
		a := v.Entries[strconv.Itoa(e.Slot)]
		s := a.Style
		if s == nil {
			s = &EntryStyle{}
		}
		font := a.Font
		if s.NativeFont != 0 || s.KeepNativeText {
			font = "native"
		}
		sz := a.Size
		if s.NativeScale != 0 {
			sz *= float64(s.NativeScale) / 100
		}
		if sz > 20 {
			sz = 20
		}
		if sz < .5 {
			sz = .5
		}
		c := a.Color
		if s.NativeColor != "" {
			c = s.NativeColor
		}
		label := ""
		if s.LabelOverride {
			label = a.Label
		}
		r := atlasRecord{Font: addFont(font, s.Weight, s.Italic), Size: uint32(math.Round(sz * 1000)), Color: atlasColor(c), LabelImage: addImage(s.LabelImage, label, a.Font, s.Weight, s.Italic, c), Tracking: uint32(int32(math.Round(s.Tracking * 1000)))}
		if s.Align == "center" {
			r.Align = 1
		} else if s.Align == "right" {
			r.Align = 2
		}
		rec[e.Slot] = r
		vf := s.ValueFont
		if vf == "" {
			vf = font
		}
		vs := s.ValueSize
		if vs == 0 {
			vs = sz
		}
		vc := s.ValueColor
		if vc == "" {
			vc = c
		}
		vw := s.ValueWeight
		if vw == 0 {
			vw = s.Weight
		}
		vi := s.ValueItalic
		if s.ValueFont == "" && s.ValueWeight == 0 {
			vi = s.Italic
		}
		rec[15+e.Slot] = atlasRecord{Font: addFont(vf, vw, vi), Size: uint32(math.Round(vs * 1000)), Color: atlasColor(vc), Align: 2, LabelImage: addImage(s.ValueImage, s.ValueText, vf, vw, vi, vc), Tracking: r.Tracking}
	}
	// Title is normally baked, but non-baked titles can use a live chosen font.
	titleFont := style.TitleFont
	if titleFont == "" {
		titleFont = "sans"
	}
	size := style.TitleSize
	if size == 0 {
		size = 4
	}
	rec[12] = atlasRecord{Font: addFont(titleFont, style.TitleWeight, style.TitleItalic), Size: uint32(size * 1000), Color: atlasColor(v.TitleColor)}
	hfont := style.HelperFont
	if hfont == "" {
		hfont = "sans"
	}
	hs := style.HelperSize
	if hs == 0 {
		hs = 1.25
	}
	hc := style.HelperColor
	if hc == "" {
		hc = "#eeeeee"
	}
	rec[13] = atlasRecord{Font: addFont(hfont, style.HelperWeight, style.HelperItalic), Size: uint32(hs * 1000), Color: atlasColor(hc), Align: 2, LabelImage: addImage(style.HelperImage, style.HelperText, hfont, style.HelperWeight, style.HelperItalic, hc)}
	pf := style.PanelFont
	if pf == "" {
		pf = "sans"
	}
	ps := style.PanelSize
	if ps == 0 {
		ps = 1.5
	}
	pc := style.PanelColor
	if pc == "" {
		pc = "#eeeeee"
	}
	rec[14] = atlasRecord{Font: addFont(pf, style.PanelWeight, style.PanelItalic), Size: uint32(ps * 1000), Color: atlasColor(pc)}
	if (p.ID == 5 || p.ID == 38) && style.PanelColor == "" {
		rec[14].Flags = 1
	}
	if p.ID == 2 && len(v.BriefBlocks) == 4 {
		for _, b := range v.BriefBlocks {
			f := b.Font
			if f == "" {
				f = pf
			}
			sz := b.Size
			if sz == 0 {
				sz = ps
			}
			c := b.Color
			if c == "" {
				c = pc
			}
			w := b.Weight
			if w == 0 {
				w = style.PanelWeight
			}
			italic := b.Italic
			if b.Font == "" && b.Weight == 0 {
				italic = style.PanelItalic
			}
			a := uint32(0)
			if b.Align == "center" {
				a = 1
			} else if b.Align == "right" {
				a = 2
			}
			lead := b.Leading
			if lead == 0 {
				lead = 120
			}
			image := addImage(b.Image, "", f, w, italic, c)
			if image == 0 && b.Text != "" {
				im := atlasImage{Text: b.Text, Family: family(f), Weight: w, Italic: italic, Color: c, Wrap: true, Align: a, Leading: uint32(lead)}
				if face, ok := v.stock[f]; ok {
					if d, e := stockText(face, b.Text, c); e == nil {
						im = atlasImage{Data: d}
					}
				}
				if im.Weight == 0 {
					im.Weight = 400
				}
				for i, x := range req.Images {
					if x == im {
						image = uint32(i + 1)
						break
					}
				}
				if image == 0 {
					req.Images = append(req.Images, im)
					image = uint32(len(req.Images))
				}
			}
			req.Extra = append(req.Extra, extraTextRecord{Style: atlasRecord{Font: addFont(f, w, italic), Size: uint32(math.Round(sz * 1000)), Color: atlasColor(c), Align: a, LabelImage: image}, Rect: [4]uint32{uint32(math.Round(b.X * 100)), uint32(math.Round(b.Y * 100)), uint32(math.Round(b.W * 100)), uint32(math.Round(b.H * 100))}, Leading: uint32(lead)})
		}
	}
	if len(v.ContentRoles) > 0 || (p.ID == 38 && len(v.KeyRows) == 53) {
		roles := v.ContentRoles
		if len(roles) == 0 {
			roles = make([]ContentTextRole, roleCount(p.ID))
		}
		for _, b := range roles {
			f := b.Font
			if f == "" {
				f = pf
			}
			sz := b.Size
			if sz == 0 {
				sz = ps
			}
			c := b.Color
			if c == "" {
				c = pc
			}
			w := b.Weight
			if w == 0 {
				w = style.PanelWeight
			}
			it := b.Italic
			if b.Font == "" && b.Weight == 0 {
				it = style.PanelItalic
			}
			flags := uint32(0)
			if b.Color == "" && style.PanelColor == "" && (p.ID == 5 || p.ID == 38) {
				flags = 1
			}
			req.Extra = append(req.Extra, extraTextRecord{Style: atlasRecord{Font: addFont(f, w, it), Size: uint32(math.Round(sz * 1000)), Color: atlasColor(c), Flags: flags, LabelImage: addImage(b.Image, b.Text, f, w, it, c)}, Leading: 120})
		}
	}
	if p.ID == 38 && len(v.KeyRows) == 53 {
		for _, row := range v.KeyRows {
			for i, b := range []ContentTextRole{row.Label, row.Value} {
				base := req.Extra[i].Style
				f := b.Font
				w := b.Weight
				if w == 0 {
					w = 400
				}
				if f != "" {
					base.Font = addFont(f, w, b.Italic)
				} else if b.Weight != 0 || b.Italic {
					inherited := pf
					if len(v.ContentRoles) == 4 && v.ContentRoles[i].Font != "" {
						inherited = v.ContentRoles[i].Font
					}
					base.Font = addFont(inherited, w, b.Italic)
				}
				if b.Size != 0 {
					base.Size = uint32(math.Round(b.Size * 1000))
				}
				if b.Color != "" {
					base.Color = atlasColor(b.Color)
					base.Flags = 0
				}
				if b.Image != "" || b.Text != "" {
					if f == "" {
						f = pf
					}
					c := fmt.Sprintf("#%06x", base.Color&0xffffff)
					base.LabelImage = addImage(b.Image, b.Text, f, w, b.Italic, c)
				}
				var geom [4]uint32
				if i == 0 {
					geom[0] = uint32(row.Slot)
					geom[2] = uint32(row.Height)
					if row.LabelX != 0 {
						geom[1] = uint32(128 + row.LabelX)
					}
				} else {
					for j, dx := range row.Columns {
						if dx != 0 {
							geom[j] = uint32(128 + dx)
						}
					}
				}
				req.Extra = append(req.Extra, extraTextRecord{Style: base, Rect: geom, Leading: 120})
			}
		}
	}
	if p.ID == 3 && len(v.RadioIcons) > 0 {
		for i := 1; i <= 12; i++ {
			var id uint32
			if data := v.RadioIcons[strconv.Itoa(i)]; data != "" {
				req.Images = append(req.Images, atlasImage{Data: data, Square: true})
				id = uint32(len(req.Images))
			}
			req.Extra = append(req.Extra, extraTextRecord{Style: atlasRecord{Size: 1000, Color: 0xffffffff, LabelImage: id}, Leading: 120})
		}
	}
	return req, rec
}
func textAtlas(c *cdp, p Page, v VisualPage, dir string) error {
	req, rec := atlasPlan(p, v)
	if len(req.Fonts) > 15 || len(req.Images) > 27 {
		return fmt.Errorf("page exceeds 15 distinct live font styles or 27 text/image substitutions; reuse a font style")
	}
	stride, glyphs := atlasGeometry(req)
	req.Stride = stride
	if glyphs == 143 {
		req.Latin = stockLatin
	}
	args, _ := json.Marshal(req)
	if len(args) > 48<<20 {
		return fmt.Errorf("page text assets exceed 48 MiB; reduce image sizes")
	}
	// FontFace.load is awaited explicitly: document.fonts.ready alone may resolve
	// before a canvas references an otherwise unused font. Use actual browser
	// glyph metrics and no network resources. White RGB + straight alpha.
	js := `(async()=>{const r=` + string(args) + `;if(r.custom){const f=new FontFace('AtlasCustom','url("'+r.custom+'")');await f.load();document.fonts.add(f)}for(const [k,data] of Object.entries(r.font_files||{})){const f=new FontFace('AtlasCustom'+k.slice(6),'url(\"'+data+'\")');await f.load();document.fonts.add(f)}const c=document.createElement('canvas');c.width=2048;c.height=Math.max(64,r.fonts.length*r.stride+Math.ceil(r.images.length/4)*128);const x=c.getContext('2d');x.fillStyle='white';x.textBaseline='alphabetic';x.textAlign='left';const a=[];for(let j=0;j<r.fonts.length;j++){const f=r.fonts[j];if(r.stock?.[f.family]){const face=r.stock[f.family],im=new Image();im.src=face.sheet;await im.decode();if(im.naturalWidth!==2048||!((im.naturalHeight===192&&face.advances.length===95)||(im.naturalHeight===320&&face.advances.length===143)))throw Error("Invalid stock font");x.drawImage(im,0,0,2048,r.stride,0,j*r.stride,2048,r.stride);a.push(...face.advances.slice(0,r.latin?143:95));continue}x.font=(f.italic?'italic ':'')+f.weight+' 40px '+f.family;for(let i=0;i<(r.latin?143:95);i++){const s=i<95?String.fromCharCode(i+32):i===95?" ":r.latin[i-96],l=i%32*64,t=j*r.stride+Math.floor(i/32)*64,m=x.measureText(s);if(m.actualBoundingBoxLeft>8||m.actualBoundingBoxRight>55||m.actualBoundingBoxAscent>47||m.actualBoundingBoxDescent>15||m.width>60)throw Error('Font glyph exceeds supported atlas cell: '+s);x.save();x.beginPath();x.rect(l,t,64,64);x.clip();x.fillText(s,l+8,t+47);x.restore();a.push(Math.max(1,Math.round(m.width*64)))}}for(let i=0;i<r.images.length;i++){const a=r.images[i],l=i%4*512,t=r.fonts.length*r.stride+Math.floor(i/4)*128;if(a.data){const im=new Image();im.src=a.data;await im.decode();if(!im.naturalWidth||!im.naturalHeight)throw Error('Empty replacement image');const f=Math.min((a.square?128:512)/im.naturalWidth,128/im.naturalHeight),w=im.naturalWidth*f,h=im.naturalHeight*f;x.drawImage(im,l+(512-w)/2,t+(128-h)/2,w,h)}else{x.save();x.beginPath();x.rect(l,t,512,128);x.clip();x.fillStyle=a.color;x.font=(a.italic?'italic ':'')+a.weight+' 80px '+a.family;x.textBaseline='middle';x.textAlign='center';if(a.wrap){let fs=44,lines=[],step=0;for(;fs>=10;fs-=2){x.font=(a.italic?'italic ':'')+a.weight+' '+fs+'px '+a.family;lines=[];for(const para of a.text.split(/\r?\n/)){let line='';for(const ch of para){if(line&&x.measureText(line+ch).width>496){lines.push(line);line=''}line+=ch}lines.push(line)}step=fs*(a.leading||120)/100;if(lines.length*step<=116)break}x.textBaseline='top';x.textAlign=a.align===2?'right':a.align===1?'center':'left';const xx=l+(a.align===2?504:a.align===1?256:8);lines.forEach((line,j)=>x.fillText(line,xx,t+6+j*step,496))}else x.fillText(a.text,l+256,t+64,496);x.restore()}}return {png:c.toDataURL('image/png').split(',')[1],advances:a,width:c.width,height:c.height}})()`
	var out atlasResult
	if err := c.eval(js, &out); err != nil {
		return err
	}
	h := len(req.Fonts)*stride + (len(req.Images)+3)/4*128
	if h < 64 {
		h = 64
	}
	if out.Width != textAtlasWidth || out.Height != h || h > 4096 || len(out.Advances) != len(req.Fonts)*glyphs {
		return fmt.Errorf("invalid text atlas dimensions")
	}
	raw, err := base64.StdEncoding.DecodeString(out.PNG)
	if err != nil {
		return err
	}
	im, err := png.Decode(bytes.NewReader(raw))
	if err != nil || im.Bounds().Dx() != out.Width || im.Bounds().Dy() != h {
		return fmt.Errorf("invalid glyph atlas PNG")
	}
	pixels := make([]byte, out.Width*h*4)
	for y := 0; y < h; y++ {
		for x := 0; x < out.Width; x++ {
			c := color.NRGBAModel.Convert(im.At(x, y)).(color.NRGBA)
			i := (y*out.Width + x) * 4
			if y < len(req.Fonts)*stride {
				c.R, c.G, c.B = 255, 255, 255
			}
			pixels[i], pixels[i+1], pixels[i+2], pixels[i+3] = c.B, c.G, c.R, c.A
		}
	}
	b := atlasHeader(p, v, req, rec, h)
	if glyphs == 143 {
		b[3] = '2'
	}
	for _, n := range out.Advances {
		if n == 0 || n > 3840 {
			return fmt.Errorf("invalid glyph advance")
		}
		b = le.AppendUint32(b, n)
	}
	if err = write(filepath.Join(dir, "text.hat"), b); err != nil {
		return err
	}
	return write(filepath.Join(dir, "text.txd"), encodeTXD(fmt.Sprintf("page_%02d", p.ID), out.Width, h, pixels))
}

func atlasHeader(p Page, v VisualPage, req atlasRequest, rec [textRecords]atlasRecord, h int) []byte {
	b := make([]byte, 48)
	copy(b, "HTA1")
	le.PutUint32(b[4:], uint32(p.ID))
	le.PutUint32(b[8:], uint32(textAtlasWidth))
	le.PutUint32(b[12:], uint32(h))
	le.PutUint32(b[16:], uint32(len(req.Fonts)))
	le.PutUint32(b[20:], uint32(len(req.Images)))
	le.PutUint32(b[24:], textRecords)
	le.PutUint32(b[28:], uint32(len(req.Extra)))
	for i, n := range helperRect(v) {
		le.PutUint32(b[32+i*4:], n)
	}
	for _, r := range rec {
		for _, n := range []uint32{r.Font, r.Size, r.Color, r.Align, r.LabelImage, r.ValueImage, r.Flags, r.Tracking} {
			b = le.AppendUint32(b, n)
		}
	}
	for _, r := range req.Extra {
		a := r.Style
		for _, n := range []uint32{a.Font, a.Size, a.Color, a.Align, a.LabelImage, a.ValueImage, a.Flags, a.Tracking, r.Rect[0], r.Rect[1], r.Rect[2], r.Rect[3], r.Leading} {
			b = le.AppendUint32(b, n)
		}
	}
	return b
}
