package main

import (
	"bytes"
	"crypto/sha256"
	"debug/pe"
	"encoding/binary"
	"encoding/hex"
	"errors"
	"fmt"
	"image"
	"image/color"
	"image/png"
	"os"
	"path/filepath"
	"regexp"
	"strings"
)

var le = binary.LittleEndian

const baseline = "2fdfcddd505ac2a9b92de3d9735faf6b1d7479933123b938fc868e2a646ef680"
const tableSize = 44 * 226

func hash(b []byte) string { h := sha256.Sum256(b); return hex.EncodeToString(h[:]) }
func boundedFile(path string, max int64) ([]byte, error) {
	s, e := os.Stat(path)
	if e != nil {
		return nil, e
	}
	if !s.Mode().IsRegular() || s.Size() > max {
		return nil, errors.New("not a bounded regular file")
	}
	b, e := os.ReadFile(path)
	if int64(len(b)) > max {
		return nil, errors.New("file exceeds limit")
	}
	return b, e
}
func peTable(path string) ([]byte, error) {
	f, e := pe.Open(path)
	if e != nil {
		return nil, e
	}
	defer f.Close()
	h, ok := f.OptionalHeader.(*pe.OptionalHeader32)
	if !ok || f.Machine != pe.IMAGE_FILE_MACHINE_I386 || h.ImageBase != 0x400000 {
		return nil, errors.New("not supported i386 PE32 image")
	}
	const rva = 0x4ce008
	var data []byte
	for _, s := range f.Sections {
		if uint64(s.VirtualAddress) <= rva && rva+tableSize <= uint64(s.VirtualAddress)+uint64(s.Size) {
			if data != nil {
				return nil, errors.New("ambiguous PE section mapping")
			}
			data = make([]byte, tableSize)
			if _, e = s.ReadAt(data, int64(rva-s.VirtualAddress)); e != nil {
				return nil, e
			}
		}
	}
	if data == nil || hash(data) != baseline {
		return nil, errors.New("menu table does not match the supplied Hoodlum dump; packed/modified EXE not supported")
	}
	return data, nil
}
func chunk(kind uint32, b []byte) []byte {
	out := make([]byte, 12, len(b)+12)
	le.PutUint32(out, kind)
	le.PutUint32(out[4:], uint32(len(b)))
	le.PutUint32(out[8:], 0x1803ffff)
	return append(out, b...)
}
func take(b []byte, kind uint32) ([]byte, []byte, error) {
	if len(b) < 12 || le.Uint32(b) != kind || le.Uint32(b[8:]) != 0x1803ffff || uint64(le.Uint32(b[4:])) > uint64(len(b)-12) {
		return nil, nil, errors.New("invalid RW 3.6 chunk")
	}
	n := int(le.Uint32(b[4:]))
	return b[12 : 12+n], b[12+n:], nil
}
func encodeTXD(name string, w, h int, bgra []byte) []byte {
	b := make([]byte, 92, len(bgra)+92)
	le.PutUint32(b, 9)
	le.PutUint32(b[4:], 0x3302)
	copy(b[8:40], name)
	le.PutUint32(b[72:], 0x500)
	le.PutUint32(b[76:], 21)
	le.PutUint16(b[80:], uint16(w))
	le.PutUint16(b[82:], uint16(h))
	copy(b[84:], []byte{32, 1, 4, 1})
	le.PutUint32(b[88:], uint32(len(bgra)))
	b = append(b, bgra...)
	native := append(chunk(1, b), chunk(3, nil)...)
	root := append(chunk(1, []byte{1, 0, 2, 0}), chunk(0x15, native)...)
	return chunk(0x16, append(root, chunk(3, nil)...))
}

type Asset struct {
	Name   string `json:"name"`
	Width  int    `json:"width"`
	Height int    `json:"height"`
	Format string `json:"format"`
	PNG    []byte `json:"-"`
	ID     string `json:"id"`
	Source string `json:"source"`
}

var safeName = regexp.MustCompile(`^[A-Za-z0-9_.-]{1,31}$`)

