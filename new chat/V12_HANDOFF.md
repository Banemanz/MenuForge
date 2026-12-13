# Continue Hudimizer from v0.12

Read AGENTS.md, UPDATE_v12.md, HOODLUM_EVIDENCE.md, RUNTIME.md. v0.12 build and tests in validation/. User explicitly rejects background-only packages; actual editable native widgets required. No writeback, per-page private TXDs, editor inside workspace, build binaries locally, no GitHub Actions. Primary source is user Hoodlum IDA dump, not Compact GTA-Reversed. Latest actual user test logs are v0.10. v0.11 and v0.12 live paths need game tests.

Canonical code: desktop/project.go, widget_layout.go, web/editor.js and studio.js; runtime/freestanding/runtime.cpp, rows.hpp, panel.hpp, widget_layout.hpp. HWR2 fixed 496-byte records and schema 4; original 9,944-byte menu table unchanged. Build-Linux.sh runs sanitizers and creates real PE32 ASI; editor Go cross build in README. Do not ship original game assets. All presets and imported fixture checked; previews show editor, not in-game.

Prioritize full interactive map mouse transform, key bindings and conditional rows, processing screens and third-party entries. Then individual stat and live custom-font geometry, vanilla bitmap metrics, radio icon mouse interaction, animations. Do not widen hook assumptions without checking Hoodlum instructions. Keep fallback native and label partial implementation clearly. GitHub remote Banemanz/hudimizer is still only partial; full source in development archive.
