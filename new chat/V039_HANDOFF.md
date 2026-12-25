# MenuForge v0.39

Close the editor and GTA. Back up your workspace and INI. Extract Update over an existing installation or use Full for a clean installation. Keep the binaries together and export after editing. Only the private Development archive contains the exact HD starter PNGs.

## Create a live label

On an animation-enabled page choose Edit layers → + Live label. Change the text, insert tokens at the caret and try the simulated value slider before Preview widgets. For example, set Bind to Player health and use `CJ • {value}%   {clock}`. A source value of 42 and a time of 10:05 display as **CJ • 42%   10:05**. The inspector shows an example. The game reads live values. Click action remains optional.

| Token | Meaning |
|---|---|
| {value} | Bound percentage from 0 to 100, without the percent sign |
| {health}, {armour} | Player-zero HUD ratios in percent |
| {clock} | 24-hour game time or --:-- when invalid |
| {slot}, {page} | Selected zero-based native slot or dash, and two-digit page ID |
| {seconds} | Elapsed page seconds |
| {waypoint} | 1 when the binding sees a candidate waypoint handle, otherwise 0. This does not guarantee a route. |

Use {{ for a literal opening brace. Limit each single line to 64 symbols, counting each token once. A page can include 128 different non-ASCII code points beyond printable ASCII. Coverage depends on the export machine's fonts. Complex shaping, bidirectional layout and multiline templates are unsupported. Text is white, centered, and fitted to the visible animated tile. Use a dark panel. A nonempty template supersedes numeric responses 8 and 9. Crop and activation effects still apply. No HTML or script evaluation.

## Actions and navigation

Click action also lists eligible settings such as subtitles, radar and HUD modes, frame limiter and input toggles where the native page offers them. The ASI sends the original selection and Enter through the existing bridge. The game decides what Enter does, so settings requiring arrows may still need native controls. No automatic save, delete, quit, resolution changes or slider dispatch. The original slot has hit priority over aliases. Keyboard/controller focus stays native.

## Stock import and GPS

Fresh stock imports apply explicit native anchors on Audio (03), Display (04) and Advanced Display (27), with estimated 30-unit intervals for implicit positions. New radio strips start at 67 percent to leave space for Back. Reimport into a separate workspace to compare without changing an existing theme. The pause route distance subtracts the travelled portion near the start of a cached path using the same bounded projection as the driving overlay. No extra solver calls. This is distance along the available path, not an arrival estimate.

## Validation

Run Build-Linux.sh, then desktop Go tests with MENUFORGE_EFFECTS_INTEGRATION=1 and MENUFORGE_SPRITE_FIXTURES set to an empty directory. Pass that directory to Test-ASI-Linux.sh to exercise Go-generated MFQ5 data. MENUFORGE_STOCK_LAYOUT=1 enables synthetic import layout export. Chromium tests use the Linux editor. See SMOKE_TEST.md for Windows and in-game verification still required.
