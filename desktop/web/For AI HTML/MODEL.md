# MenuForge theme model

Canonical JSON schema 1: native_sha256, pages (un-padded decimal page IDs), optional cursor, stock_fonts and shared_layers. All 44 pages and existing native entry keys are immutable. Canvas 16:9; positions, widths and widget rectangles are percentages, font sizes are canvas-width units. Preserve actual native actions and GXT keys. Images/fonts use embedded data URLs. HTML is generated offline and is not executed inside GTA.

Page style supports colors, backgrounds, selection, hover/press, native text, panel and helper style. Entry style supports label_image/value_image, typography, border, gradient, no_fill, radius, tracking, button_height (1–100%, static pages only; zero automatic). Keep hit rectangles inside canvas and nonoverlapping. Layers can be panels, ellipses, wedges, text or images; page/shared layers may be used for decorative content. Background motion modes zoom/horizontal/vertical/diagonal; period 2–120 seconds, amount 1–25%. Not independent layer animations.

Page 03 radio_widget supports x/y/w/h/enabled and auto-wraps 12 station icons. radio_icons keys 1–12 hold optional image assets. Page 00/02/38 content_widget and page 33 extension rows are movable. Page 02 brief_blocks: four nonoverlapping relative boxes. Page 38 key_rows: 53 rows (28 foot, 25 vehicle), relative height 50–250, keep native slot identity. Use existing model examples for font and row fields.

## Map page 05
Use enabled map_widget (x/y/w/h; minimum 20% width and height), preserve Back outside it. Style map_hide_legend, map_hide_blips, map_hide_gangs, map_icon_scale 50–200, map_icon_tint, map_background. Legend fields map_legend_x/y 0–100%, map_legend_fill, map_legend_opacity 0–100%. Omission retains native. Terrain fields map_terrain_tint, map_water_color (surround only), map_unrevealed_color, map_unrevealed_opacity 0–100%. Colors #RRGGBB. Native map state and navigation are unchanged. The native legend retains its sizing.

## Pause map page 41
Native slot 2 can be a large clickable tile with explicit button_height and square PNG label_image containing north-up whole-world map, calibrated to +/-2990 world extent. Add map overview creates decorative static art; Create clickable map tile preserves native Map navigation. Enable map_overview_player, map_overview_waypoint, map_overview_blips independently. map_overview_size and map_overview_blip_size 1–8% of map side; colors map_overview_color, map_overview_waypoint_color, map_overview_blip_color. map_overview_sprite_ids optional unique IDs 1–63 except 41; omit for all supported coordinate sprites. map_overview_centered centers artwork; old workspaces retain left alignment. Ordinary coordinate blips observe native visibility/discovery; entity/contact/transformed traces excluded. Preview shows examples only. Disable markers before deleting artwork. Requires matching ASI; legacy HST1 lengths 64/80/96/112 and newer 128 supported.

Import edited JSON into editor, compile full workspace and test. Do not manually forge sidecars or hashes.

## Authored map crop
On pause page 41, map_overview_zoom is 100–400 (omit for 100). map_overview_pan_x and map_overview_pan_y are 0–100, omitted = 50. These are CSS background-position percentages of the available overflow, not GTA world coordinates. For zoom z=zoom/100, a full-map normalized coordinate u maps to u*z-(z-1)*pan/100. Markers outside the visible crop are omitted, and marker sizes remain relative to the visible tile. Use the original full-world square PNG, not a pre-cropped image. Create tile from PNG accepts user-supplied square PNG art, no GTA import required. Reset map crop restores the full map. Authored zoom/pan are static theme properties; clicking still opens the native interactive map. The optional 144-byte page-41 HST record contains zoom/pan at offsets 128/132/136, zero reserved at 140. Existing 64/80/96/112/128-byte records retain their original behavior.

## Independent live map preview (current v0.24)
The `pause_map_widget` name is historical: it now works on supported static pages other than pause. See WORKFLOW.md for the supported IDs, `map_effects` fields and examples. The independent native preview is read-only and separate from the clickable tile. It is added explicitly; defaults and presets remain unchanged. HWR3 is 528 bytes, HWR4 is 560 bytes for the new effects, and HWR5 is 592 bytes when replacement RGB is present.

