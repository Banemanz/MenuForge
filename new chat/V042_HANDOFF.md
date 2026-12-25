# MenuForge v0.42 release candidate

Back up your ASI and workspace with GTA and the editor closed. Install Update over an existing MenuForge folder, or Full into a clean installation. Keep only one ASI. Re-export after changing the theme. Older versions cannot read the new focus or styling values.

## Driving on the original radar

On a clean installation, set a waypoint outside and drive a car. The pause map and driving radar share the same native vehicle path and rerouting cache. The driving overlay now works independently of ExperimentalMapWidget. No radar replacement is required.

In menuforge/menuforge.ini use RoadRouting=1 and SharedRadarOverlay=0 on stock GTA. DrivingGPS=1 follows the page 05 GPS checkbox. DrivingGPS=2 also requests the driving line for older themes without pause GPS. DrivingGPS=0 turns it off. Explicit driving-line hiding and zero opacity win in both enabled modes. F9, interiors, no vehicle, no valid waypoint, conflicting providers and incompatible native signatures can all suppress the line. No road result means no line.

Check menuforge/MenuForge.log for hook 0x005869bf and radar GPS state messages. State 1 means a provider or transform conflict, 2 a theme veto, 3 a rejected waypoint or player, 4 no road path, 5 no visible geometry, 6 a successful draw call, 7 a draw failure. State 6 alone cannot establish visibility after other mods draw.

## Button navigation and text

In the artwork inspector set Click action on two or more buttons for distinct native rows. Choose Spatial in Focus order on each. Arrow keys and controller directions use the animated centers, preferring aligned neighbors. Aliases share selection and the topmost alias provides the origin. Left and right are reserved for value edits on controls. Up and down can return to numbered or native navigation at edges. Confirm and Back remain native.

Select part of a template and click Italic or Dim. Example: {italic}{accent}CJ{reset}  {dim}HP{reset} {bold}{health}%. Dim uses 60% RGB. Reset clears every style. The editor uses browser italic and the ASI shears the existing atlas glyphs without another texture.

## Stock import

Options uses the page 33 table anchors and keeps the extension row clear of Back. Stock imports enable a gold road line. Existing saved themes keep their choices. Stock spacing, font metrics and runtime strings still require comparison with a real installation.

## Release gate

Run SMOKE_TEST.md in Hoodlum GTA before publication. The local tests use synthetic native memory, mock rendering, Chromium and compiled workspaces. They do not exercise a physical controller, the actual GTA pathfinder, or a Windows display driver.
