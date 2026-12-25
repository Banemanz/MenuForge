# CURRENT v0.44.1

Read [V0441_HANDOFF.md](V0441_HANDOFF.md). ASI-only radar hotfix over 587d7be60f17226c5a2f0dea1b6d8bfc07d565ac.

# CURRENT v0.44

Read [V044_HANDOFF.md](V044_HANDOFF.md) and FINISHING_QUEUE.md. Patch base 1c937e5b754e430342b3cdb3e39ec7d12f8fc172. Earlier notes are historical.

# CURRENT v0.43

Read [V043_HANDOFF.md](V043_HANDOFF.md) and FINISHING_QUEUE.md. Patch base 4df8364b7b33805c56fbf985a0b48c206c9f52af. Earlier notes are historical.

# CURRENT v0.42

Read [V042_HANDOFF.md](V042_HANDOFF.md) and FINISHING_QUEUE.md. Source patch base b3a357c57034f7cd662d44550604b0a98ce42ad0. Older notes are historical.

# CURRENT v0.41

Read [V041_HANDOFF.md](V041_HANDOFF.md) and FINISHING_QUEUE.md. Base revision for the v0.41 patch is ea7f787146f7205f75932dc1d051ad99fd841823. Older notes are historical.

# CURRENT v0.40

Read [V040_HANDOFF.md](V040_HANDOFF.md) and FINISHING_QUEUE.md. Apply the v0.40 patch over 8c9de1eaf7e83d8d2f3c160ce0337225709cadb7. Previous notes are historical.

# CURRENT v0.39

Start with [V039_HANDOFF.md](V039_HANDOFF.md) and FINISHING_QUEUE.md. Base revision for the v0.39 patch is bf6675c217b3c1b427e722d927bded340d8523fe. Earlier notes are historical.

# CURRENT v0.38

Read [V038_HANDOFF.md](V038_HANDOFF.md) and FINISHING_QUEUE.md. The v0.38 patch applies to v0.37 at 198d0b625a894b0328fb683e9dd50ae578a6a8b2. Older entries are historical.

# CURRENT v0.37

Start with [V037_HANDOFF.md](V037_HANDOFF.md) and FINISHING_QUEUE.md. The v0.37 patch applies to v0.36 at 83bc88e04fe22fb46f054da65835b8bc4bf00b6c. Entries below are historical.

# CURRENT v0.36 local candidate

Read [V036_HANDOFF.md](V036_HANDOFF.md) first. v0.35 is published at 469f7cb28417201250d113ea74c5936e5af2e97f. Apply the v0.36 patch over that revision. Older notes are historical.

# CURRENT v0.35

Read [V035_HANDOFF.md](V035_HANDOFF.md) and the status checklist in FINISHING_QUEUE.md. v0.34 source is 6d82b4c450541d4f4e43da0069388b6debcdbbda. Earlier entries are historical.

# CURRENT v0.34 local candidate

GitHub main now includes v0.32 and v0.33. Apply the v0.34 patch over a26228a9a1bda198f10c842380d0e2fcefe3375f. Start with [V034_HANDOFF.md](V034_HANDOFF.md). Earlier entries are historical.

# CURRENT v0.33 local candidate

Read [V033_HANDOFF.md](V033_HANDOFF.md) first. Apply v0.33 over v0.32. Earlier entries are historical.

# CURRENT v0.32 local candidate

Read [V032_HANDOFF.md](V032_HANDOFF.md) first. v0.31 is on main. The v0.32 source and binaries remain local. Prioritize the live checks in SMOKE_TEST.md, especially fullscreen pointer calibration, Ex transfers and Windows startup. Road routing remains open. Older sections below are historical.

---

# CURRENT v0.31 local candidate

Read [V031_HANDOFF.md](V031_HANDOFF.md), [FINISHING_QUEUE.md](FINISHING_QUEUE.md), ../STORAGE.md and ../HOODLUM_EVIDENCE.md. v0.30 is on GitHub. The following history is retained for compatibility.

---

# CURRENT v0.30 — MenuForge

Read [V030_HANDOFF.md](V030_HANDOFF.md), [FINISHING_QUEUE.md](FINISHING_QUEUE.md), [V029_HANDOFF.md](V029_HANDOFF.md) and ../STORAGE.md. The new handoff covers page 05, scene layers, D3D9Ex and packed test fixtures. Actual game and Windows driver tests remain outstanding.

---

# CURRENT v0.29 — MenuForge

