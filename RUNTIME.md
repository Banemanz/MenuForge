> **Current v0.10:** See UPDATE_v10.md and AGENTS.md first; this document also contains historical stage information.

> **Current v0.9:** Read UPDATE_v09.md (in project root) first; it supersedes previous scope and validation.

> **Current v0.8:** Read [UPDATE_v08.md](UPDATE_v08.md) first. It supersedes the older browser, texture lifetime, optional page scope and validation descriptions.

> **v0.7 update:** Read UPDATE_v07.md first. It supersedes earlier pure-device rejection, browser discovery, and test status. Use the freestanding compiled ASI; the legacy SDK runtime is historical.

# v0.6 Hoodlum runtime integration

Source: user-supplied Hoodlum assembly, not Compact reverse rewrite. DrawFrontEnd tail branch at 0x57C324 (E9 27 F4 FF FF) targets 0x57B750; wrapper preserves original DrawBackground invocation and returns its result. Input call at 0x58061B (E8 60 AE FF FF) targets 0x57B480 (5 stack args, ret 14h). Native entry signatures checked prior to patching. The native table at 0x8CE008 has 44*226 bytes; compare full original workspace copy and game header/immutable 12-byte slot prefixes, allowing native position mutations. Manager 0xBA6748; selected +0x54, menu active +0x5C, texture ready +0x15C, page +0x15D, mouse mode +0xB8, x/y +0xBC/+0xC0. Device pointer 0xC97C28; left mouse current/old 0xB73418/0xB7342C. CFont::DrawFonts 0x71A210. Game image base must be 0x400000. Any hook/table mismatch refuses installation. Hooking assumes early ASI initialization before game loop; no concurrent hot install/unload.

Pointer bridge validates native slot sets (33:0..4, 34:0..2, 41:0..6), suppresses stale/outside releases, preserves native navigation input, restricts custom mouse dispatch to press/release within same slot and fresh rendered page. Wheel-specific widgets not supported. Native actions are not rewritten. Ineligible screens use native code. Conditional modal state, focus loss, asset/device failures fall back to native. On partial GPU draw failure, vanilla is restored on next render, not necessarily current frame. Overlay calls native original render first; compositing does not prevent native processing. State block captures/restores D3D9 state, no new device, Present, Reset or swapchain. Native scene ownership is unchanged. Per-frame transient default pool texture and systemmem staging avoid retaining GPU resources across resets, but may be expensive; later cache keyed to lifecycle. No in-game verification yet; pure device fallback is deliberate. Potential conflicts with other frontend hooks: refuse signatures rather than chain unknown detours.

Base background importer: Hoodlum DrawBackground switch near 0x57B777; sprite slots 13–19 = back2..back8. Pages 2/9/10/16 back2; 1/26/33 back3; 0/28/35 back4; 3 back5 centered; 36/39 back6; 4/27 back7; 5/38 no base; default back8 right side. Composition based on 640x448 native coordinates, nearest-neighbor preview, not full stock visuals. Native text and conditional artwork pending. All three supplied dictionaries decoded: 13+8+2, inventory in extracted/stock_txd_inventory.json. Original user-provided files are not bundled.

## v0.12 runtime contract
HWR2 (widgets.hwr; see actual exporter) adds per-row font/scale/tint and title/info/radio/content geometry. The editor and native loader share the fixed layout contract; all 44 records validated. Scoped radio and stats/brief hooks capture original draw commands, preserve native actions and replay on the private live surface only after capture completeness checks. Radio selection remains row-based. Panel scaling and native font state restoration require real-game tests. Background-only path opt-in (`NativeContentBackgrounds=1`), default native fallback. See UPDATE_v12.md for remaining screens.

## v0.13 live-table adapter
See UPDATE_v13.md for validated table operands, dynamic page 33/7 composition, extension HWR2 box and failure behavior. Processing pages have no custom input. Original table remains read-only and theme bindings stay immutable.

## v0.14
Special screen capture uses same-frame deferred texture ownership; source/destination rectangles and a 500 ms presentation freshness guard gate native input transforms. No reset-sensitive texture retained between draws. Failure latch per special page; F9 resets. See UPDATE_v14.md for limitations.


## v0.15 text atlas
See [UPDATE_v15.md](UPDATE_v15.md) for current implementation and constraints. Use the matching editor and ASI with schema-6 export; optional `LiveTextAtlas=0` restores native text.

## v0.16 scoped text records
See UPDATE_v16.md for HTA1 extension and verified callsites. Native menu functions remain authoritative for messages and inputs.

## v0.17 control rows and cursor
See UPDATE_v17.md. key_rows.hpp maps native label and value y positions to foot/vehicle row ordinals and clamps glyph boxes. Panel/highlight hooks retain original rectangles. CursorGuard defers the four native cursor sprite calls and replays them or replaces them with one optional private textured quad; the compositor no longer draws a synthetic cursor. Cursor asset cache uses existing reset-safe texture policy. External OS cursor is not changed. Native input and slot mapping remain unchanged.

## v0.18
Cursor replay explicitly tags the two shadow sites and two foreground sites. On a successfully replaced page only a matching shadow is omitted by default; malformed/overflow capture and vanilla fallback retain original draws. HCR1 remains optional. RadioTargets records presented logo geometry and native station identity; RadioClick owns a matched press/release and invokes verified native station scrolling once, with stale/focus/exit gates. Glyph batches clip geometry and UVs to authored text boxes. See UPDATE_v18.md.

## v0.19
See UPDATE_v19.md for HWND cursor ownership and radio icon atlas records. No ShowCursor counter modification. Native map path unchanged.
