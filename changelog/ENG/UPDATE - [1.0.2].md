## UPDATE [1.0.2]

### FIXES

- fixed a crash when an item pickup animation started right after the eating animation (FDDA).
- fixed a crash when the engine called net_Destroy for a half-created object (for example when a monster failed to spawn)
- fixed visual bugs with thermal sights
- fixed items disappearing from the player's inventory
- fixed NPC pathfinding, there were cases when they could not enter a building and blocked each other
- the trouble with hand shadow display is still present

### MISC

- added support for [JitProfiler](https://www.moddb.com/mods/stalker-anomaly/addons/jitprofiler) (requires installation in MO2)
- Added LuaJIT profilers: `jit.profile` for analyzing CPU load (adaptation from LuaJIT 2.1 by damiansirbu) and `jit.allocprof` for analyzing memory allocations (developed by damiansirbu).\
  Ported and adapted from Xray-Monolith, PR #641:\
  https://github.com/themrdemonized/xray-monolith/pull/641
- Ported reliability and sampling improvements for `jit.profile` / `jit.allocprof`, as well as `jit.util.gcstat` for Lua garbage collector statistics (author: damiansirbu).\
  Ported and adapted from Xray-Monolith, PR #670:\
  https://github.com/themrdemonized/xray-monolith/pull/670