> Current scope: [active handoff](new%20chat/HANDOFF.md). Historical version statements below are retained as technical evidence.

> Historical reference (v0.5 and earlier). For current v0.6 runtime and asset discovery, see RUNTIME.md and README.md.

# Primary evidence: Hoodlum frontend

Source: supplied `SA IDB dump(3).zip`, textual IDA export; `safunctionlist(3).txt`, named symbol map. No assumptions of Compact binary parity. All addresses below are virtual addresses, not file offsets or automatically safe patch sites.

## Data layout
Part 21: `.data:008CE008 ; CMenuPage MenuPages[44]`. The listing exposes `m_szTitleName`, `m_nPrevMenu`, `m_nStartingButton`, and each button's action, name, type, target, padding, X, Y, alignment. Header 10 bytes, button 18 bytes, page 226 bytes. The independent byte and field extraction matches exactly. Zero coordinates remain zero; the drawing code must be audited for effective positions. Nonzero actions include informational labels and conditional entries, not necessarily selectable buttons.

## Native dispatcher and state
Parts 06/07 (addresses are direct instruction sites):

| Site | Bytes / instruction | Interpretation |
|---|---|---|
| 00576FFC | `0F BE 96 5D 01 00 00` | Signed current page at manager +0x15D |
| 00577003 | `8B 46 54` | 32-bit current entry at manager +0x54 |
| 00577008 | `69 C9 E2 00 00 00` | Page stride 226 |
| 0057700E | `8D 3C C0` | Selected entry times 9, then scaled by 2 |
| 00577014 | `0F B6 B9 12 E0 8C 00` | Action byte at 0x8CE012 + page*226 + slot*18 |
| 0057CD54 | `0F BE 86 5D 01 00 00` | PC dispatcher reads same page |
| 0057CD5B | `8B 4E 54` | PC dispatcher reads same entry |
| 00573683 | `8A 86 5D 01 00 00` | SwitchToNewScreen reads old page |
| 00573689 | `88 86 5E 01 00 00` | Writes previous page to +0x15E |
| 00573696 | `E8 95 96 00 00` | Calls ResetHelperText |

These are structural confirmations, not a completed calling-convention or action-contract audit. `ProcessMenuOptions` also passes inputs to `ProcessPCMenuOptions` first; action ID alone is not sufficient for safe invocation. `ProcessUserInput` calls the dispatcher at 0057B66F and 0057B702, and CheckSliderMovement at 0057B70A. Prefer routing UI events into this native processing path after auditing the arguments and input gates. Do not reorder native slots or assume the static target field represents every transition.

## Rendering and lifecycle boundaries
- 0053E53E: `RenderMenus` tail-jumps to `DrawFrontEnd` (0057C290). Startup `FrontendIdle` calls the same function at 0053E82D. Both routes require coverage.
- 0057C2C6: `DrawFrontEnd` writes manager +0x1AE9; at 0057C2CD calls `CAudioEngine::IsRadioRetuneInProgress`; may clear that field at 0057C2D6. It also handles initial-page state. Do not simply replace its entire body.
- 0057C324: tail-jump to `DrawBackground` (0057B750), which also calls DrawStandardMenus. Audit other side effects before visual suppression.
- 0057B440 `Process` calls streaming, input, file actions, D3D resource cleanup; 0057B477 tail-jumps to CheckForMenuClosing. Preserve native lifecycle.
- Tail jumps are manually evidenced here and intentionally not included in the E8-only callsite CSV.

## Next implementation
Use native page/slot as persistent action identity; visual ordering, labels, positions, fonts and CSS independent. Inspect all draw-time conditionals, map and save dynamic providers, current input gates, frontend flags, original assets and video settings. Capture real runtime UI state and effective coordinates; then implement a validated adapter and retained layout renderer on existing D3D9/Ex device. Fail closed on mismatched binary or conflicting hooks. GTA-Reversed and Plugin-SDK are secondary naming/semantic guides, not proof of matching instructions or ABI.

