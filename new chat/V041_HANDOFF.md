# MenuForge v0.41

Close GTA and the editor. Back up the workspace and INI, then extract Update over the current installation or Full into a clean installation. Replace both binaries together. Export edits before playing. The private Development archive includes the HD starter images omitted from public source.

## Style part of a label

On an eligible page use Edit layers → + Live label. Select a complete word or token, then use Accent or Bold. An empty selection inserts a directive for the following text. Reset returns to the normal tint and weight. An example is shown below.

```text
HP {accent}{bold}{health}%{reset}
Time {clock}
```

The two effects combine and persist across lines until reset. Each directive counts once against 64 symbols. Use {{ for a literal opening brace. All lines share one alignment and fitted size. The ASI strengthens glyphs with a slightly offset second quad using the existing sprite texture. The browser approximates this with a shadow. This is a limited formatting language with no arbitrary HTML, font switching or script evaluation.

## Navigate custom buttons

1. On Main Menu (34) place two front panels clear of the native rows. Assign different native Click actions. Keep Play while set to Always for stable focus targets.
2. Set Focus order to 1 and 2. Choose the accent tint for the focus underline. Select a matching slot in the editor to preview the underline.
3. Up and Down use the existing native direction events for keyboard and controller. The numbered targets come first. Ties follow native slot number, then remaining enabled slots follow native order. Navigation wraps. Duplicate aliases share the native slot, with the lowest visible order winning. Confirm and Back remain native. A matching mouse press and release remains required for pointer activation.
4. Native order is the default. Picking Native removes a layer's priority. When no eligible numbered button is visible, direction events pass through as before. A focus-only button uses the existing artwork without allocating a glyph sheet. Aliases represent existing slots, so they do not create independent commands or support arbitrary controls.

## Import and routes

Reimport a separate workspace to try Stats (00). The left list now uses the native starting anchor with estimated 30-unit spacing. Back uses its own native Y. The existing right detail panel is preserved. Previously edited themes are left alone.

The pause road line now uses the same bounded projection as the driving radar, skipping early segments already travelled. The route cache and solver cadence are unchanged. The projection considers at most six early segments, preserving the original path when the player is too far away. Direct distance display remains independent.

## Validation

See V040_HANDOFF.md for local test commands and SMOKE_TEST.md for gameplay checks. The exported MFQ7 fixture exercises styles and ordered controls. Native tests simulate direction events. Neither physical controller input nor Windows rendering was verified in GTA.