Read [V029_HANDOFF.md](V029_HANDOFF.md), [FINISHING_QUEUE.md](FINISHING_QUEUE.md) and ../STORAGE.md first. They supersede all older branding and storage details. Historical v0.28 and earlier notes follow.

---

# v0.28 — HD starter artwork, clickable preview and map input

User provided waterless.webp (2048² RGBA, 1,300,377 fully transparent and 190,975 partial-alpha pixels) and watered.webp (2048² RGB). Converted losslessly from decoded pixels to PNG. Both optional PNGs in desktop/web/starter-waterless.png and starter-watered.png are included in the private development archive and embedded in the compiled editor. The selected waterless art is compiled into the full install's 41/map-preview.hmp (16,777,232 bytes) and theme.json. Source-only GitHub intentionally excludes these supplied images, with tools/prepare_starter_maps.py for reproducibility. If absent, editor falls back to native map. The new editor's data.js HTTP response appends HUDI_STARTER_MAPS and sets EXAMPLE pause_map_widget.art before editor.js clones it. TestStarterInstall uses the same starterMaps Go function. Both variants selectable, native restore and custom PNG import retained. Existing theme not automatically modified; update binaries then choose art/save, or install complete workspace. Named preset pause layouts place preview in right panel (IV/RDR) or below tabs (V), preserving existing custom art. All three actual page41 raster layouts passed overlap validation. Page05 default larger 90x71% map rectangle, themed legend fill/opacity and footer; no HD texture substituted into native interactive map.

Preview click: successful draw records actual destination rect, cleared before each new presentation/hide; only page41 with native slot2 enabled aliases rect to internal synthetic target12 -> native slot2/action5/target5. Distinct identity prevents drag from original Map button to preview activating. ReadOnly flag bit3 (slot15 flags @524) optional for page41; previous records accepted, other pages inherently read-only. No new native table entries or patch addresses. Page05 previously retained early native hover/Back; now existing exclusive UserInput gate owns presented page05, with persistent presentation until replacement/hide (no 500ms timeout for map), Back same-target release and native exit dispatch. ScopedMapMouse suppresses new/old five mouse button/wheel bytes and mouse mode outside the actual viewport only during AdditionalOptionInput; restores immediately. Preserve keyboard/controller and native map gestures inside, actual GTA verification needed. Evidence in HOODLUM_EVIDENCE.md. 846,400 new pointer cases, all native ASan/UBSan and Go tests passed; both Windows binaries and Linux editor compiled; real 44-page 1280x720 export/reopen passed, Chromium HD choice/restore/click toggle and preset layout checks passed, actual preset raster checks passed. Existing native water quality retained; shader path on interactive map, original radar icons, independent legend scaling, entity overlays, generalized animations still outstanding. D3D9Ex may transiently upload 16MB HD preview texture per frame; optimize only with verified reset handling. No game execution here.

---

# v0.27 — compression-aware map quality, actual map fixture

User supplied 512x512 map.webp and an in-game v0.26 screenshot. The provided WebP is a lossy decoded fixture, not an exact D3D texture capture. New mapWaterWeak uses bounded opponent-color direction and saturation matching, then seeded flood, supported diagonals and one bounded gap/locally coherent near-key repair. mapShore estimates a local water color from strong neighbors and a constrained foreground mixture over a 4-pixel Manhattan radius; dark lines guarded, 100% opacity/no replacement bypasses matte. New mapDeblock averages only very similar RGB/alpha neighbors; mapScale2HQ uses associated-alpha quarter-pixel Catmull-Rom, local anti-ringing clamp and low-contrast diagonal triangulation. Native <=512 sources deblocked and scaled 2x, authored <=512 skips deblock; higher resolution stays native. Strict tolerance 0 and authored alpha still work; PreviewUpscale=0 unchanged. No new native addresses, schema, or preset changes. Color masks remain heuristic and can remove legitimate similarly colored features. Runtime cache builds once per source/key cache lifetime; D3D9Ex still transient uploads, page hide can clear cache. Actual GTA/driver test not performed here.