## v0.12 additional verified direct calls
From Hoodlum assembly part 07: radio sprite draws 0x5747E3 and 0x5748F3 -> 0x7282C0; stats/brief routine calls 0x579541 and 0x57954A; stats text calls 0x574DC1, 0x574E4D, 0x5750BA, 0x57511B; brief text 0x5764E7; stat bar 0x574F54 -> 0x728640; brief indicator polygons 0x5766D9 and 0x576848 -> 0x7285B0. Runtime verifies expected call bytes before installing. Native font state snapshot 0xC71A60, 61 bytes, follows existing v11 evidence. Callsite verification does not establish real game replay correctness. See runtime/freestanding/runtime.cpp, panel.hpp, widget_layout.hpp.

## v0.13 dynamic table and mission packs
0x5798D4 `8A 88 12 E0 8C 00`, 0x57B4EF `38 9C 4A 12 E0 8C 00`, 0x57B586 `8A 81 12 E0 8C 00` are independent action-table accesses. Read operand minus 10 and require agreement. Confirmed in user dump part07. 0x579D1D/0x579D27 mission-pack conditional action mutation 11/20. Preserve source semantics, skip missing slots. Mod Loader source is secondary evidence of navigation insertion.

## v0.14 special input
Hoodlum part07: 0x58008D E8 3E 73 FF FF calls 0x5773D0 AdditionalOptionInput; 0x58006C E8 DF EE FF FF calls 0x57EF50 RedefineScreenUserInput. Both callees use ret 8. Input adapters preserve original arguments and return and temporarily inverse-map manager cursor +BC/+C0. Rendering callsites 0x57BA28 -> 0x575130 and 0x57BA66 -> 0x57F300 remain signature gated. CFont::SetOutlinePosition at 0x719590 (verified disassembly).

## v0.17 controls and cursor
DrawControllerSetupScreen labels at 0x57FA83/0x57FA9F use StretchY(69 + ordinal * step), reference height 448; DrawControllerBound at 0x57FAF5 receives 69 and truncates coordinates. Foot steps 11/15 (manager +0xD0), vehicle 13. Native row index arrays at 0x865598 and 0x865608. Foot indices: 0,2,3,12,13,11,10,4,5,6,7,14,15,16,22,23,24,26,27,28,29,34,36,37,38,39,42,1. Vehicle: 0,1,4,5,6,7,8,9,16,10,17,18,19,20,21,22,25,34,35,36,37,30,31,32,33. Value columns start at 270/640, step 75 (0x57EBB7). Rectangle sites 0x57F877 and 0x57EAD7 call 0x727B60. Cursor sites 0x57C0BC, 0x57C128, 0x57C1B2, 0x57C21E call 0x728350. Runtime checks original E8 signatures before installing. These are rendering hooks, not new native actions.

## v0.18 cursor and radio
Hoodlum part07 57C099..57C0BC and 57C18F..57C1B2 create RGBA(100,100,100,50) and offset shadow by StretchX(6)/StretchY(3); shadow rect extends by StretchX(24)/StretchY(21). 57C0C1..57C128 and 57C1B7..57C21E draw opaque white foreground at original mouse coordinates with StretchX/Y(18). Both passes use the same sprite in each branch (manager+158 or +154). Shadow suppression is intentional on custom pages only.
PrintRadioStationList 5746F0: loop starts at station 1 and sprite manager+FC, strides 4 to station 12. At 574717 the selected station skips the dim pass and is drawn last at 5748EC/5748F3 from manager+F8+station*4. 573A00 ScrollRadioStations(signed char) reads manager+52, exits for zero or active cutscene, adds signed delta, wraps outside 1..13, calls CAudioEngine::RetuneRadio and SaveSettings, ret 4. Native action 32 invokes it at 5771AD. Target-current yields exact target without crossing wrap boundary. No direct writes to manager+52 in MenuForge.

## v0.19
7187C0 parser [TOTAL_FONTS], [FONT_ID], [REPLACEMENT_SPACE_CHAR], [PROP] 26x8 and [UNPROP]; 718770 maps glyph 63 to space width; 719490 maps styles to texture/remap pairs; 7192C0 remaps glyph IDs; 718A10 native grid 16x12.8; 5798F9–579916 row increment 30 unless type 9 then 20; 579AF5–579B60 inherits previous position or starts (320,130). 57B477 E9 F4 B6 FF FF tail jump 576B70 CheckForMenuClosing. All primary Hoodlum dump.

