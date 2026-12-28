## UPDATE [1.5.0]

### NEW

- added support for NVIDIA Reflex (I recommend enabling it when GPU-BOUND). While the console is open, the latency in MS is shown at the very top, from the start of frame simulation on the CPU to the end of its rendering on the GPU (the mouse and monitor are not counted in the latency).\
  Enter in the console (the value is saved across restarts):
  - `r__low_latency off` (mode disabled, default)
  - `r__low_latency on` (**recommended**: a 1-frame queue and a pause before reading input. Latency is significantly lower (the mouse feels snappier) with no FPS loss, works on NVIDIA & AMD)
  - `r__low_latency reflex` (real NVIDIA Reflex with an even greater latency reduction compared to `on`, but a small FPS drop is possible)
  - `r__low_latency reflex_boost` (Reflex + maximum GPU clocks)

### FIXES

- fixed crashes related to searching NPC corpses and using weapons taken from them
- [fixed](https://discord.com/channels/1537766034713350154/1538152835642949692/1565787477711528129) the display of the weapon shadow in the player's hands
- fixed freezes when NPCs see an item with incorrect physics, for example one that has fallen under the location
- fixed a game hang that could occur when a shader was compiled during gameplay
- fixed detected data races and memory leaks
- several other fixes

### OPTIMIZATION

- NPC and A-Life logic now runs on a separate thread in parallel with rendering
- Player scripts (actor updates from mods) now run in parallel with rendering
- The bulk of Lua garbage collection and NPC hearing events have been moved to a worker
- NPC ray checks, foot placement (IK) and processing of items on NPCs have been moved to a worker
- Hit marks on NPC bodies (holes, blood) are computed on workers
- Distant and invisible NPCs are updated less often
- Reduced overhead in firefights between NPCs
- Freezes during NPC spawns are almost eliminated
- Fixed freezes during sharp camera movement (for example when teleporting around the location)
- Sped up save loading and transitions between locations (that is, it loads faster than before)
- Reduced the load from Lua in combat (scripts are called less often for repeated sounds, already noticed targets and enemy checks)
- Lua garbage collection runs less often and takes less time
- Reduced VRAM usage