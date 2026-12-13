# v0.18 — cursor shadow correction, direct radio selection, glyph clipping

The v0.17 pause screenshot still shows an offset second arrow. Hoodlum's actual cursor routine renders an enlarged translucent shadow followed by the opaque foreground, using the same sprite; v0.17 deferred both. This release tags the shadow callsites separately and omits the shadow only on successfully composited pages when a matching foreground is captured. Vanilla comparison and incomplete/overflowed cursor capture preserve the original calls. A valid optional custom image still replaces the captured foreground/shadow with a single quad. External OS or third-party cursors are not controlled by this hook. No synthetic D3D9 pointer is drawn.

Audio station icons are now directly selectable using the last successfully presented, fitted sprite rectangles. Identity is derived from the native sprite address (not draw order; selected logo draws last). A press/release on the same logo selects the existing radio station row and calls the verified native ScrollRadioStations routine with target-current, preserving the game's retune and settings-save behavior. Outside release, focus loss, stale pages, F9, missing sprites and signature mismatch do not retune. No native preferences are written directly. The native Off station (13) remains available through the usual row, but has no logo. Set DirectRadioSelection=0 to retain the old input path.

Atlas glyph geometry is clipped against each authored text box with correctly adjusted UVs. This prevents overhang from escaping tight control rows and adjacent value columns. Original text fallback is unchanged.

## INI defaults
NativeCursorShadow=0; DirectRadioSelection=1. Missing keys use these defaults; existing workspace assets are compatible. NativeCursorShadow=1 retains the stock two-pass cursor on customized pages.

## Validation
The native ASan/UBSan suites passed on the existing 44-page v17 workspace (44 pixel/region comparisons, 24 live pairs, 44 widget records, 26 text atlases, 2860 malformed surface variants, 312 atlas header mutations), with new cursor pass, radio gesture, and clipped glyph geometry assertions. The combined build timed out after compiling test_text; the remaining tests and PE link were run separately and succeeded. Win32 ASI and Windows x64 editor compiled; 16 Python tests and Go non-integration tests passed. No fresh full Chromium export was required for this backwards-compatible workspace change; actual game input/driver behavior still requires testing.

## Outstanding
Independent control-row reordering and binding columns, custom per-station artwork, independent map icons/legend placement, multiple imported font files, native character coverage and original bitmap font reconstruction, advanced animation and full vanilla visual parity. Mod Loader internal pages remain native by request. Do not infer complete parity from rendered menu logs.
