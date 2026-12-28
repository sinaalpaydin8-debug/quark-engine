## UPDATE [1.5.1]

### NEW

- Added QUARK-PANEL, opened with the `quark_panel` command in the console (does not affect performance or latency), lets you configure engine features and track many important metrics
- Added NVIDIA DLSS (DLSS 4.5, DLSS 4 and DLSS 3) and AMD FSR 3.1 (located in QUARK-PANEL). AUTO mode picks the suitable model based on the graphics card generation
- If you have an RTX 2000-3000 GPU - I recommend DLSS 4 with the Quality preset (I have an RTX 3060 Ti and according to my tests this is the best FPS to Quality ratio). (DLSS 4.5 takes a heavy toll on performance, use it only on RTX 4000-5000)
- Updated the error logger to version 2.2 (logs failures in more detail and more precisely)

### FIXES

- Fixed crashes related to butchering mutant corpses
- Other fixes for bugs I noticed myself

### OPTIMIZATION

- Grass is now processed on several workers (up to 4), grass visibility and the data for drawing it are computed in parallel
- The end of the frame (rays under NPC feet, shooting checks) runs on several workers (up to 4)
- After teleporting and loading a save, grass around the player appears without frame drops
- Buildings, rocks and trees are selected for drawing on workers
- The transparent render pass no longer re-traverses all the static geometry that has no transparent objects
- Highlighting of items that can be picked up now checks only a couple of meters around the player, not the whole field of view every frame