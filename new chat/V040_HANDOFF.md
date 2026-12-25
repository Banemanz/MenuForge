# MenuForge v0.40

Close GTA and the editor, back up the INI and current workspace, then use Update over an existing install or Full for a clean install. Keep both binaries together. Export after editing. The private Development package includes both starter PNGs omitted from GitHub.

## Live labels

Choose Edit layers → + Live label. Give a two-line panel enough height, then enter these lines in Text template.

```text
HP {health}%   ARM {armour}%
{clock}   PAGE {page}
```

Set Text tint and Text alignment, inspect the simulation and select Preview widgets. All lines use one size fitted to the longest expanded line and the panel height. The editor approximates the monospace font. The game samples the glyph atlas created during export. Color applies to all lines and combines with the page fade. Opening braces escape as {{. The four-line and 64-symbol limits include blank lines and line breaks. Each token costs one symbol. See V039_HANDOFF.md for token definitions and glyph limits.

## Native actions and stock settings

Eligible native slots now include radio EQ, radio retuning, control type, joypad configuration and on-foot and vehicle control configuration. Choose the original slot in Click action. Aliases retain native Enter behavior and require a matching press and release. If the game requires directional input, use its native controls. Custom actions cannot execute user code. Existing row hits take priority.

Reimport a separate copy of the stock data to try the new user track, mouse and joypad layouts (26, 39, 40). Left-aligned settings use the original explicit anchors and a wider row at X=40. Centered Back rows remain independent. Implicit spacing is estimated. The track prompt is left alone. Existing authored themes are unchanged.

## GPS

Road readouts below 1000 metres use metres. Longer roads show kilometres rounded to one decimal place. Direct distance fallback remains in metres. A valid cached route can refresh after 250 ms following a displacement of 60 metres or more. Ordinary movement retains the 12 metre / 500 ms thresholds. Failed searches retain the previous backoff. This is a cache change and does not replace GTA's road solver.

## Validation

Use Build-Linux.sh, Test-ASI-Linux.sh and Go tests with Chromium. MENUFORGE_STOCK_LAYOUT=1 covers six synthetic settings pages. Set MENUFORGE_EFFECTS_INTEGRATION=1 and MENUFORGE_SPRITE_FIXTURES to a fresh directory for Go tests, then pass the fixture directory to the native tests. See SMOKE_TEST.md before declaring gameplay verified.