## Additional model reference
- Required page fields: `background`, `image`, `font_data`, `title`, `title_color`, `entries`. Use an empty string for absent image/font/title as appropriate. Optional `font_files` holds custom2/custom3/custom4; custom uses font_data. `stock_fonts` at the root is imported from the user's game, never fabricated.
- Required entry fields: label, x, y, w, size, opacity, color, fill, font. Entry positions -100..100, width 1..200, text size .5..20, opacity 0..1; explicit button_height requires an in-bounds static hit region. Visual bounds must also pass actual raster layout validation. Style.native_scale 50..150 (0 omitted); page native_scale 75..125 (0 omitted). Font names sans, serif, mono, custom/custom2/custom3/custom4, stock_gothic, stock_menu, stock_subtitles, stock_pricedown; native live roles can use native. Imported font slots must exist.
- Layer kinds panel, ellipse, wedge, text, image. At most 64 in a page or shared collection. Required layer name, kind, x/y/w/h, opacity; x/y -150..150, w/h .05..250, rotate -360..360, radius 0..50, thickness 0..5, tracking -1..3, size 0..40. Optional color/end/stroke, angle 0..360, text/font/weight/align, image/fit (cover/contain/fill), hidden/locked/front. Shared layer pages array of 0..43 (empty = all). Front controls baked ordering, not a new native input layer. Layer font slots do not include stock bitmap faces.
- Global cursor is optional {image,size,hot_x,hot_y}; image is a data URL, size .5..10 percent of viewport width, hotspot 0..100 percent of image. Removing cursor uses original native cursor. Do not add a second OS cursor.
- Page 0 and 5 content_roles: exactly two when present, page 38 exactly four. Each role supports text/font/size/color/weight/italic/image; size .5..12 or omitted. Brief blocks page 2 exactly four; relative x/y/w/h inside widget, min 5%, leading 80..200, alignment left/center/right, optional text/image/font. Preserve role order and native data when no override is needed.
- Do not edit generated files directly. Manifest schema 7 is not theme schema 1. Generated files include TXD textures, SFM regions, HST styles, HLT labels, HWR widget records, HAT atlas, HMO motion, HCR cursor, native.json and manifest hashes. Model validation is followed by real browser raster and region validation. A successful export does not constitute gameplay validation.

## v0.24.1 correction
The native map widgets use the entire authored rectangle when map_effects.stretch is true. New previews and width/height edits explicitly set this flag; previously saved fitted layouts stay fitted until resized or switched. For shader-free edge-only fades, fixed-function interpolated vertex alpha composites over the custom page; a rejected water shader preserves edge fades and logs its HRESULT. No schema or HWR version change.

## v0.24.2 preview viewport
`map_effects.viewport` (boolean) selects proportional cropped preview on supported static pages; mutually exclusive with `stretch`. `zoom` (50–400, omitted=180) is the world square side in % of canvas height, clamped to box dimensions. `pan_x` / `pan_y` (0–100, omitted=50) select travel within the full texture. Read-only preview only, not page 05. HWR6 = 624 bytes, flags @528 include bit 3, optional replacement RGB @560, zoom/pan @592/596/600, all remaining reserved DWORDs zero. Previous HWR formats retained. Water key for static preview is now cached into alpha-capable texture and multiplied by edge ramps. See WORKFLOW.md.

## v0.24.3 water cleanup
Existing map_effects fields are unchanged. For read-only native previews, tolerance > 0 enables conservative 3x3 contextual water classification of chroma-compatible variants; zero is strict. Clean water speckles sets tolerance to at least 12. This is a color heuristic, not a semantic water mask. Page 05 retains its existing strict shader. Copy/paste widget preserves map_effects and pause_map_widget, no native actions.


## v0.26 native preview artwork
Optional `pause_map_widget.art` is an embedded square PNG data URL (maximum dimension 2048, encoded asset limit 16,000,100 characters). The authored alpha and colors are preserved, and `map_effects` controls crop/fit/stretch and edge fades, not color key/recolor on authored art. The optional generated `NN/map-preview.hmp` is HMP1 magic, width and height u32 LE, zero reserved u32, followed by exactly width×height×4 straight BGRA bytes, top down. Export manifest page `map_preview_sha256` and canonical decode are checked on reopening. Do not hand-edit the compiled file. Removing artwork removes the sidecar at next save. No change to HWR or schema 1/7, existing themes need no re-export for native quality improvements. Runtime map upscaling applies to native and authored sources <=512 pixels per side, disable with INI PreviewUpscale=0. This is only for the independent preview; the main interactive map remains native capture.

## v0.27 native map quality
No model or binary record change. Positive water tolerance enables opponent-color matching, bounded reconnect and local mixed-pixel matting on independent previews; zero remains strict. Sample water from reference sets map_effects.water_color from the original imported reference. Alpha-aware cubic 2x enhancement applies to sources <=512x512; PreviewUpscale=0 disables it. Authored PNG alpha remains authoritative. Source artwork is never replaced.


