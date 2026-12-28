## UPDATE [1.5.3]

### NEW

- Added QUARK-PANEL to ImGui
- Added the ability to bind opening QUARK-PANEL through ImGui to the desired key or key combination
- Added Geometry Overdraw to ImGui

### FIXES

- Fixed a crash when a trader's assortment is updated if an item has no class specified
- Fixed a crash when equipping a modified weapon if its model is missing the shell ejection point
- Fixed a crash when picking up a weapon again after removing the scope in hands
- Eliminated a data race that could cause a crash when changing a model's texture or shader during rendering
- Fixed errors in reading text animations, console commands and filters
- Fixed errors in handling 64-bit addresses and in third-party libraries
- Fixed a thread race when updating NPCs, which could cause a crash during simultaneous execution of Lua scripts
- Fixed a rare crash related to NPC memory in mutants
- Fixed a crash on collision with a static object after removing a neighboring physics object
- Fixed a crash when leaving a location or loading another save if the owner's list still had an entry for an object that had already changed owner or been removed
- Fixed excessive culling of distant vegetation
- Fixed some shortcomings in the engine's error logger and updated it to version 2.4
- Ported some fixes from [xray-monolith 2026.11.27](https://github.com/themrdemonized/xray-monolith/releases/tag/2026.11.27)