## UPDATE [1.0]

### FIXES

- Fixed detected crashes when loading saves and changing the screen resolution
- Fixed crashes when opening the sound settings (+ gamedata has been updated, replace it with the latest one from the archive)
- Fixed an FPS drop in the PDA when tracking a task with a target marker
- Fixed the 'One life' mode, after death all corresponding saves are now deleted
- Fixed and improved the engine's error logger to version 2.1 (added a feature for the lazy: if the game crashes, the engine's ERROR folder with the needed files opens automatically)
- Other crash and bug fixes

### OPTIMIZATION

- NPC skeletons have been moved to multithreading and overhead reduced (according to tests, 90%+ of the heavy work is already done on workers)
- Made optimizations related to Lua and rendering
- Improved the shadow cache of static objects (walls, lamps, etc.)
- Slightly reduced the freeze when taking tasks from NPCs
- Several other minor optimizations

### QUARK-SCHEDULER ADDED TO THE ENGINE

Especially useful for hybrid CPUs (Intel P & E CORE and Multi-CCD Ryzen), given that this is a THREAD-BOUND engine.

orchestration_threads on is enabled by default, but it can be disabled by entering orchestration_threads off in the console. (entering it once is enough to keep it permanently)

**How it works:**
> Regular CPUs (Intel & Amd, SINGLE-CCD & SMT): the engine reads core rankings (CPPC on AMD / Turbo Boost Max 3.0 on Intel) and assigns the ideal-processor (a hint to the Windows scheduler) for the main-thread on the first logical processor of the best core. Other engine threads (workers, driver, sound) are not allowed onto this core, so engine threads do not split the SMT set and do not pollute the local cache. Once a second, outside the frame (that is, it does not affect the pipeline), the engine checks where the Windows scheduler actually keeps the main-thread and moves the reservation there. If core 'X' stays under load for 2 sec in a row (for example from heavy threads of other software), core 'X' is excluded for 30 sec, and the main-thread moves to another core. If CPPC is disabled on AMD and there is no Turbo Boost Max 3.0 on Intel (rankings cannot be read), the engine does not interfere with thread operation.\
> Intel with P/E-cores (Alder Lake and newer): the engine distinguishes P-cores from E-cores by core classes. The main-thread is allowed to run only on a P-core, and it also gets the ideal-processor on the first logical processor of the best P-core. Other engine threads (workers, driver, sound) run on all other cores, P and E, but do not start on the core where the main-thread is running, so the main-thread's HT sibling is not occupied by engine threads (+ a cache boost, as I wrote earlier). Once a second, outside the frame (does not affect the pipeline), the engine checks which P-core the Windows scheduler actually keeps the main-thread on and moves the reservation there. If P-core 'X' stays under load for 2 sec in a row (for example, from heavy threads of other software), core 'X' is excluded for 30 sec, and the main-thread moves to another P-core. If all P-cores are busy, the main-thread is temporarily allowed to run on an E-core.\
> AMD Dual-CCD (7900X/7950X/9950X and X3D): the engine picks the one CCD with the largest L3 (on X3D this is the V-Cache CCD), and with equal L3, the one with the best CPPC-ranked core. All engine threads (main-thread, workers, driver, sound) run only on this CCD, so there are no inter-CCD latencies between the main-thread and workers. Inside the CCD the logic is the same as on regular CPUs (ideal-processor for the main-thread on the best core of the CCD), other engine threads are not allowed onto this core. If CPPC is disabled, only the binding to the CCD remains.
- On any processor the main-thread is marked as High QoS, this disables its throttling by the Windows scheduler.