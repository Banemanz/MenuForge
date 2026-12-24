package main

import (
	"bytes"
	"fmt"
	"path/filepath"
	"strings"
)

type SceneMotion struct {
	Mode   string `json:"mode"`
	Period int    `json:"period"`
	Amount int    `json:"amount"`
}

func motionPage(p int) bool { return (fullStatic(p) || liveRows(p)) && p != 7 && p != 33 }
func (m *SceneMotion) valid(p int) bool {
	return m == nil || (motionPage(p) && oneOf(m.Mode, "zoom", "horizontal", "vertical", "diagonal") && m.Period >= 2 && m.Period <= 120 && m.Amount >= 1 && m.Amount <= 25)
}
func (m SceneMotion) record(p int) []byte {
	b := []byte("HMO1")
	for _, n := range []int{p, map[string]int{"zoom": 1, "horizontal": 2, "vertical": 3, "diagonal": 4}[m.Mode], m.Period * 1000, m.Amount} {
		b = le.AppendUint32(b, uint32(n))
	}
	return b
}

// Preserve the complete static page. Bake a second pass for the moving scene
// and a premultiplied foreground containing the exact same interactive regions.
func exportMotion(c *cdp, p Page, m SceneMotion, doc, dir string, w, h int, layout []byte, record map[string]any) error {
	css := func(rule string) string { return strings.Replace(doc, "</style>", rule+"</style>", 1) }
	bg, _, _, err := raster(c, css(".stage>*:not(.art[data-motion]){visibility:hidden!important}.stage::before{display:none!important}"), p, w, h)
	if err != nil {
		return err
	}
	set := func(params map[string]any) error {
		return c.call("Emulation.setDefaultBackgroundColorOverride", params, nil)
	}
	if err = set(map[string]any{"color": map[string]int{"r": 0, "g": 0, "b": 0, "a": 0}}); err != nil {
		return err
	}
	fg, regions, _, err := rasterPass(c, css("html,body,.stage{background:transparent!important}.stage>.art[data-motion]{visibility:hidden!important}"), p, w, h, true, true)
	reset := set(map[string]any{})
	if err != nil {
		return err
	}
	if reset != nil {
		return reset
	}
	if !bytes.Equal(regions, layout) {
		return fmt.Errorf("motion changed page %d hit regions", p.ID)
	}
	for name, data := range map[string][]byte{"scene.txd": bg, "overlay.txd": fg, "motion.hmo": m.record(p.ID)} {
		if err = write(filepath.Join(dir, name), data); err != nil {
			return err
		}
		record[name+"_sha256"] = hash(data)
	}
	return nil
}
func verifyMotion(dir string, id int, m SceneMotion, scene, overlay, meta string) error {
	for name, sum := range map[string]string{"scene.txd": scene, "overlay.txd": overlay, "motion.hmo": meta} {
		b, e := readCompiledAsset(filepath.Join(dir, name), (64<<20)+256)
		if e != nil || hash(b) != sum || (name == "motion.hmo" && !bytes.Equal(b, m.record(id))) {
			return fmt.Errorf("page %d invalid %s", id, name)
		}
	}
	return nil
}
