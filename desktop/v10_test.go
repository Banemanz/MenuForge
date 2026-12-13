package main

import (
	"bytes"
	"context"
	"encoding/json"
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestPresentationRecords(t *testing.T) {
	v := referenceTheme()
	p := v.Pages["5"]
	p.Map = &MapWidget{X: 10, Y: 10, W: 70, H: 70, Enabled: true}
	p.Style = &PageStyle{Gradient: "#112233", NativeFont: 2, NativeScale: 110, NativeTint: "#c0ffee", SliderFill: "#aa5511", FadeMS: 200}
	v.Pages["5"] = p
	if e := v.validate(); e != nil {
		t.Fatal(e)
	}
	b := styleRecord(5, p)
	if len(b) != 64 || le.Uint32(b[28:]) != 1 || le.Uint32(b[40:]) != 7000 || le.Uint32(b[48:]) != 0xffaa5511 {
		t.Fatal("style encoding")
	}
	p.Map.W = 99
	v.Pages["5"] = p
	if v.validate() == nil {
		t.Fatal("bad map accepted")
	}
	v = referenceTheme()
	p = v.Pages["41"]
	a := p.Entries["0"]
	a.Style = &EntryStyle{NativeLabel: true}
	a.Label = "Resume again"
	p.Entries["0"] = a
	v.Pages["41"] = p
	if e := v.validate(); e != nil {
		t.Fatal(e)
	}
	b = labelRecord(native.Pages[41], p)
	if len(b) != 116 || !bytes.Contains(b, []byte("Resume again")) {
		t.Fatal("label encoding")
	}
	a.Label = "~r~invalid"
	p.Entries["0"] = a
	if v.validate() == nil {
		t.Fatal("unsafe label accepted")
	}
}
func TestPresets(t *testing.T) {
	for _, name := range []string{"liberty", "frontier", "los-santos"} {
		t.Run(name, func(t *testing.T) {
			b, e := os.ReadFile(filepath.Join("..", "presets", name+".json"))
			if e != nil {
				t.Fatal(e)
			}
			var v Theme
			if e = json.Unmarshal(b, &v); e != nil {
				t.Fatal(e)
			}
			if e = v.validate(); e != nil {
				t.Fatal(e)
			}
			if os.Getenv("HUDIMIZER_PRESETS_EXPORT") == "" {
				return
			}
			parent := filepath.Join(os.Getenv("HUDIMIZER_PRESETS_EXPORT"), name)
			os.MkdirAll(parent, 0755)
			browser, e := browserPath()
			if e != nil {
				t.Fatal(e)
			}
			ctx, cancel := context.WithTimeout(context.Background(), 3*time.Minute)
			defer cancel()
			out, e := exportWorkspace(ctx, browser, parent, v, Imported{}, 640, 360)
			if e != nil {
				t.Fatal(e)
			}
			if _, e = reopenWorkspace(out); e != nil {
				t.Fatal(e)
			}
		})
	}
}
