# MenuForge v0.33 local candidate

Apply the source patch over v0.32. Keep private artwork, builds, disassembly and external mods out of GitHub. Close the editor and game, back up the entire install and replace both binaries together. Existing workspaces retain their INI and themes. Re-export after editing. Use a separate fresh workspace for the revised Nightshift design and preset accents.

## Visual study
Static inspection of the supplied TrueMenuSA ASI identified compact and expanded map prompts, zoom, district, player position, waypoint and separate direct and road distance labels. These are design references only. No execution or exact placement inference. No external code or assets included.

In page 05 map configuration, drag and wheel to explore, click a sample target and recenter. Preview positions are temporary. Configure fullscreen, artwork, tint, information and solid or dashed guide styling. X shows projected world width relative to visible width. D is straight-line metres. The legend takes precedence. The bounded route and readout mesh shares a draw batch. No path search or waypoint write occurs. Stock import adds language choice and searchable texture assignment for map and radar.

## Compatibility research on GitHub

- [GPS Redux](https://github.com/juicermv/GTA-GPS-Redux/blob/3facf2a926c7666cbdf6f4e5f6ff0f967666cc6a/src/GPS.cpp) uses DoPathSearch and the radar overlay event. MenuForge leaves road search to that provider. Detection by loaded filename (SA.GPS.REDUX.asi, GPS.asi or GPSLine.asi) suppresses the direct line. Renamed providers can require manually disabling the guide.
- [plugin-sdk](https://github.com/DK22Pac/plugin-sdk/blob/master/shared/Events.h) uses 5759E4 for the map overlay. If already modified or a known GPS module is present on install, use the alternate terrain join. Set SharedRadarOverlay=1 under [MenuForge] before launch for a provider loading later. Gang overlay visibility then belongs to the external/native pass. A changed alternate signature can prevent terrain replacement.
- [FusionFix MenuMap](https://github.com/ThirteenAG/WidescreenFixesPack/blob/1963310483b1a95ed601186be80c293c502c25b9/source/GTASA.FusionFix/MenuMap.ixx) can change scale and frame calls. MenuForge checks these signatures at install and map entry and yields the page if changed. Force NativeMap=1 for other projection replacements. These checks cannot detect every patch or guarantee coexistence.

## Evidence
Local cross-builds, sanitizer and mock-device tests, browser editing, export and lossless fixture comparison are synthetic. See SMOKE_TEST.md for outstanding Windows, gameplay and driver checks. No GitHub Actions.
