# For AI HTML — redesigning a Hudimizer workspace

Read **WORKFLOW.md** first for the current v0.24 authoring workflow, reusable widgets, map effects, and tested limits. Read MODEL.md for model field details, then inspect the user's actual theme.json and relevant numbered HTML/native.json previews. Preserve all native identities and every existing page/entry key.

Return a separate edited theme JSON, not changed compiled files. Open the original workspace in the matching editor, import the new JSON, preview it, and Save workspace (Ctrl+S) or Export workspace into an empty parent. Close GTA before saving; save retains a sibling backup. F9 switches between custom and original presentation. Never replace original GTA assets or forge generated hashes.

Suggested prompt: "Read For AI HTML/README.md, WORKFLOW.md and MODEL.md. Restyle my existing theme without changing native actions or unrelated pages. Return an importable JSON copy and list which pages and game interactions need testing. Identify unsupported effects instead of silently dropping them."