func txdAssets(blob []byte, source string) ([]Asset, error) {
	root, rest, e := take(blob, 0x16)
	if e != nil || len(rest) != 0 {
		return nil, errors.New("invalid dictionary")
	}
	info, root, e := take(root, 1)
	if e != nil || len(info) != 4 {
		return nil, errors.New("invalid dictionary header")
	}
	count, device := int(le.Uint16(info)), le.Uint16(info[2:])
	if count > 512 || (device != 0 && device != 2) {
		return nil, errors.New("unsupported dictionary device/count")
	}
	var out []Asset
	seen := map[string]bool{}
	var total uint64
	for i := 0; i < count; i++ {
		var native, body, ext []byte
		native, root, e = take(root, 0x15)
		if e != nil {
			return nil, e
		}
		body, native, e = take(native, 1)
		if e != nil || len(body) < 92 {
			return nil, errors.New("bad native header")
		}
		ext, native, e = take(native, 3)
		_ = ext
		if e != nil || len(native) != 0 {
			return nil, errors.New("bad native extension")
		}
		name := string(bytes.SplitN(body[8:40], []byte{0}, 2)[0])
		w, h := int(le.Uint16(body[80:])), int(le.Uint16(body[82:]))
		fmtID := le.Uint32(body[76:])
		flags, depth, mips := body[87], body[84], int(body[85])
		if !safeName.MatchString(name) || name == "." || name == ".." || seen[strings.ToLower(name)] || le.Uint32(body) != 9 || w < 1 || h < 1 || w > 4096 || h > 4096 || mips < 1 || mips > 16 || body[86] != 4 || flags&2 != 0 || le.Uint32(body[72:])&0x6000 != 0 {
			return nil, fmt.Errorf("unsupported native raster %q", name)
		}
		seen[strings.ToLower(name)] = true
		total += uint64(w) * uint64(h) * 4
		if total > 256<<20 {
			return nil, errors.New("decoded dictionary too large")
		}
		var format string
		block := 0
		switch fmtID {
		case 21:
			format = "A8R8G8B8"
		case 22:
			format = "X8R8G8B8"
		case 0x31545844:
			format = "DXT1"
			block = 8
		case 0x33545844:
			format = "DXT3"
			block = 16
		case 0x35545844:
			format = "DXT5"
			block = 16
		default:
			return nil, fmt.Errorf("%s unsupported D3D format %d", name, fmtID)
		}
		if block == 0 && depth != 32 {
			return nil, errors.New("invalid depth")
		}
		data := body[88:]
		var level0 []byte
		for j := 0; j < mips; j++ {
			if len(data) < 4 {
				return nil, errors.New("missing mip")
			}
			n := int(le.Uint32(data))
			data = data[4:]
			mw, mh := max(1, w>>j), max(1, h>>j)
			want := mw * mh * 4
			if block != 0 {
				want = ((mw + 3) / 4) * ((mh + 3) / 4) * block
			}
			if n != want || n > len(data) {
				return nil, errors.New("bad mip length")
			}
			if j == 0 {
				level0 = data[:n]
			}
			data = data[n:]
		}
		if len(data) != 0 {
			return nil, errors.New("trailing mip data")
		}
		im := image.NewNRGBA(image.Rect(0, 0, w, h))
		if block == 0 {
			for j := 0; j < len(level0); j += 4 {
				a := level0[j+3]
				if fmtID == 22 {
					a = 255
				}
				copy(im.Pix[j:j+4], []byte{level0[j+2], level0[j+1], level0[j], a})
			}
		} else {
			decodeDXT(im, level0, format, block)
		}
		var p bytes.Buffer
		if e = png.Encode(&p, im); e != nil {
			return nil, e
		}
		out = append(out, Asset{Name: name, Width: w, Height: h, Format: format, PNG: p.Bytes(), ID: hash(append([]byte(source+"\x00"+name+"\x00"), p.Bytes()...)), Source: source})
	}
	_, root, e = take(root, 3)
	if e != nil || len(root) != 0 {
		return nil, errors.New("bad dictionary extension")
	}
	return out, nil
}
func c565(v uint16) color.NRGBA {
	r, g, b := uint8(v>>11), uint8((v>>5)&63), uint8(v&31)
	return color.NRGBA{(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2), 255}
}
func mix(a, b color.NRGBA, m, n, d int) color.NRGBA {
	return color.NRGBA{uint8((int(a.R)*m + int(b.R)*n) / d), uint8((int(a.G)*m + int(b.G)*n) / d), uint8((int(a.B)*m + int(b.B)*n) / d), 255}
}
func decodeDXT(im *image.NRGBA, data []byte, format string, block int) {
	w, h := im.Rect.Dx(), im.Rect.Dy()
	for y := 0; y < h; y += 4 {
		for x := 0; x < w; x += 4 {
			b := data[:block]
			data = data[block:]
			c := b
			if block == 16 {
				c = b[8:]
			}
			v0, v1 := le.Uint16(c), le.Uint16(c[2:])
			p := [4]color.NRGBA{c565(v0), c565(v1)}
			if format == "DXT1" && v0 <= v1 {
				p[2] = mix(p[0], p[1], 1, 1, 2)
				p[3] = color.NRGBA{}
			} else {
				p[2] = mix(p[0], p[1], 2, 1, 3)
				p[3] = mix(p[0], p[1], 1, 2, 3)
			}
			bits := le.Uint32(c[4:])
			var ap [8]uint8
			var ab uint64
			if format == "DXT5" {
				ap[0], ap[1] = b[0], b[1]
				if ap[0] > ap[1] {
					for k := 1; k <= 6; k++ {
						ap[k+1] = uint8(((7-k)*int(ap[0]) + k*int(ap[1])) / 7)
					}
				} else {
					for k := 1; k <= 4; k++ {
						ap[k+1] = uint8(((5-k)*int(ap[0]) + k*int(ap[1])) / 5)
					}
					ap[6], ap[7] = 0, 255
				}
				for k := 0; k < 6; k++ {
					ab |= uint64(b[2+k]) << (8 * k)
				}
			}
			for k := 0; k < 16; k++ {
				px, py := x+k%4, y+k/4
				if px >= w || py >= h {
					continue
				}
				cl := p[(bits>>(2*k))&3]
				if format == "DXT3" {
					cl.A = ((b[k/2] >> uint(4*(k%2))) & 15) * 17
				} else if format == "DXT5" {
					cl.A = ap[(ab>>uint(3*k))&7]
				}
				im.SetNRGBA(px, py, cl)
			}
		}
	}
}

