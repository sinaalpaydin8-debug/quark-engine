## UPDATE [0.0.1]

### OPTIMIZATIONS AND FIXES

- Cut out the DX8/DX9 code and support. Only DX11-AVX is supported
- LuaJIT updated from 2.0.4 to a newer branch of version 2.0
- Optimized GC / Lua operation
- Optimized lighting and shadows
- Reduced unnecessary overhead in the CPU pipeline that was negatively affecting performance
- Optimized the main thread and part of the multithreaded synchronization
- Optimized memory handling and allocations
- Sped up the loading of saves and levels
- Optimized mathematical and geometric calculations using AVX2 where it makes sense
- Optimized the NPC skeleton and animation system
- Fixed detected memory leaks and data races
- Numerous other minor optimizations and cleanup of outdated code