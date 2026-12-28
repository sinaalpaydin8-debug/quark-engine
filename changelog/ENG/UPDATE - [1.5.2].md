## UPDATE [1.5.2]

### NEW

- Updated the visuals and other little things in QUARK-PANEL (VER 0.2)
- Added a new MODS-INFO section to QUARK-PANEL. It shows what % of CPU the scripts of each mod from MO2 eat up and how much garbage they create in Lua, down to individual scripts and functions. There is a search by mod name, the section does not affect FPS (**yes, there is no longer any need to use Tracy to track down which mod is loading Lua and the CPU %**)
- Improved the 'THREADS' section in QUARK-PANEL. With the 'Detailed information' checkbox you can now see what exactly is loading a particular thread, with detailed information
- Improved the engine's ON low latency mode. With a set FPS limit, it reduces MS with G-SYNC and VSync almost like NVIDIA Reflex, but without lowering FPS. (According to tests: G‑SYNC, 60 frame cap == **18.61 → 5.53 ms**, VSync, 60 frame cap == **21.41 → 8.74** ms, GPU-BOUND without a frame cap == **no changes**)
- Made small improvements to the upscalers (DLSS and FSR)
- Added the ability to manually resize QUARK-PANEL and expand it to full screen

### FIXES

- Fixed crashes when drawing weapons in hands and sun shadows
- Fixed crashes when loading models while shaders are being unloaded
- Fixed a severe FPS drop after a long play session
- Fixed 'Beer from the creator' crashes and crashes in NPC inventory (best_weapon) after items are removed
- Fixed a hang of several seconds when exiting the game after a long play session
- A weapon with a non-existent upgrade from a mod no longer causes a crash, the log says which upgrade is lost
- Ported some fixes from [xray-monolith 2026.11.21](https://github.com/themrdemonized/xray-monolith/releases/tag/2026.11.21)
- Other fixes for bugs I noticed myself

### OPTIMIZATION

- Distant sun shadows are updated once every two frames
- The search for static objects for sun shadows has been moved to a worker (added the MT item 'Sun shadow statics' to QUARK-PANEL)
- Added precise culling of invisible distant grass