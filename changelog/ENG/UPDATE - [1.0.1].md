## UPDATE [1.0.1]

### FIXES

- Fixed a crash shortly after loading a save near artifacts
- Fixed a crash near bloodsuckers and other mutants when the game runs out of video memory
- Fixed a crash when loading a save near a campfire (the root of the problem still remains in the GAMMA Cooking Overhaul mod, and the changes remain only on the engine side)
- Fixed crashes when an NPC leaves the combat state
- Fixed a crash in combat with zombified stalkers (scripts that mistakenly pass an empty value instead of a position or another object no longer crash the game)
- Fixed crashes in the Zone life simulation (A-Life) when an NPC, monster or squad disappears
- Fixed a crash at the end of animations with a camera effect (if you drank Anabiotic during an emission, a crash sometimes occurred)
- Fixed full-screen "hieroglyphs" while loading a save (with the RTSS/MSI Afterburner overlay enabled, its font was drawn instead of the loading background)

### OPTIMIZATION

- The texture prewarm cache has been increased from 256 to 512 MB (half for UI, half for models). If there is not enough video memory, the cache shrinks and is freed.
- Sped up script callbacks (gamedata -> axr_main.script), the list of subscribers is no longer re-sorted on every call, but taken from a cache.
- Sped up processing of XML files in DXML (gamedata -> dxml_core.script). XML files are no longer parsed and reassembled in Lua if no mod changes them. On synthetic tests on 142 real XML files from GAMMA (was: 681 ms -> now: 2 ms)
- Sped up the scope check on weapons (gamedata -> aaaa_script_fixes_mp.script). (was: up to 62 µs -> Now: up to 3.3 µs)
- Sped up the IsWeapon and IsLauncher checks (gamedata -> _g_patches.script). For items that are not weapons, there is one engine call fewer and no memory allocation on each call.
- Reduced the load from monsters traversing anomalies, which runs every frame (gamedata -> aaaa_script_fixes_mp.script). On a test with 60 anomalies and 30 monsters (was: 164 -> now: 110 engine calls per frame)

### PORTED AND ADAPTED FIXES

- Fixed memory corruption and graphical artifacts when a shader declares an engine constant as a single number (weapon blur in Screen Space Shaders).\
  Part of the fix ported from Xray-Monolith, PR #736:\
  https://github.com/themrdemonized/xray-monolith/pull/736
- Fixed the lightning flash accumulating in the sky color while the game is paused.\
  Ported from Xray-Monolith, PR #733:\
  https://github.com/themrdemonized/xray-monolith/pull/733
- Fixed the texture color of an interface element being reset when its color animation is removed.\
  Ported from Xray-Monolith, PR #682:\
  https://github.com/themrdemonized/xray-monolith/pull/682
- Fixed small changes in the range of a scripted light source being ignored.\
  Part of the fix ported from Xray-Monolith, PR #674:\
  https://github.com/themrdemonized/xray-monolith/pull/674
- A weapon dropped by an NPC no longer flies off in the direction of the player's view (fixed a crash when the actor is absent).\
  Ported and adapted from Xray-Monolith, commit 6eefc64:\
  https://github.com/themrdemonized/xray-monolith/commit/6eefc64
- Added Tracy 0.14.1 (https://github.com/wolfpld/tracy) for profiling the engine and more