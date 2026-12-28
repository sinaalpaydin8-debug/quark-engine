## UPDATE [0.0.3]

### OPTIMIZATIONS

- Reduced repeated checks of nearby covers.
- Optimized checks of cover occupancy and danger zones.
- Reduced repeated distance and position calculations in combat AI logic.
- Increased `scheduler_batch_size` from 128 to 512.
- Increased the main-thread scheduler queue reserve from 512 to 4096.
- The class predictor has been switched to a more stable `EWMA`, so that single spikes have less effect on the forecast for the whole section.
- Reduced the accumulation of `pending/due` scheduled objects during mass NPC activity.
- Removed repeated material calculation for dynamic opaque shadow casters.
- Removed repeated lookups of the material constant when drawing NPCs and other dynamic objects in opaque shadows.
- Removed an unnecessary world matrix setup before drawing shadows.
- Removed unnecessary preparation of an intermediate matrix before drawing NPC parts attached to a single bone, in the main and shadow passes.
- Removed unnecessary drawing of objects from the large deletion queue in main geometry, local and sun shadows.
- A snapshot of a regular batch of objects being deleted is now stored on the stack without additional memory allocation.

### FIXES

- Fixed a `pure virtual function call` crash in `seqRender` when a UI ComboBox is destroyed between Update and Render.
- Fixed an `integer divide by zero` crash in the skeletal animation calculation for a motion with zero sampled keys.
- Fixed the cause of a large number of false `predicted_heavy` and the related scheduler deferrals.
- Objects marked for deletion are no longer kept in the main and shadow render passes until batch deletion completes.
- Fixed the use of a stale pointer to the deletion queue when objects are added from callbacks.
- New deletion requests are no longer lost after processing of the current batch finishes.
- Fixed a race in the registration and removal of scheduled objects that could lead to accessing an already deleted object.
- Fixed a DX11 crash when launching light source visibility checks.
- Fixed the handling of stale GPU queries after a renderer reset.
- Fixed a race when cancelling light source visibility checks from worker threads.
- Fixed the release of GPU queries of shadow objects when a light source is changed or removed.
- Eliminated a repeated firing distance calculation within a single check.
- Fixed and optimized the use of the cache for checking objects on an NPC's path.