## Map appearance audit (user supplied SA IDB dump(5).zip)
Part07 PrintMap 0x575130: 0x57516D C6 47 78 00 clears map initialization flag when either key test succeeds; 0x576307 C6 47 78 01 restores it. The zero branch switches off an active menu panel, sets origin/zoom and clamps player position; do not force it on unrelated pages or assume it is an independent PS2 widget. Map drawing flag +0x59 is set around rendering. +0x4A controls legend draw at 0x575F98; legend DrawWindow at 0x5760A1 and DrawLegend at 0x5761EB. Scoped hiding restores the preference byte after PrintMap. Verified E8 sites: 0x575B44 -> 0x588050 DrawBlips; 0x5759E4 -> 0x586650 DrawRadarGangOverlay(bool); 0x5860F7 -> 0x728350 CSprite2d::Draw(rect,color) inside DrawRadarSprite (0x585FF0), after native filtering/position calculation and before AddBlipToLegendList. Only change rectangle scale about its original center and tint during custom map capture. Calls outside capture forward unchanged. The source function list uses segment offsets +0x401000 for the first code segment; trust actual instruction addresses in part07. No raw dump committed.

Map projection: 0x58598C sets CRadar::m_radarRange to IEEE-754 0x453AE000 (2990.0), 0x585978/82 set origin to zero, 0x583530 normalizes world coordinates, 0x583491–0x5834B0 applies origin/zoom with Y inverted. 0x56E010 first eight bytes 8B 44 24 08 33 D2 3B C2, FindPlayerCoors uses explicit hidden return pointer at stack +4, player index +8, plain RET. Player 0 pointer at 0xB7CD98 (0x56E027); area global 0xB72914 (0x571746), script suppression 0xA444A1 and 0xA444A4 (0x575B32/3B). New read-only overview uses this position, never invokes PrintMap outside page 05. Native stock art calibration must be checked in-game. 

Legend placement: PrintMap 0x5760A1 E8 3A DE FF FF calls DrawWindow 0x573EE0 (six stack arguments, RET 18h at 0x57400B); rectangle left,bottom,right,top, native heading positioned relative to top. 0x5761EB E8 B0 C6 00 00 calls cdecl DrawLegend 0x5828A0 with integer x,y, signed sprite ID. Translate both window and entries by the same bounded integer delta. Both signatures must match before activating translation; otherwise both hooks forward unchanged. Window RGBA override retains native alpha when omitted. Verified from user dump part07. 

Waypoint: AdditionalOptionInput 0x5775D2 SetCoordBlip(type 4, position, display 2, CODEWAY), 0x5775DA 89 46 2C stores handle in manager+2C, E8 8E C7 00 00 assigns sprite 0x29 at 0x5775DD. SetCoordBlip 0x583820 A0 15 87 BA 00 53 56, trace base 0xBA86F0, stride 0x28, count 175 (0x58384C), world X/Y +8/+C, generation +14h, sprite +24h, active bit 2 at +25h, type bits 2–5/display low 2 at +26h. Handle index low 16 / generation high 16 (0x5838E7–F5). Read only, validate both signatures, generation and fields; never call native input or modify trace. 

## Coordinate overview blip audit
DrawBlips 0x588306 BF 14 87 BA 00 EB 03 establishes trace sprite base 0xBA8714 (trace array 0xBA86F0 + 0x24); 0x588310 tests active flag bit 2, 0x588318–1E decodes type, 0x58832E–47 handles coordinate/contact sprites except 41; 0x588384–8E strides 40 bytes to 0xBAA26C (175). DrawCoordBlip 0x586D7B–88 gates contact points on mission status; overview restricts type 4. 0x586E3A–45 accepts display 2/3; 0x586E4B–6E copies +8/+C and transforms entry/exit +0x20 if present (overview skips these). 0x586F17 calls HasThisBlipBeenRevealed; 0x583B03–2F checks trace flag bit 4, ZonesRevealed 0xBA372C >=80, or GetCurrentZoneLockedOrUnlocked(float,float) 0x572130. DisplayThisBlip(ushort as int, signed char -99) is native map sprite visibility test at 0x586073; thunk 0x583B40 -> 0x408040 (part01) -> 0x583B45. Guard entire thunk and entry bytes, obfuscated read target and single-player focus 0xB7CD74; cache predicate by ID for one frame. Zone predicate guarded by exact entry and visited array availability. No trace writes or native render calls. In-game validation still required.


