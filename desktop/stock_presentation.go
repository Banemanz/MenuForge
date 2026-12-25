package main

import (
	"encoding/base64"
	"fmt"
	"strconv"
	"strings"
)

// Hoodlum 8CDF28 stores arrow first, then the twelve stations in native order.
// Source and member both matter. A similarly named HUD replacement is unrelated.
var stationTextures = []string{"radio_playback", "radio_krose", "radio_kdst", "radio_bounce", "radio_sfur", "radio_rls", "radio_radiox", "radio_csr", "radio_kjah", "radio_mastersounds", "radio_wctr", "radio_tplayer"}

func stockPresentation(t Theme, assets []Asset) (Theme, string) {
	backgrounds := 0
	for _, p := range native.Pages {
		k := strconv.Itoa(p.ID)
		v := t.Pages[k]
		if v.Image != "" {
			backgrounds++
		}
		v.Background = "#000000"
		v.TitleColor = "#accbf1"
		if v.Style == nil {
			v.Style = &PageStyle{}
		}
		v.Style.Selection = "#ffffff"
		// Give stock imports a visible route against both water and bright roads.
		if p.ID == 5 {
			v.Style.GPS = true
			v.Style.RouteColor = "#ffd65a"
			v.Style.RouteWidth = 4
			v.Style.DrivingWidth = 3
		}
		for key, a := range v.Entries {
			if a.Style == nil {
				a.Style = &EntryStyle{}
			}
			a.Style.NoFill = true
			a.Color = "#accbf1"
			v.Entries[key] = a
		}
		applyStockAnchors(p, &v)
		t.Pages[k] = v
	}
	v := t.Pages["3"]
	v.RadioIcons = map[string]string{}
	cursor := "native cursor"
	for _, a := range assets {
		if len(a.PNG) == 0 || len(a.PNG) > 512*1024 {
			continue
		}
		if !strings.EqualFold(a.Source, "fronten1.txd") && !strings.EqualFold(a.Source, "fronten_pc.txd") {
			continue
		}
		data := "data:image/png;base64," + base64.StdEncoding.EncodeToString(a.PNG)
		if strings.EqualFold(a.Source, "fronten_pc.txd") && strings.EqualFold(a.Name, "mouse") && cursorValid(&CursorStyle{Image: data, Size: 3.2}) {
			t.Cursor = &CursorStyle{Image: data, Size: 3.2}
			cursor = "editable cursor"
		}
		if !strings.EqualFold(a.Source, "fronten1.txd") {
			continue
		}
		for i, name := range stationTextures {
			if strings.EqualFold(name, a.Name) && validImageAsset(data) {
				v.RadioIcons[strconv.Itoa(i+1)] = data
			}
		}
	}
	if len(v.RadioIcons) > 0 && v.Radio == nil {
		v.Radio = &MapWidget{X: 5, Y: 67, W: 90, H: 10, Enabled: true}
	}
	t.Pages["3"] = v
	return t, fmt.Sprintf("%d backgrounds · %d/12 stations · %s", backgrounds, len(v.RadioIcons), cursor)
}
