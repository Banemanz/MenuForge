package main

import "encoding/base64"

// Optional user-provided art, embedded in release builds. Source-only clones
// without the images retain the native map; never download assets implicitly.
func starterMaps() map[string]string {
 out := map[string]string{}
 for _, kind := range []string{"waterless", "watered"} {
  b, err := web.ReadFile("web/starter-"+kind+".png")
  if err != nil || len(b) > 12000000 { continue }
  data := "data:image/png;base64,"+base64.StdEncoding.EncodeToString(b)
  if validMapArt(data) { out[kind] = data }
 }
 return out
}
func applyStarterMap(t *Theme) {
 v := t.Pages["41"]
 if v.PauseMap != nil && v.PauseMap.Art == "" {
  v.PauseMap.Art = starterMaps()["waterless"]
  t.Pages["41"] = v
 }
}