## Exclusive frontend input and read-only pause map preview
- `57B457 E8 14 49 00 00`: Process calls UserInput `57FD70` (entry `83 EC 18 56 8B F1`). UserInput's original hover pass starts after `57FDE0 A2 05 E0 8C 00` (store previous selected slot) and ends at `57FF83 8A 86 B8 00 00 00`. The scoped detour replays the A2 store and jumps to `57FF83` only for a successfully presented custom static/live-row page; otherwise resumes `57FDE5`. Both paths preserve the already-pushed EBX/EDI and stack. Native Y-band hover uses `57FE43`/`57FE82`; it changes selection and hover state. Native DrawStandardMenus also sets hover latch at manager+1B00 to slider-arrow values 6–15. `580197`/`5801D8` derive mouse enter from the old hover latch; `580215` directly calls CheckSliderMovement before final `58061B` ProcessUserInput. Reset latch to zero before UserInput and skip the hover scan. Preserve physical pointer and keyboard/controller action path; only a press and release on the same authored rectangle generates mouse enter. Four core hooks install atomically or remain vanilla. Special full map/control-binding pages continue using their existing input adapters.
- `5759C3 8D 8F 48 01 00 00` selects the native full-world map sprite at manager+148. The following call at `5759C9` may already be detoured by MenuForge terrain tint, so validate only the unchanged LEA. `7FDCDB A1 E0 E9 B4 00 8D 34 10` loads RenderWare raster extension offset; `7FDE09 8B 2E 55 51 50 FF 92 04 01 00 00` passes its native texture to D3D SetTexture. Validate both signatures, root square raster, bounds, palette-free extension, D3D resource type and owning device; borrow texture for this frame only. No PrintMap calls, new native actions, global map state changes, or retained default-pool objects. Omit widget if unavailable; GTA verification required.


## v0.28 map navigation audit
Page 41 table slot 2 is action 5, GXT FEH_MAP, target 5 (verified from native.json and immutable menu table). The preview uses a synthetic pointer-target identity 12 internally, converted to existing native slot 2 only for selection/dispatch. No additional table entry or new native address. Page 05 slot 0 is action 2 (Back). The existing outer UserInput gate at 57FDE0 now also owns a successfully presented page 05, avoiding the old 580197/5801A2–5801D8 native Back hit path. AdditionalOptionInput at 5773D0 is still called; its map branch uses IsRMBJustPressed at 5774B7, new LMB at 5774C7 and 577D2C, wheelUp at 57761A/577683, wheelDown at 57794D/5779B2, mouse-mode flag +B8 at 577C50 and coordinates +BC/+C0. For a mouse outside the presented viewport, the hook temporarily clears the five new/old button/wheel bytes at B73418/B7342C and disables mouse mode, then restores them upon return. In-viewport coordinates use existing ScopedPointer. Native keyboard/controller path remains invoked. This is a scoped input correction, not evidence of gameplay verification. Existing patch signatures unchanged.

## v0.30 verification against supplied Hoodlum disassembly

Part07 005761E0 sign-extends the current MapLegendList word, then pushes ID, Y and X before 005761EB E8 B0 C6 00 00 calls cdecl DrawLegend. Only IDs 1–63 can be skipped by the new mask. Negative IDs take the special shape path at 00582DF8. At 00582E4B–50 the sprite path pushes color then rectangle. 00582E51 loads ECX from the address expression 00BAA250 + ESI*4. 00582E58 E8 F3 54 1A 00 calls 00728350. Part14 identifies that routine as CSprite2d::Draw(CRect const&, CRGBA const&) and shows C2 08 00 at 007283AB. The bridge uses ECX for this, dummy EDX and two callee-cleaned stack arguments. Only the five-byte legend call is new. A signature mismatch leaves the original call in place.

Part07 005860EA–F7 repeats this argument order and base/stride in DrawRadarSprite. 005860F7 E8 54 22 1A 00 precedes AddBlipToLegendList. No sprite pointer is dereferenced for ID selection. Misaligned/out-of-range pointers retain global styling. Both bridges forward unchanged outside the map appearance scope. Function-list offsets 001818A0, 00184FF0 and 00327350 agree after adding 00401000.