Actual supplied map evaluation with stock key #728cb0 and tolerance 12: diagnostic blue pixels defined B-R>20, B-G>12, G-R>5; 48,320 source pixels match, v0.26 3,494 have alpha >20, v0.27 374 (~89.3% reduction). This is a proxy, not ground truth for water; bridges and blue structures included. New 512->1024 native probe ~0.20s including I/O on Linux. Separate synthetic opaque 1024 map downsampled 2x by BOX: old Scale2x PSNR 31.21 dB, new 32.35 dB, MAE old .955 vs new 1.198 (smoothing tradeoff). All native ASan/UBSan tests and Go tests passed, including 4096 flat alpha fixtures, disconnected channels, modded teal, isolated detail, opaque bypass, bleed, bounds. Chromium actual editor import, clipboard, restore and median-water sampler passed. tools/map_quality_probe.cpp + tools/test_map_quality_image.py run actual processing against a user-provided image; do not include stock map or user image in repository/development archive. Reuse v0.26 generated workspace; no re-export needed for runtime improvement. Matching editor/ASI rebuilt. Remaining interactive page05 water path, native radar artwork, legend scaling, dynamic entity markers and general animation still outstanding.

---

# v0.26 — map quality and external PNG artwork

User screenshot confirms prior Nightshift full install works and water is largely transparent but residual shoreline/water pixels remain. Source texture is presumed 512², actual GTA descriptor not supplied. `map_quality.hpp` now decodes immutable source RGB through old format decoder, classifies strong seeds plus previous local cleanup, traverses four-connected chroma-bounded weak candidates, and estimates mixed shoreline alpha against nearby non-water foreground only at zero water opacity/no replacement. Color-key heuristics cannot distinguish every blue feature; authored alpha is definitive. Tolerance zero bypasses contextual mask. `mapScale2` is alpha-aware tolerant EPX/Scale2x, 2× for <=512², then `mapBleed` fills invisible RGB from visible neighbors. No invented geographical detail, no per-frame CPU processing. Cache scratch is bounded, no retained DEFAULT resources; Ex still uses transient staging upload and can cost up to 4MB/frame for 1024². INI PreviewUpscale=0 disables 2×. Existing native workspace needs only ASI update for enhanced mask/scaling. Native map shader/capture page 05 unchanged.

Editor import **Use custom map PNG in game** stores square north-up full-world <=2048² PNG data URL in pause_map_widget.art. Go validates dimensions and decodes PNG to top-down straight BGRA HMP1 (16-byte header, width/height, reserved zero), writes per-page map-preview.hmp and manifest hash. Reopen checks exact canonical decode and rejects tampering or unexpected sidecar. Runtime bounded file load/fallback and separate cache; authored alpha bypasses water key/recolor, still uses viewport/markers/fades. Restore native artwork and Save removes generated file; reference-only PNG import remains distinct. Replace existing map from clipboard now supported, needed because Nightshift has default widget. No presets/default modifications. Existing HWR records unchanged. Native ASan/UBSan all passed, including 4096 scale/alpha fixtures, 102 connected shifted water pixels, isolated blue/road preservation, mixed shoreline and HMP1 validation. Go unit tests and complete 44-page custom-art export/reopen/tamper rejection passed; Chromium actual file chooser, alpha preview, copy/replace, restore and connected mask tests passed. Windows x86 ASI and x64 editor built; Linux editor built separately after combined build timeout. Actual game/driver test remains outstanding. No real map asset bundled. Test with user-owned PNG; do not claim exact geography without calibration. Outstanding: interactive page 05 water path, independent legend scaling, original icon art, moving entity/contact markers, generalized animation, interactive preview.

---

# v0.25 — complete starter installation

User requested improved defaults and a full install. Shipped Nightshift starter is `desktop/web/example-theme.json`; `data.js` embeds the exact same model. The old raw `default-theme.json` remains the native reference used by import. Named presets unchanged. Starter includes all 44 page identities, dark teal/mint panels and dialogs, pause page 41 live native map (proportional viewport, water key, 5% fades), audio wrapped radio on right. No new runtime changes. `TestStarterInstall` validates exact editor/model agreement and exports/reopens a real 1280x720 workspace when MENUFORGE_STARTER_EXPORT points to an empty parent. Chromium previously stalled late in the HD export; compileWorkspace now restarts the renderer every 11 pages, preserving staged transactional publication. Successful 44-page export/reopen took 36.83s on local Linux. Full native tests and Go tests passed; actual Windows ASI/editor and Linux editor compiled. Package root MenuForge.asi and whole menuforge/ folder with editor inside. No game files/ASI loader/browser bundled. Full install should replace, not merge, old workspace after backup. Actual GTA gameplay remains outstanding.

---

# v0.24.3 — contextual water cleanup and widget reuse

