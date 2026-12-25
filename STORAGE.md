# MenuForge lossless generated workspace storage (v0.29)

## Measured baseline
The v0.28 full install expands to 552.592 MiB. 121 generated map and TXD assets alone total 557,305,552 bytes. Text atlases ~194 MB, menu textures ~162 MB, background ~96 MB, live ~88 MB and the HD map ~16.8 MB. The ZIP was already compressed but extracted files were raw BGRA. New packing yields 61,676,247 bytes for the identical 121 assets (88.93% reduction). No GPU compression, resampling, atlas pruning, font degradation or alpha quantization. The full installation includes the editor, editable PNG data and metadata; browser caches and retained workspace backups are separate.

## Wire format: MFC1
All integers little-endian. Original filenames retained deliberately so no change to existing native record references or per-page loader. Files inside reference/ are never compressed, and original game TXDs never touched. A generated `.txd` or `map-preview.hmp` may start with MFC1 instead of raw magic. It is a private disk envelope, not a standard TXD. The canonical decoded bytes are exactly the old file. Files too small or with savings below 16 bytes stay raw.

| Offset | Field |
|---|---|
| 0 | ASCII MFC1 |
| 4 | u32 decoded byte size |
| 8 | u32 compressed payload length, excluding 16-byte header |
| 12 | u32 FNV-1a of decoded bytes (corruption check, not authentication) |
| 16 | bounded LZ token stream |

Token high nibble = literal length; low nibble = match length minus four. If nibble=15 append extension bytes, adding 255 until a byte below 255. Copy literal bytes. Unless end of payload, read a nonzero LE u16 backward offset, read match length extension if needed, and copy match (overlap intentional). Final sequence has zero low nibble and only literals (may be empty). Reject truncation, offset before start, decoded overrun, wrong length, invalid checksum or trailing bytes. Packed length must be smaller than decoded length. Decoded size capped at min(per-asset limit, 64 MiB+512). Native parser checks before allocating and existing TXD/HMP parsers validate after decode. Go encoder uses a 64K-entry hash table, no external dependencies; ASI has no new imports. Disk decode is on asset load, not a new per-frame step. Existing page/device cache behavior unchanged; D3D9Ex transient upload remains a separate issue. FNV is not a cryptographic authenticity mechanism.

## Source boundaries
`desktop/packed_assets.go`: packAsset, unpackAsset, readCompiledAsset, compactGenerated, verifyPackedAssets. Compiler generates all old raw files, computes original per-page manifest hashes, then compacts in its unpublished stage and records `asset_storage: "MFC1-or-raw"` and `asset_sha256` mapping allowlisted generated paths to decoded SHA256. Manifest schema remains 7, model schema remains 1. Reopen checks those hashes, prior HMP/text/cursor/motion validations still see decoded bytes. Raw old workspaces remain readable. Do not run generic TXD editors on an MFC1 envelope; decode first. The legacy renderer/tools are not the shipping ASI and may expect raw TXD.

`runtime/freestanding/packed_assets.hpp` validates/decompresses with caller-owned buffer. `runtime.cpp::readfile` checks magic after bounded disk read and allocates only validated raw size; corruption returns null to the existing fallback paths. No D3D state/format modifications. Existing game assets remain loaded through GTA. Never install old Hudimizer ASI with a packed workspace; it cannot decode MFC1.

## Migration and verification
`MenuForgeEditor.exe --compact-copy "C:\\old\\hudimizer" --compact-destination "C:\\existing-output-parent"` (or supplied CMD). Source is read-only; output must be outside GTA, not nested in source, and contain no existing menuforge directory. It copies generated files/references, does not copy old binaries, log, browser or backup; preserves editable model and decoded content; converts legacy INI section (ASCII/UTF-8; verify unusual encodings). It does not reraster, use Chromium or modify native identity. It validates source and final stage, then publishes. Use matching v0.29 ASI/editor. Back up old ASI/folder; never load both. Keep source backup until actual game test. Normal export/save packs automatically and retains normal transactional rollback. Existing backup folders remain intentionally; delete only when you have verified the replacement and no longer need rollback.

