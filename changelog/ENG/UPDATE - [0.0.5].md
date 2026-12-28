## UPDATE [0.0.5]

### OPTIMIZATION

- Optimized object search in NPC memory using a shared group cache.
- Reduced repeated full checks for objects missing from NPC memory.
- Removed the full clearing of the shared cache when a single memory entry is replaced.
- Reduced repeated preparation of memory data within an NPC group.
- Reduced repeated calls and CPU overhead when processing Lua GC objects.
- Optimized batch processing of Lua GC objects with execution time control.
- Parallelized the sorting of large graphs of main geometry and shadows.
- Removed unnecessary calculations of previous matrices of skeletal objects in passes where shaders do not use them.
- Small groups are processed sequentially (when the worker thread pool is busy, no extra tasks and waits are created).
- Optimized the passing of positions and other vectors from C++ to Lua.
- Reduced luabind overhead when processing NPC sound events and position requests.
- Reworked the sound cache (memory is allocated as it is used, without pre-filling the whole cache at startup).
- Limited the amount of optional prewarming of models, animations and textures.
- Limited the additional retention of prewarmed interface textures.
- Improved the release of unused models and animation data when unloading locations.
- Optimized the loading of 24-bit DDS textures (eliminated redundant intermediate pixel conversions and zeroing of the temporary buffer).
- Sped up the loading of patrol paths when loading saves and transitioning between locations, including by eliminating repeated data moves while building the path registry.
- Sped up the processing of Lua string patterns when parsing XML.
- Eliminated redundant texture creation and copy operations on first display.
- Added early asynchronous preparation of resources for the PDA and selected HUD items before their first display, respecting the overall prewarm limit.
- Prepared HUD data is kept after location loading completes until it is used or unloaded.
- Optimized CPU preparation of grass in the main and shadow passes (reduced repeated classification and repacking of unchanged data between frames and render passes).
- The prepared grass cache is limited in memory and in the amount of new work per frame.
- Optimized requests for HUD materials of NPC items (removed unnecessary loading of animations and GPU resources for supported models).
- Optimized the processing of NPC sound events (eliminated repeated lookups of Lua constants).
- Reduced repeated object type checks in AI and game queries, including eliminating a redundant check when determining an object's relevance to NPC vision.
- Optimized the writing of matrices and vectors in the DX11 renderer.
- Sped up resource indexing at engine startup and save loading.
- The startup metadata cache is limited in memory and is freed before initialization completes.
- Reduced repeated checks of ready shader packets when building the DSGraph.
- Optimized large and ordered DSGraph queues while preserving draw order.
- Removed repeated matrix calculations when preparing sun cascades.
- The search for the main sun shadow sector has been moved to the level loading stage.
- Removed the repeated clearing of sun shadow working data.
- Reduced unnecessary memory writes when render containers are expanded.
- The prewarmed texture cache now takes into account the available VRAM budget and the estimated amount of video memory occupied by GPU textures.
- Added selective release of long-unused textures that are retained only by the cache.
- When VRAM is running low, optional texture preparation is paused (necessary loads are kept).
- Removed full repeated traversals of Lua globals when searching for engine callbacks.
- Sped up callback checks when items are removed from the inventory of dead NPCs.

### FIXES

- Fixed empty repeated Lua GC passes after the atomic phase that were consuming the frame budget.
- Fixed waiting for worker tasks that could delay the main thread unnecessarily.
- Fixed unused base models from auto-prewarming being retained.
- Fixed sound cache initialization with large memory limits.
- Fixed the order in which background resource preparation finishes before the renderer is reset and destroyed.
- Fixed the loss of early HUD requests when the background model queue is full: slots in the preparation queue are reserved for selected items.
- Fixed the handling of a repeated request after background resource preparation fails.
- Fixed a native crash in game_object:name() when processing hits.
- Removed the retention of sun shadow working buffers after a level is unloaded.
- Eliminated COM reference leaks to GPU resources in post-processing and MSAA resolve passes.
- Fixed the release of a temporary COM reference to the 3D scope depth buffer.
- Fixed a COM reference leak to the source GPU resource when exporting screenshots.
- Protected the acquisition and release of textures during simultaneous worker thread requests and cache clearing.
- Added input bounds checks when unpacking damaged or incomplete compressed data, including saves.
- Reworked the engine's error logger to version v2.0.
- Lots of other minor memory leak fixes.

### PORTED AND ADAPTED FIXES

- Fixed memory corruption when entering text through Lua ImGui.\
  Ported from Xray-Monolith, PR #694:\
  https://github.com/themrdemonized/xray-monolith/pull/694
- Fixed a buffer overrun in ImGui text fields with a hint.\
  Ported from Dear ImGui, commit 5dd8408:\
  https://github.com/ocornut/imgui/commit/5dd8408
- Fixed crashes when there is no suitable overload of Lua functions and methods.\
  The protective part of the fix ported from Xray-Monolith, PR #674:\
  https://github.com/themrdemonized/xray-monolith/pull/674
- Fixed the release of script HUD animation models.\
  Ported and adapted from Xray-Monolith, PR #726:\
  https://github.com/themrdemonized/xray-monolith/pull/726
- Fixed an error when detaching launched rockets.\
  Ported from Xray-Monolith, PR #713:\
  https://github.com/themrdemonized/xray-monolith/pull/713
- Fixed an erroneous result of the chimera and lurker relocation point search when there is no suitable point.\
  Ported from Xray-Monolith, PR #710:\
  https://github.com/themrdemonized/xray-monolith/pull/710
- Fixed the misfire being reset when NPCs reload automatic shotguns.\
  Ported from Xray-Monolith, PR #717:\
  https://github.com/themrdemonized/xray-monolith/pull/717