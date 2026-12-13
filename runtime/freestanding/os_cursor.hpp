#pragma once
// Window cursor policy has no dependency on ShowCursor's process/thread count.
// Only suppress the client cursor for a foreground, successfully replaced menu.
inline bool suppressSystemCursor(bool enabled,bool closingHook,bool custom,bool active,bool foreground,bool client){return enabled&&closingHook&&custom&&active&&foreground&&client;}
