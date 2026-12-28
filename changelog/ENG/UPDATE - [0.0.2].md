## UPDATE [0.0.2]

### OPTIMIZATIONS

- Optimized the visibility of dynamic objects.
- Optimized sun shadow cascades and the preparation of shadows from dynamic light sources.
- Optimized object deletion.
- Optimized mass object spawning and reduced the number of possible freezes, most noticeable when spawning many NPCs.
- Optimized NPC memory processing, enemy search and group AI checks.
- Optimized the use of already calculated data: some results are reused by the engine.
- Optimized sound occlusion calculations.
- Optimized the launch and buffering of multiple sounds.
- Reduced the number of unnecessary repeated checks and object searches.
- Slightly reduced the render load with a large number of NPCs and mutants in the camera direction.
- Partially removed duplicated and repeated work with stalker and mutant NPC / AI that was adding overhead to the main thread.
- Other minor optimizations of memory and cache handling.
- Added an adaptive caching system to reduce freezes. **[TESTED]**
  | RAM amount | Mode |
  | :--- | :--- |
  | **32+ GB** | The engine uses memory more actively. Sounds, models and some resources are prepared in advance and stay in the cache longer. |
  | **16 GB** | Balanced mode: caches are increased moderately. |
  | **8 GB** | Economy mode. On GAMMA freezes are possible due to the large volume of mods and scripts. |
- Parallelized the preparation of NPC vision

### FIXES

- Fixed game restoration after losing focus: with repeated Alt + Tab the image could freeze, although the sound continued
- Fixed an engine crash when unloading levels without grass detailing
- Fixed some freezes on NPC death
- Fixed numerous crashes found during testing
- Fixed the rendering of local light sources