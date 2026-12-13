# For AI HTML — editing a Hudimizer theme

This directory is included in newly exported and saved workspaces. Start here if a user gives you their entire hudimizer folder and asks for a redesign. You do not need to reverse engineer GTA or edit the ASI for ordinary visual changes.

## Safe workflow
1. Read this guide and MODEL.md, then inspect theme.json, index.html and the relevant numbered page previews. Work from the user's actual theme, not a new default. Preserve all 44 page keys, each existing entry slot key, schema and native_sha256.
2. Copy theme.json to a separate file (for example frontend-theme-edited.json). Modify that copy. Never replace installed theme.json by itself: the compiled files would no longer match, and reopening the workspace may reject it.
3. In the matching desktop editor, first open the original workspace. Use the Import JSON control to load the modified copy. Preview the relevant pages and use Save workspace/Ctrl+S (or Export workspace to a new parent for a separate theme). Close GTA before saving. The editor recompiles HTML, CSS, TXD and native sidecars and keeps the previous generated files in a sibling backup. Do not manually forge hashes or copy only some of the output.
4. Test the new theme in the actual game, including keyboard/controller/mouse, navigation, Back, sliders, saves and dynamic values. F9 compares native/custom. If a page falls back, fix the layout instead of disabling safeguards.
5. Return the edited JSON and a short explanation of changes to the user. Never claim a theme is tested in GTA unless it really is.

## HTML vs runtime
Numbered folders contain generated HTML/CSS for offline visual inspection. They are NOT a live browser inside GTA. Directly editing these files will not change the ASI's textures and can make the workspace fail verification. Translate HTML mockups into supported model fields (position, color, type, images, layers, motion and widget boxes) before importing. New HTML/CSS features must be implemented in both editor preview and Go exporter, and native input must still follow native identity. No arbitrary scripts, remote CSS or executable code in themes.

## Prompt to give an AI
"Read For AI HTML/README.md and MODEL.md. Use my existing theme.json as canonical input. Restyle the requested pages without changing native page/slot identities. Return a separate importable JSON file, describe any unsupported visual effects, and tell me which pages to test. Do not touch the ASI or game assets."

Do not upload game executables or extracted proprietary game files to third-party services merely to redesign a theme. Use local, licensed art/fonts and omit private paths from shared output.