Rechecked 0058008D E8 3E 73 FF FF to AdditionalOptionInput, LMB reads at 005774C7 and 00577D2C, wheel reads at 0057761A/83 and 0057794D/B2, mode at 00577C50. A cancelled drag inside masks only current and previous LMB for this invocation. This audit does not verify actual game input timing.

## v0.31 complete legend transform

Rechecked 12 original rel32 calls in the supplied Hoodlum part07. Each address, five instruction bytes and resolved target is checked against this build's site table. Part14 confirms the callees. The preexisting 5760A1 window and 5761EB row hooks are prerequisites. Scaling activates only when the following nine drawing calls are also installed.

| Site | Bytes | Original cdecl target unless indicated |
| --- | --- | --- |
| 574001 | E8 FA 66 1A 00 | 71A700 PrintString, window title |
| 582DEE | E8 0D 79 19 00 | 71A700 PrintString, row |
| 582E58 | E8 F3 54 1A 00 | 728350 thiscall sprite, see v0.30 |
| 582F72 | E8 E9 4B 1A 00 | 727B60 DrawRect |
| 582FCB | E8 90 4B 1A 00 | 727B60 DrawRect |
| 583067 | E8 44 55 1A 00 | 7285B0 Draw2DPolygon |
| 5830CC | E8 DF 54 1A 00 | 7285B0 Draw2DPolygon |
| 583168 | E8 43 54 1A 00 | 7285B0 Draw2DPolygon |
| 5831CB | E8 E0 53 1A 00 | 7285B0 Draw2DPolygon |

PrintString takes two floats and a text pointer, with 12-byte caller cleanup. DrawRect takes CRect and RGBA references. Polygon uses eight floats and a color reference with 36-byte caller cleanup. DrawWindow uses the supplied rectangle directly at 573EF4 and derives its title position from the transformed bounds. Only the remaining title offset is scaled. Part14 SetScale at 719380 writes X and Y at C71A64 and C71A68 and returns with C3 at 719393. The hooks restore both values around the print. Signed special rows use the original branch and scaled shape coordinates. The existing radar hook at 5860F7 still comes after native filtering. Custom pixels never alter the native sprite array. Confirm nested calls, font batching and ordering on actual hardware.

## v0.32 projection and draw order

No new native patches. In the supplied part07, PrintMap's terrain paths join at 5759CE. 57591C/24 load manager +64h and add +6Ch, 575943/4C load +68h and add +64h, 575962/65 and 57597C/7F subtract the same zoom. The viewport conversions compare against 640 and 448. 5759C9 E8 82 29 1B 00 calls the whole-map sprite. 5759E2 pushes true, 5759E4 E8 67 0C 01 00 calls 586650 and 5759EE cleans the argument. Draw the optional quad there before the gang overlay, zone shading and 575B44 E8 07 25 01 00 blips. Native branches skipping the overlay retain their own presentation. No writes to origin, zoom or waypoint. The 62-unit inset is an empirical margin inside the approximately 60-unit border in the supplied screenshot. Confirm it against the installed widescreen configuration.

## v0.33 map ownership
Hoodlum PrintMap at 57526E loads the scale (D9 05 34 8B 85 00) and 575BF6 calls DrawRect (E8 65 1F 1B 00). Changed bytes relinquish page 05. For a shared overlay, leave 5759E4 alone. The alternate join at 5759CE loads AL from BA8270 (A0 70 82 BA 00), followed by 84 C0 75 0B. Preserve flags and general registers, mirror the skip when the flag is zero and [EDI+78h] is set, replay the load and return to 5759D3. This assumes the singleton manager. Verify with a debugger on a live game before release.

## v0.34 native vehicle routing
The supplied Hoodlum disassembly identifies CPathFind::DoPathSearch at 4515D0 (51 8B 44 24 3C 85 C0 53). ThePaths is 96F050 (408A85). The compiled x86 ASI loads this in ECX and calls 4515D0 with 19 stack words. Hoodlum returns with C2 4C 00 at 4516F2 and 451B60. Argument 1 is the vehicle type 0, then origin XYZ, invalid start node, destination XYZ, result buffer, short count pointer, capacity, distance pointer, radius, null destination hint, search limit, direction flag, invalid forbidden node and two false flags. Native CODEWAY uses Z zero at 5775BE.
4515FA and 4515FD select low-word area and pointer table +804h. 451A66 and 451A69 select the high-word node index and 28-byte stride. 451A8F reads the ID at +12h. 420A11–420A1D load signed compressed coordinates from 12, 10 and 8. No path code, streaming markers or search capacity have been patched.