Test commands (Linux):
```
cd desktop
MENUFORGE_PACK_AUDIT=/path/to/old/workspace MENUFORGE_PACK_FIXTURES=/existing/empty/fixture-dir go test -run 'TestPacked|TestCompactCopy' -v
cd ..
MENUFORGE_PACK_FIXTURES=/existing/empty/fixture-dir bash Test-ASI-Linux.sh
```
Native fixture runner compares every Go-encoded asset to original bytes, with ASan/UBSan. Keep user art fixtures outside GitHub. Real default export/reopen at 1280x720 and full previous-workspace migration passed locally. Test actual GTA page switches, F9 fallback, map preview, custom cursor, motion backgrounds, live text and device reset. Measure first-load and repeated-page latency before changing caches.

## v0.30 compatibility

The MFC1 wire format and decoded hash rules are unchanged. The optional page 05 extended style is a separate 656-byte HST1 record. Use the matching pair when adopting the new controls. The supplied source-only starter export used native preview fallback and packed 120 generated textures from 540,528,320 to 54,805,508 bytes. This set excludes the optional HD artwork. The Go export test and native differential fixture readers now decode the envelope before TXD parsing. The legacy standalone TXD tools still expect decoded input.

## v0.31 optional sprite atlas

Page 05 HST1 can extend the 656-byte record by one 32-bit legend percentage at offset 656 (50–175). Omitting panel scale keeps legacy lengths. The model and manifest remain schema 1 and 7.

A page containing radar PNGs or independent animation gets sprites.mfq in the same lossless MFC1 and decoded hash path as other compiled assets. The raw little-endian MFQ1 header has magic at 0, page at 4, atlas width/height at 8/12, source canvas width/height at 16/20 and record count at 24. Page 05 uses zero canvas dimensions. The record size is 48 bytes. Its twelve DWORDs are ID, atlas X/Y, width/height, source X/Y, travel X/Y biased by 100, loop milliseconds, target scale and opacity. Radar IDs 1–63 use zero source origin, neutral encoded travel and three final zeros. Animated IDs are 256 plus merged layer index. Records are sorted by ID. Straight BGRA pixels follow, top-down with a duplicated edge gutter around each tile. Maximum atlas dimensions are 4096 square subject to the existing byte cap. Reopen checks decoded hashes, required files, IDs, timing and original icon pixels. Old releases do not understand the new fields.

## v0.32 optional records

- MFQ1 is unchanged for ordinary loops and radar sheets. MFQ2 uses the same header and 48-byte records. Before BGRA pixels each animated tile adds a trigger byte, key count byte and 0 or 2–32 six-byte keys. Trigger 0 always plays. Values 1–13 encode slot+1 on focus and 17–29 encode slot+17 for mouse hold. Each key stores time percent, dx+100, dy+100, opacity percent and little-endian uint16 scale percent. Interpolate linearly between strictly increasing times from 0 to 100. Reopen checks timeline bytes against the source.
- HST1 offset 76 uses bit 31 for selection pulse. The remaining duration stays bounded at 1000 ms. Page 05 optionally uses length 664 with a uint32 at 660. Bits 0, 1 and 2 enable fullscreen, direct guidance and world art. Offset 656 retains legend scaling. Unset options keep previous lengths.
- Page 05 reuses page-local map-preview.hmp (HMP1, optional MFC1) and the decoded manifest hash. PNG source stays embedded in theme.json. Exported themes and private editor binaries can contain artwork. Keep them off GitHub. New fields require the matching v0.32 pair.

## v0.33 page 05
Optional HST1 length 672 extends the 664-byte form. At 660 the flags add 8 for map information, 16 for dashes and 32 for this extension. At 664 use opaque ARGB or zero for selection color. At 668 use width 1–10 or zero for three pixels. All three words are little endian. Earlier records remain readable. Upgrade both binaries before re-exporting. MFC1 lossless texture storage is unchanged.

## v0.34
Page 05 uses the existing HST1 GPS bit. No graph files or new texture formats are generated. RoadRouting=1 under [MenuForge] is the default when absent. Set 0 to restore the v0.33 straight guide for existing GPS-enabled themes. Unchecked GPS remains off. Sample bends, road nodes and camera state are transient.

## v0.35
HST1 page 05 length 672 retains extension flag 32 at offset 660. Bit 6 means hide the route during driving. Bits 8–11 store width 0 (inherit) or 1–10 pixels. Bit 7, higher bits and widths above ten fail validation. Legacy files still load. Upgrade the editor and ASI together before exporting these settings.

