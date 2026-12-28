## UPDATE [1.5.4]

### NEW

- Added QUARK MEMORY MANAGEMENT [BETA] - automatic resource management, release of unused data during gameplay and cleanup of other garbage during transitions between locations.
  > The engine tracks the use of game resources, takes the amount of free RAM into account and automatically adjusts the intensity of the cleanup. When changing location, QMM takes into account which models may be needed on the next location and releases the unclaimed resources of the previous one. During gameplay it gradually clears the cache of long-unused sounds, weather textures and other resources.\
  > The longer you play, the more often you move between locations and the more varied resources your modpack contains, the greater the potential RAM savings (keep in mind that frequently used data cannot be cleared, and if it is cleared anyway, this can lead to performance regression, freezes or crashes). In tests on vanilla GAMMA 0.9.5.1, after transitions between locations RAM usage dropped by ~32.6% compared to QMM disabled. The feature is enabled by default, and it can be disabled in the QUARK-PANEL settings.
- Added QUARK LUA OPTIMIZER [BETA] - the engine automatically speeds up the execution of scripts and mods, reducing the number of unnecessary calculations and accesses to game objects.
  > When searching for objects in the game world, for example when recalculating anomalies, picking NPCs for tasks or cleaning up temporary items, the engine skips empty IDs and filters out obviously unsuitable objects in advance. Scripts that often request the properties and state of game objects have also been sped up. The engine takes changes made by mods into account and automatically returns to standard processing where the speedup could affect script logic (so as not to fuck something up). In tests on vanilla GAMMA 0.9.5.1, full anomaly recalculation took 43–49% less time, and cleanup of temporary items 78–81% less, than with Anti Lag enabled. The feature is enabled by default, and it can be disabled in the QUARK-PANEL settings.
- Updated the engine's Lua API and gamedata files to support some mods in accordance with [xray-monolith 2026.11.27](https://github.com/themrdemonized/xray-monolith/releases/tag/2026.11.27)
- Added support for GAMMA 0.9.5.1 [Disable the Anti Lag mod in MO2, this is necessary for the engine to work correctly]

### FIXES

- Fixed a thread race when updating 3D interface textures in the HUD
- Fixed a crash when loading modded configs with long lines
- Fixed a crash when switching audio output devices in Windows
- Fixed crashes when using AMD FSR 3.1
- Fixed memory handling errors when updating shader data, which could lead to memory corruption and crashes while drawing game objects
- Fixed a game hang when restarting the renderer from scripts running in background threads
- Several other minor fixes

### OPTIMIZATION

- Optimized AMD FSR 3.1, reduced the load on the video driver
- Several other minor improvements