## v0.35 driving radar
The supplied function list uses section-relative offsets. Hoodlum's gameplay call at 005869BF has E8 8C FC FF FF to CRadar::DrawRadarGangOverlay at 00586650, following PUSH 0 at 005869BD. Forward the cdecl bool before drawing. At 005869C4–CD the caller pushes false, -1 and calls 0056E0D0 (FindPlayerVehicle). Its first bytes are 8B 44 24 04 85 C0. The vehicle query is read-only.

CRadar::TransformRealWorldPointToRadarSpace starts at 00583530 (83 EC 08 8B 44 24 10). It subtracts radar origin, divides by range and rotates. Sample three world points to recover the affine transform. CRadar::TransformRadarPointToScreenSpace at 00583480 (A0 A1 67 BA 00 8B 4C 24 04) selects map or radar. Use only the radar branch, sampling centre and unit axes. Both take two vector pointers, output first, and return with C3. The hook refuses changed call bytes. An altered transform entry disables the feature at first use. This does not establish compatibility with every radar replacement.

Stock TXD names and order were checked against the part 21 tables 008CDF28 and 008CDFE0. Slot 1 starts with radio_playback after arrow. Slot 12 is radio_TPLAYER. The PC pointer uses mouse from fronten_pc.txd.

## v0.36 read-only binding inputs
In the supplied Hoodlum listing, 005892F1 and 005892F7 load the player ped from B7CD98 plus player offset and current health at ped+540h. 0058930D and 0058931C use the byte at B7CEE7 as denominator. Armour follows 00589109, 00589110 and 00589128 with ped+548h and B7CEE8. The implementation supports player zero only. It checks the ped field range and rejects zero maximum and nonfinite or implausible readings. No new hooks were installed. The clock reads use 0058EB95 and 0058EB9C (B70152 minute and B70153 hour). Waypoint set means a plausible manager handle, not proof that pathfinding succeeded.

## v0.37 marker identity

No additional hook or patch site. The existing sprite draw bridge compares the object address to the aligned 64-entry array at 00BAA250 documented above. Masking excludes index zero, misaligned pointers and objects outside the array. The separate legend call retains its row mask. Names follow the [Plugin-SDK radar enumeration](https://github.com/DK22Pac/plugin-sdk/blob/master/plugin_sa/game_sa/CRadar.h). Grouping is an editor convention. Native input and discovery are untouched.

## v0.38

Rechecked supplied Part07 at 005761C8–005761F9. ESI starts at zero. The signed ID at 00BA8318 + ESI*2, EBX (Y) and EBP (X) are pushed for 005761EB. The caller releases 12 bytes and compares ESI with its column split after the call. Record the original coordinate pair on every existing row interception. Consume one pair per visible row, resetting at the window call. No list, counter, stack argument count or native loop changes. The 175-pair buffer falls back to original coordinates on overflow.

Click aliases reuse the existing ProcessUserInput bridge, compatible live page check, presented mask and normal selection/enter path. Only command IDs 2, 5 and 54 in the compiled native table qualify. No new patch or native address. Clock digits reuse the v0.36 clock samples.

## v0.39

No additional native patch sites or memory addresses. Template inputs reuse existing bindings and the page clock. The existing compatible-page and presented-slot checks still gate mouse aliases. The added action IDs are 24–26, 33–35, 43, 46–52, 59, 60 and 63–65 from the native table. They request native Enter. The response of each setting to Enter remains an in-game check. The route readout only inspects the copied vehicle node path.

## v0.40

No added native calls, hooks, memory offsets or patch sites. The existing page check and slot dispatch now accept table actions 7, 8, 9, 30, 31 and 58. They use the same native Enter path. Actual game responses remain to be verified. The GPS changes use the existing copied path, player displacement and elapsed ticks.

## v0.41

No new native hooks, offsets or direct calls. Numbered navigation reuses the existing ProcessUserInput direction arguments and selection field. It consumes a single direction only on an eligible non-mouse frame with valid selection, focus and another enabled target. Confirm, Back and simultaneous directions pass through. The controller's actual event cadence remains a live check. The GPS change reads the same copied path and projected start used for the existing driving overlay.