The offline MFC1 encoder optionally tries a second match table pass for assets of at least 16 KiB. It indexes up to twelve trailing positions of each matched run and retains the shorter result. The fast encoding wins ties. This increases offline CPU work. There is no new decoder, texture conversion, runtime search table or extra texture upload. The 44-page test corpus produced 59,030,119 packed bytes from 557,305,552 original bytes. This is the generated asset size, separate from ZIP overhead.

## v0.36 live visuals
MFQ1 and MFQ2 are still emitted for old content. MFQ3 inserts four bytes per animated tile after all 48-byte tile records, followed by MFQ2 timelines and BGRA data. Bytes specify an earlier one-based tile index (0 for root), source 0–12, response 0–4 with bit 7 for play once, and a threshold 0–100. Sprite counts remain bounded at 16 animated tiles per motion-capable page. Radar sheets reject MFQ3. Invalid links, cycles and out-of-range controls are rejected. Parent IDs are page-local and independent of names. Hidden descendants are excluded at compile time. No theme contains native pointers. Older ASIs require the matching update to read MFQ3.

## v0.37

The optional page 05 HST1 extension is 688 bytes. It includes the 672-byte prefix with mode bit 32 set. Bytes 672–679 hold a little-endian 64-bit hidden marker mask, bit zero reserved. Offset 680 is RGB24 in a 32-bit word. At 684 the low byte holds outline width 0–5, and the remaining bits hold opacity 0–100. Omission retains earlier lengths and styling. The legend mask remains separate. MFQ3 response codes 4–7 fill from left, bottom, right or top. Old readers may reject new records. Restore a backup before downgrading. Stored PNGs and lossless pack codecs are unchanged.

## v0.38

MFQ4 keeps the MFQ3 layout. The link source byte holds source 0–12 in the low nibble and click_slot 0–12 in the high nibble. Zero disables the alias. Subtract one for the native slot. Response 8 displays percentage and 9 displays HH:MM. Bit 7 of the response still selects one-shot playback. Only the new features emit MFQ4. MFQ3 retains strict legacy source and response bounds. The HST1 688-byte page 05 record uses bit 7 of byte 684 for compact_legend. Bits 0–6 hold route edge width and remain limited to 0–5. Existing records default to original spacing. No texture format changes.

## v0.39

Only pages containing a visible nonempty animation.template emit MFQ5. The MFQ4 records and keyframes are followed by a length byte and 0–64 symbols for each tile in order. Bytes 1–8 represent value, health, armour, clock, page, slot, seconds and waypoint. Printable ASCII is stored directly. 128–255 address page-local glyphs. Other values are rejected. The first 576 rows of the existing sprite atlas reserve a 16 by 16 grid of 24 by 36 glyph cells at the left. Animated tiles start below it. Export rasterizes the glyphs once. The runtime expands at most 448 bytes per label and emits clipped quads through the existing texture batch, flushing at capacity. No second device, separate font texture or per-frame text rasterization. Pages without templates retain the older layouts. Keep rollback copies before upgrading.

## v0.40

The editor still emits MFQ5 for plain single-line templates. Any visible template with line breaks, an explicit tint or explicit alignment selects MFQ6 for the page. The existing length-prefixed caption stream permits byte 10 for line feeds (maximum three per row). A final little-endian 32-bit word per tile follows all captions before the atlas. Low 24 bits are RGB, default white. The high byte encodes 0 center, 1 left or 2 right. The reader rejects unknown alignment, truncated style tables and excess lines. Old records retain their former validation. Color and layout use the same glyphs and texture batching as MFQ5.

## v0.41

MFQ7 retains the MFQ4 link and timeline layout. After the timelines, one little-endian word per tile holds accent RGB in bits 0–23 and focus order 0–12 in the high byte. A nonzero order requires a click target. If pixels follow immediately, no glyph sheet is required. Otherwise the existing MFQ6 caption rows, style words and atlas follow. Only MFQ7 accepts caption codes 9 for accent, 11 for bold and 12 for reset. They consume no glyph positions. Style flags propagate across expanded values. Existing unstyled pages retain their earlier formats. Restore backups before downgrading.

## v0.42

MFQ7 reserves focus value 13 for spatial selection. Values 0–12 retain their previous meanings. Template codes 13 and 14 set italic and dim respectively until reset (12). Focus and template values occupy separate fields. No bitmap conversion or recompression is required for previous projects.
