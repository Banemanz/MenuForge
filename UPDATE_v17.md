# v0.17 — control rows and cursor

User v0.16 gameplay report confirms Brief appearance is now satisfactory. The supplied log confirms page 38 and map viewport rendering, not individual rebinding or map interactions. The controls screenshot showed dim action labels, text overflow and a misaligned-looking selection. The pause screenshot showed two cursors.

## Changes
- Page 38 supports independent label and binding presentation for 28 foot and 25 vehicle row identities. Font, size, color, weight, italic, text override and image substitution. The optional 53-row model compiles to 106 extra HAT records, in addition to four role styles. Native row geometry bounds the text, and explicit label colors are opaque. Panel and selection rectangle hooks preserve native geometry and input. The original native control configuration decides which rows are active. Individual columns within a row still share a style; this is not row rearrangement or a new input system.
- Removed the compositor's synthetic cursor. Four verified native cursor sprite callsites are deferred until after composition and replayed in original order. Optional global custom image replaces those draws, using cursor.txd and HCR1 metadata with size and hotspot. No custom image by default. A failed custom draw replays native cursor. External OS cursor visibility is untouched. Hook signature mismatch leaves native calls alone.
- Workspace schema 7 validates optional cursor assets and accommodates legacy panel color records. No base game writes. Optional custom cursor test uses synthetic artwork only.

## Validation
Linux clang-cl/lld-link PE32 ASI and Windows amd64 Go editor both compiled. ASan/UBSan portable tests and mock COM tests passed. Fresh 44-page 720p normal workspace and separate 640x360 custom workspace (53 row records and cursor) exported and reopened via Chromium. Native tests on both verified 44 page surfaces, 24 live layouts, 44 widgets, 26 atlases, 2860 malformed surface cases and 312 malformed atlas headers each. Custom workspace has 118 extra text records across pages. Editor UI test covers row selection/style, cursor import/hotspot/removal. See validation/*v17*.log. No actual Windows or game execution here.

## Still outstanding
Actual v17 gameplay testing, independent binding columns/row layout, native font atlas extraction, complete character encoding and formatting, multiple imported fonts, independent map icons/legend, radio direct click, advanced animation, vanilla visual reconstruction. Internal Mod Loader pages intentionally remain native by user request. Do not claim functional equivalence from successful viewport rendering.