User screenshot confirms native preview alpha removal and proportional cropping work, but residual blue speckles remain. Before/after screenshots have different viewports, so do not compare pixel counts as a controlled measurement. Implemented bounded chroma-compatible color matching with immutable 3x3 neighborhood support (strict seeds or homogeneous near-key region); strict tolerance zero disables contextual cleanup. Max extra RGB tolerance is 24, capped at 64; chroma residual limited to 16. No recursive propagation, no per-frame readback. Existing HWR records unchanged. The cached native texture remains the only game-side cleanup target; page 05 is still shader-based. Actual GTA retest required. Editor uses matching classifier for preview references, caches processed reference on key settings, exposes Clean water speckles (>=12), Strict water key, Load map reference PNG (session only), Copy map widget / Paste live map preview; no preset changes. Native regression fixture 7,046 checks, 551 strict residual pixels -> zero on synthetic drift field, road/land/isolated blue protection; not a claim of perfect segmentation on actual game assets. New tests in test_water_cleanup.cpp and tools/test_editor_map_effects.py. Build matching ASI and editor and package full source. Remaining map icon replacement, legend scaling, dynamic entity blips, interactive preview and generalized timelines remain outstanding.

---

# v0.24.2 — cropped proportional preview and cached water key

User confirmed edge fades visibly work but water is opaque in v0.24.1. Sample screenshot water is around RGB 114/140/175–177, within default #728cb0 tolerance 8. Actual shader HRESULT not supplied. Added independent native preview water processing: read supported D3D9 RGB565/XRGB/ARGB/DXT1/3/5 texture via direct lock when possible, otherwise render once at native resolution and read back ARGB8 via temporary RT + SYSTEMMEM surface. Key by max RGB channel difference and two-level transition; store alpha/recolored result in reset-safe MANAGED or SYSTEMMEM, transient upload on Ex, no per-frame readback. Cache invalidated when source/device/key changes or custom page hides/F9. Preview water and edge alpha multiply through fixed-function D3D9. Interactive page 05 still shader-based water effects; no claim its shader works in-game. Runtime logs loaded widget flags and cache diagnostics. 2048² limit for cached source. Native data unchanged.

User clarified resizing means reveal more of map, not stretch. New read-only preview default viewport mode: world side = max(canvas height * zoom /100, box w, box h); UV extent is box/side, origin = unused UV * pan %. Same crop and offscreen clipping for all preview markers; editor image remains square and crops inside box. Width/height changes select viewport mode. Explicit Fit whole map and Stretch texture remain; old themes retain saved mode until edited. Page 05 retains fit/stretch (native legend/input constraints). HWR6 624 bytes, viewport flag 8, zoom/pan 592/596/600, reserved zero; HWR1–5 preserved. New editor/ASI required and workspace must be saved/exported. Presets unchanged. Build local and test with Test-ASI-Linux.sh, Build-Linux.sh, MENUFORGE_NO_SANDBOX=1 MENUFORGE_EFFECTS_INTEGRATION=1 go test (desktop), tools/test_editor_map_effects.py. No Actions. Tests passed: 10,389 new projection/alpha comparisons, direct RGB and DXT1/3/5 format cases, HWR6 invalid-record cases, keyed fixed-function blend/UV draw check, existing regression suite, 44-page export/reopen, Chromium crop UI. Both Windows binaries and Linux editor compiled. Actual GTA water/cache validation remains outstanding; report errors, never claim in-game test.

---

# v0.24.1 — free aspect and reliable edge fade correction

User showed the preview grid staying square inside a wide rectangle and reported map fades not appearing. New preview widgets and manual width/height changes now set map_effects.stretch=true; explicit Fill rectangle and Fit original aspect buttons beside geometry; existing saved themes untouched until edited. Reset effects preserves aspect choice. Placeholder grid also has CSS edge masks. Same HWR4/5 contract, no preset edits or new native hook addresses.

Runtime edge-only fading now uses D3D9 fixed-function vertex diffuse alpha, with a ramp mesh (max 578 triangles in one DrawPrimitiveUP). Eight subdivisions per corner axis; single-axis fades use only ramp boundaries. Source RGB is modulated by page brightness, source alpha comes from the ramp, not captured texture alpha. Map-only alpha blends over the opaque custom menu; marker overlays stay opaque. Water key/recolor still use the optional PS2 shader; failed creation/bind/constant upload falls back to the fixed-function edge mesh with explicit HRESULT logging. The actual cause on the user's driver is not confirmed. No driver or GTA execution here. Existing shader reference tests remain intact. ASan/UBSan halt-on-error clean: 1,105,338 additional interpolation samples, max alpha error 0.005776, and mock COM draw/failure/state-restoration checks. Chromium tested add, fit, width resize, recolor, opacity, fades on art and placeholder; full 44-page export/reopen passed. Windows x86 ASI and x64 editor plus Linux editor cross-built. Source pushed; use latest full archive. Run Test-ASI-Linux.sh, Build-Linux.sh and tools/test_editor_map_effects.py. Remaining outstanding features listed below.