## v0.28 navigation and HD starter
`pause_map_widget.read_only` is an optional boolean, page 41 only. Omitted/false aliases a successfully rendered preview rectangle to native slot 2, target page 5. The authored map and original Map button are distinct press/release targets. True disables the alias; non-pause pages are inherently read-only. HWR slot 15 flags at byte 524 use bits 0–2 for markers and bit 3 for this read-only override. Older ASIs reject the bit-3 record, so use matching binaries. No record size/version change. `art` remains an authoritative embedded PNG, not a native TXD replacement. HD starter choices are ordinary `art` data URLs in the saved theme, not a new asset URI schema. Source-only editor builds omit the choices when local starter PNGs are absent. Page 05 still uses native rendering and the existing inverse pointer transform; the HD artwork is not substituted for its interactive tiles.

## v0.29 storage
Model schema 1 and manifest schema 7 unchanged. Generated textures may have MFC1 lossless disk envelope, manifest asset_storage=MFC1-or-raw and asset_sha256 contains decoded hashes for generated paths. Raw legacy accepted by new editor/runtime. This is a storage format, not a new theme property. Never edit generated files; use matching MenuForge binaries.

## v0.30 map and motion controls

On page 5 with the map widget enabled, these optional style fields affect presentation only.

```json
{
  "map_icon_opacity": 80,
  "map_radar_icons": {"41":{"scale":150,"opacity":100,"tint":"#ffc060"}},
  "map_legend_icon":{"scale":90,"opacity":100,"tint":"#ffffff"},
  "map_legend_hidden":[8,12]
}
```

Radar overrides use decimal sprite keys 1 through 63 without leading zeros. Each override replaces global scale, opacity and tint. Scale is 50–200%, opacity 0–100% multiplies native alpha, tint multiplies RGB. Legend sprite styling uses a separate object and does not resize text, special shapes or the panel. Hidden positive legend IDs must be unique. A skipped row leaves its space. Neither setting reveals undiscovered markers. Use the matching ASI and editor.

Optional layer boolean `move_with_scene` joins the page background pan or zoom. Applies to local and shared artwork, behind fixed layers, preserving order within the moving group. Omit `front` or set it false. Without scene motion the layer stays still. Close the layer panel for playback. Native controls and hit regions stay fixed.

## v0.31 independent artwork and map icons

On page 5 add optional style.map_legend_scale as an integer 50–175. This scales the window, heading, row spacing, labels, sprites and special shapes together. Growth is limited by screen space. Existing map_legend_icon styling remains relative to this scale. A style.map_radar_art entry such as "41" must match an existing map_radar_icons key. Supply a square PNG data URL of at most 256 × 256 pixels. Its alpha and colors are retained before native modulation. The same image is used on the map and legend, with separate styling. Removing the override removes its PNG. Native icon discovery and legend filtering still apply.

Local decorative foreground layers may use animation on pages supporting scene motion, even when background motion is off. Set front true, leave move_with_scene false and choose up to 16 animated layers per page. The loop travels to a target and back with smooth easing. Example fields for a layer follow.

```json
{"front":true,"animation":{"dx":4,"dy":-2,"period_ms":2400,"scale":115,"opacity":65}}
```

All five values are integers. Travel is −100 to 100 percent of page size. A complete cycle lasts 250–120000 ms. Target scale is 10–300 percent of the starting image. Target opacity is 0–100 percent of initial alpha. The starting shape must have visible pixels. Animation transforms the visible raster bounds, so keep the starting artwork inside the page. Animated artwork sits above baked controls, in layer order, with unchanged native hit regions. Avoid covering actions. Close Visual layers for playback. Shared layers still support grouped motion.

## v0.32 timeline and map options

An animation may include `keys`, an ordered list of 2–32 objects like `{"at":35,"dx":5,"dy":-2,"scale":125,"opacity":75}`. Use strictly increasing whole percentages from 0 through 100 inclusive. Adjacent poses interpolate linearly. Keep the simple motion fields valid for switching back. Optional integer `trigger` defaults to 0 for continuous playback. For a native slot n on that page, use n+1 for focus or −(n+1) for a mouse hold. Inactive artwork disappears. Page style `button_pulse` animates the selection decoration without moving the hit region.

Page 05 requires an enabled map_widget. Set style.full_map to hide the surrounding frame and controls, style.gps for a waypoint route, and style.main_art to a square north-up full-world PNG data URL up to 2048 pixels. Preserve the framed layout for switching back. Transparent areas reveal underlying GTA terrain. Pause widget artwork stays independent. The editor preview uses sample locations. Back up before export.

