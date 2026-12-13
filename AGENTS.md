# Hudimizer development handoff

This is a **partial source handoff**, not yet a complete buildable checkout. The complete v0.10 source and buildable Git bundle are delivered separately in the ChatGPT project. Do not publish a release from this partial checkout.

## Target and invariants
- GTA San Andreas classic PC 1.0 US Hoodlum, 32-bit ASI. Plugin-SDK 2025-10-25 when needed, but canonical runtime is freestanding C++ built with clang-cl/lld-link. Do not treat Compact GTA-Reversed as binary-identical.
- Primary evidence is user's Hoodlum IDA disassembly and named symbols; preserve menu table 0x8CE008 (44 x 226 bytes, 9,944 total) and 169 nonempty native entries. Never distribute original game executable, raw IDB dump or Rockstar texture/font assets.
- Hudimizer.asi lives alongside hudimizer/; editor EXE lives inside that folder. Import original game files read-only. Export independent private TXDs, immutable page/slot bindings, HTML/CSS and sidecars. No writeback.
- Preserve native actions and third-party menu modifications, including Mod Loader. Check actual callsite bytes before patching; fallback to native on mismatch. Existing D3D9 device only; no additional presenter.

## v0.10 direction
- Static HTML/CSS surfaces baked with portable Chromium, private page TXDs. Native content pages preserve sliders, save data, dynamic labels and game input. New scoped font/tint/slider presentation, HST1 style and HLT1 label records, static fade transitions, three inspired theme presets and experimental controller/keyboard-only map render-target viewport. These are not yet in-game verified.
- Canonical source: runtime/freestanding/runtime.cpp, core.hpp, d3d.hpp, live.hpp, map_capture.hpp, live_calls.inc; desktop/ Go editor, embedded desktop/web/ JS; Build-Linux.sh; tests and validation/.
- Read UPDATE_v10.md, HOODLUM_EVIDENCE.md, RUNTIME.md and new chat/V10_HANDOFF.md in complete local source first. Prior v0.8 confirmed in game on pages 41/33; v0.9/v0.10 newly introduced hooks still need actual GTA validation.
- Next: mouse coordinate transform for resized map, individual dynamic widget layout/input, stock font metrics and full visual fidelity, Mod Loader compatibility, no unnecessary logs or destructive changes. Compile locally, no GitHub Actions quota consumed. Do not report a feature as in-game tested based on a mock.
