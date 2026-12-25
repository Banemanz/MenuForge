package main

import (
	"bytes"
	"encoding/hex"
	"errors"
	"fmt"
	"hash/crc32"
	"strings"
)

// Hoodlum CKeyGen::GetUppercaseKey 0053CF30 initializes with 0xffffffff,
// uses reflected CRC32 table, returns accumulator WITHOUT final XOR.
func gxtHash(key string) uint32 { return ^crc32.ChecksumIEEE([]byte(strings.ToUpper(key))) }

// Hoodlum GxtCharToAscii 69F810..69F89E. Only non-wrapping Latin ranges.
const stockLatin = "ÀÁÂÃÆÇÈÉÊËÌÍÎÏÒÓÔÕÙÚÛÜßàáâãæçèéêëìíîïòóôõùúûüýþ"

func decodeMenuLabel(raw []byte) (string, bool) {
	if len(raw) > 512 {
		return "", false
	}
	var s strings.Builder
	table := []rune(stockLatin)
	for _, b := range raw {
		switch {
		case b >= 32 && b <= 126:
			s.WriteByte(b)
		case b >= 128 && int(b)-128 < len(table):
			s.WriteRune(table[b-128])
		default:
			return "", false
		}
	}
	return s.String(), true
}

type TextRecord struct {
	Decoded bool   `json:"decoded,omitempty"`
	Hash    string `json:"hash"`
	RawHex  string `json:"raw_hex"`
	Label   string `json:"label"`
	ASCII   bool   `json:"ascii"`
}

func gxtBlock(b []byte, tag string) ([]byte, []byte, error) {
	if len(b) < 8 || string(b[:4]) != tag || uint64(le.Uint32(b[4:])) > uint64(len(b)-8) {
		return nil, nil, fmt.Errorf("invalid %s chunk", tag)
	}
	n := int(le.Uint32(b[4:]))
	return b[8 : 8+n], b[8+n:], nil
}
func gxtMenuText(b []byte) (map[string]TextRecord, error) {
	if len(b) < 4 || le.Uint16(b) != 4 || le.Uint16(b[2:]) != 8 {
		return nil, errors.New("only PC SA version 4, 8-bit GXT supported")
	}
	tabl, _, e := gxtBlock(b[4:], "TABL")
	if e != nil || len(tabl)%12 != 0 || len(tabl)/12 > 200 {
		return nil, errors.New("invalid GXT table list")
	}
	pos := -1
	for len(tabl) > 0 {
		name := string(bytes.TrimRight(tabl[:8], "\x00"))
		if name == "MAIN" {
			if pos >= 0 {
				return nil, errors.New("duplicate MAIN table")
			}
			pos = int(le.Uint32(tabl[8:]))
		}
		tabl = tabl[12:]
	}
	if pos < 4 || pos >= len(b) {
		return nil, errors.New("GXT MAIN offset")
	}
	keys, next, e := gxtBlock(b[pos:], "TKEY")
	if e != nil || len(keys)%8 != 0 || len(keys)/8 > 32767 {
		return nil, errors.New("invalid MAIN TKEY")
	}
	data, _, e := gxtBlock(next, "TDAT")
	if e != nil {
		return nil, e
	}
	lookup := map[uint32][]byte{}
	for len(keys) > 0 {
		off, k := int(le.Uint32(keys)), le.Uint32(keys[4:])
		keys = keys[8:]
		if off < 0 || off >= len(data) {
			return nil, errors.New("GXT text offset outside TDAT")
		}
		end := bytes.IndexByte(data[off:], 0)
		if end < 0 {
			return nil, errors.New("unterminated GXT text")
		}
		if _, ok := lookup[k]; ok {
			return nil, errors.New("duplicate GXT hash")
		}
		lookup[k] = data[off : off+end]
	}
	out := map[string]TextRecord{}
	add := func(key string) {
		if key == "" {
			return
		}
		h := gxtHash(key)
		raw, ok := lookup[h]
		if !ok {
			return
		}
		valid := len(raw) <= 512
		for _, v := range raw {
			if v < 32 || v > 126 {
				valid = false
				break
			}
		}
		label, decoded := decodeMenuLabel(raw)
		if !decoded {
			label = key
		}
		out[key] = TextRecord{Hash: fmt.Sprintf("%08x", h), RawHex: hex.EncodeToString(raw), Label: label, ASCII: valid, Decoded: decoded}
	}
	for _, p := range native.Pages {
		add(p.Key)
		for _, e := range p.Entries {
			if e.Action != 0 {
				add(e.Key)
			}
		}
	}
	return out, nil
}

// Keep all successfully decoded translations, including intentionally blank
// labels. Only the derived theme uses fallback text. Raw GXT stays untouched.
func fillMissingLabels(primary, english map[string]TextRecord) int {
	used := 0
	for k, r := range english {
		if old, ok := primary[k]; ok && (old.Decoded || old.ASCII) {
			continue
		}
		if r.Decoded || r.ASCII {
			primary[k] = r
			used++
		}
	}
	return used
}
func applyText(t Theme, records map[string]TextRecord) Theme {
	for _, p := range native.Pages {
		pid := fmt.Sprint(p.ID)
		v := t.Pages[pid]
		if r, ok := records[p.Key]; ok && (r.ASCII || r.Decoded) {
			v.Title = r.Label
		}
		for _, e := range p.Entries {
			if e.Action == 0 {
				continue
			}
			if r, ok := records[e.Key]; ok && (r.ASCII || r.Decoded) {
				k := fmt.Sprint(e.Slot)
				a := v.Entries[k]
				a.Label = r.Label
				v.Entries[k] = a
			}
		}
		t.Pages[pid] = v
	}
	return t
}