### Map page 05 (v0.33)
Use the map configuration dialog for previewing pan, zoom and a sample target. The preview camera and target stay in the editor. In the live style, map_info enables a zoom readout and D for direct distance in metres when both positions are valid. route_dash, route_color (#RRGGBB) and route_width (1–10 pixels, default 3) style the optional guide. See v0.34 below for road search. Keep native page and action IDs intact.

### v0.34 navigation
With gps enabled the ASI asks GTA for vehicle nodes on page 05. R reports road length and D reports direct distance when no route is available. The sample path in the editor demonstrates styling only. RoadRouting=0 in the INI restores the previous straight line. Set route_width and route_color for visibility against the terrain. Native targeting remains unchanged.

### v0.35 driving radar
The page 05 GPS switch also controls the driving radar. hide_driving suppresses only the driving overlay. driving_width accepts 0 for inherited width or 1–10 pixels. RoadRouting and DrivingGPS in the INI can disable the driving overlay globally. Existing radar owners take precedence. The editor street example is illustrative and does not run the game solver.

### v0.36 live visual widgets
Page-local animated layers support node (unique positive integer up to 65535), parent (an earlier animated node, 0 for root), source, effect, level (0–100) and once. All are optional fields on animation. Sources 0 through 10 are constant 100, slot position, mouse held over a button, waypoint handle present, wider than 4:3, first ten seconds, time of day, night, minute, player loaded and page position. Effects 0 through 4 are none, activate at or above level, activate below level, opacity and horizontal fill. A hidden or inactive parent hides descendants. Author in page space. Parent motion, scale and animation opacity carry to descendants. This is a visual tree with native input retained. Editor percentages are simulated, never saved. Use the matching ASI for new MFQ3 records.

Sources 11 and 12 read player-zero health and armour as percentages of their respective HUD maxima. The Vital signs preset creates a parent with two editable fill layers. Drag the parent in the canvas to move or resize the group.

### Map and meter extensions in v0.37
Page 5 style example `{"gps":true,"map_radar_hidden":[1,32],"map_legend_hidden":[2],"route_outline":"#172131","route_edge":2,"route_opacity":85}`. Use unique sprite IDs 1–63. Edge accepts 0–5 and opacity accepts 0–100. Omit these keys to inherit defaults. Animated layer response codes 4 through 7 fill from left, bottom, right and top respectively. The full parent rectangle anchors descendants even when cropped.

### Live readouts and navigation in v0.38
Example animated front panel motion object `{"period_ms":1000,"scale":100,"opacity":100,"source":11,"effect":8,"click_slot":2}` on page 34. Response 8 prints the normalized source as a percentage. Response 9 prints 24-hour game time and ignores the source. Use a dark, unrotated panel with space for white digits. Click slot is one-based, 0 disables. Only same-page Back, open-menu or Resume entries are accepted. Native controls win overlaps. Use `"compact_legend":true` in page 05 style to reuse hidden row positions.

### v0.39 text templates
Use a visible animated front panel. Example animation object on Display page 04 for the subtitles slot is `{"period_ms":1000,"scale":100,"opacity":100,"click_slot":5,"template":"HP {health}%  •  {clock}"}`. Template values are {value}, {health}, {armour}, {clock}, {page}, {slot}, {seconds} and {waypoint}. Use {{ for a literal opening brace. Each placeholder counts once toward the 64-symbol single-line limit. Templates supersede numeric readouts. Only use click_slot for actions listed by the editor. Omit it for passive text.

### v0.40 live labels
Use up to four lines and 64 symbols total, counting a newline or a token once. Example animation object `{"period_ms":1000,"scale":100,"opacity":100,"template":"HP {health}%\\n{clock}","caption_color":"#8ee3c8","caption_align":"right"}`. The tint uses six hex digits. Alignment accepts left, center (default) or right. All lines use one fitted size. Omit style fields for the older single-line format.

### v0.41 rich labels and keyboard/controller focus

Example main menu animation object `{"period_ms":1000,"scale":100,"opacity":100,"click_slot":2,"focus_order":1,"caption_accent":"#83e5bc","template":"{accent}{bold}OPTIONS{reset}  {clock}"}`. Accent and bold apply until reset, including across lines. Each directive costs one symbol. Use a six-digit hex accent. Order 0 preserves default navigation. Orders 1–12 place visible clickable aliases first, sorted by order then native slot. Repeated slots share one stop. Focus follows native selection. Choose eligible slots in the editor before exporting.

### v0.42

Use focus_order 13 on multiple click targets for spatial movement by visible center. Use {italic} and {dim} in templates, combine with {bold} and {accent}, then clear all using {reset}.

### v0.43 stock driving radar

The editor previews DrivingGPS=2. The gps field controls pause routing. Use hide_driving to suppress the vehicle line independently. A zero route_opacity hides both. Mode 1 follows gps on both displays.