// Primary evidence: Hoodlum texture-loader callsites, see ASSET_DISCOVERY.md.
var stockPaths = []struct{ Path, Role string }{
	{"models/fronten1.txd", "Radio icons and arrow"},
	{"models/fronten2.txd", "Background sprites"},
	{"models/fronten3.txd", "Alternate background sprites"},
	{"models/fronten_pc.txd", "Cursor and crosshair"},
	{"models/fonts.txd", "Bitmap fonts"},
	{"models/pcbtns.txd", "Input glyphs"},
	{"models/txd/loadscs.txd", "Loading artwork"},
	{"models/hud.txd", "HUD artwork"},
	{"data/fonts.dat", "Font metrics"},
}

// Resolve Windows-style case-insensitive names on Linux too; reject ambiguous matches.
func casePath(root, relative string) (string, error) {
	for _, part := range strings.Split(relative, "/") {
		files, err := os.ReadDir(root)
		if err != nil {
			return "", err
		}
		name := ""
		for _, f := range files {
			if strings.EqualFold(part, f.Name()) {
				if name != "" {
					return "", errors.New("ambiguous case-insensitive source")
				}
				name = f.Name()
			}
		}
		if name == "" {
			return "", os.ErrNotExist
		}
		root = filepath.Join(root, name)
	}
	return root, nil
}
func assetRole(name string) string {
	for _, spec := range stockPaths {
		if strings.EqualFold(filepath.Base(spec.Path), name) {
			return spec.Role
		}
	}
	return "Unclassified reference (usage not established)"
}