---

# Current handoff — v0.24 reusable map effects

User confirmed the previous native read-only pause map preview visibly works in GTA (screenshot). They asked for a reusable widget on other pages, water alpha and recolor, arbitrary aspect ratio, independent edge fades, and richer AI documentation. Keep existing presets/default JSON and native action IDs untouched. Always build actual Win32 ASI + matching x64 Windows editor, supply update and full development ZIPs, push source to main, never use GitHub Actions. The full Development ZIP includes all build inputs and a Linux editor. Use the latest archive in the Library rather than reconstructing the whole repo from a connector.

## Implemented
- Toolbar + Add Element picker for page layers and compatible native widgets; optional native map preview on 16 static pages 1,6,15,19,22,23,24,25,28,29,30,32,34,35,37,41. Read-only native texture and supported coordinate markers, no new menu actions; unavailable texture omitted. Do not call PrintMap on unrelated pages. Live-row and special pages are not generic preview targets yet. Page 05 retains interactive native capture.
- `map_effects` per page controls native preview or full-map capture: stretch, key_water, water_color, tolerance, water_alpha, replacement_color, left/right/top/bottom. User-configurable max-RGB distance chroma key, two-channel-level feather, independent recolor and transparency, product of four edge ramps. Default water key #728cb0 based on user's screenshot. Existing static clickable map art has separate HST crop settings and is not postprocessed. Preview markers remain readable above postprocessed image; full map capture includes its legend and markers.
- HWR4 560 bytes = 17 records; HWR5 592 = 18 records. At offset 528: flags bit0 stretch, bit1 alpha key, bit2 recolor; key RGB @532, tolerance @536 (0–64), water alpha @540 (0–100), edge widths @544/548/552/556 (0–50). HWR5 replacement RGB @560, remaining 28 bytes zero. HWR4 forbids bit2; HWR5 requires bit2. HWR3 and older formats preserved. Page 5 zeroes independent widget slot 15. All dimensions still bounded. Native preview and full capture use same destination for projection/pointer mapping.
- Map-only PS 2.0 bytecode, one texture sample, no per-frame CPU readback or new DLL. Corrected one-distinct-c-register-per-instruction limit using r4, per Microsoft ps_2_0 register reference. Original menu remains opaque under fade; only map image composites against custom page. Shader creation failure produces opaque legacy fallback; actual D3D9 driver acceptance and GTA effects still require user test. Shader held per device and restored with state block. No new executable patches or addresses in this pass.
- Canonical embedded AI authoring guides README.md/MODEL.md/WORKFLOW.md are exported into each workspace. Historical page-41 restriction superseded. Full model field and compatibility details plus JSON example, save/backup and native-action safety.

## Validation
Build-Linux.sh runs native ASan/UBSan, standalone ASI build with 30 verified imports, Go unit tests, Windows x64 and Linux x64 editor builds. New test_map_effects interprets actual serialized shader opcodes and compares against reference: 178,920 color/alpha/fade cases, read-port restriction, HWR4/5 and geometry. Actual Chromium export/reopen of 44 pages with effects on 5/34/41 passed. Chromium source-inline UI on page 34 exercised picker, color, opacity, stretch, edge fade and removal. Synthetic reference image only. Existing 393,129 input pairs and 900,000 crop projection cases still passed; previous user screenshot confirms previous map widget, not this shader. Native shader driver and Windows execution not available here. See validation/current/map-effects-*.log.

## Still outstanding
Individual icon artwork replacement, independent native legend scale/layout, moving entity/contact blips, truly interactive preview on arbitrary pages, live-row preview overlap/input integration, broader editor animation/timeline and arbitrary new native action semantics. Never claim these are implemented. Do not change native actions or unsupported pages merely to widen coverage. User wants total visual freedom, but prefer concrete safe extensions and real tests over speculative native calls. Test existing EXE/ASI in GTA first, especially color key/tint interaction, full map inverse pointer under stretch, pure D3D9/Ex and mod compatibility.
