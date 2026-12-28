## UPDATE [0.0.6]

### FIXES

- Fixed the release of the ray check lock on exceptions.
- Fixed a COM reference leak in HDAO that retained render targets and the depth buffer after their owners were released.
- Fixed a sound object leak when the trader animation manager is reset and destroyed.
- Fixed an artifact status string leak in the item info window. Added safe release on incomplete XML initialization.
- Fixed preloaded textures being retained without an owner.
- Fixed a GPU resource leak on shutdown in the old DXGI mode.
- Fixed restoring of MSAA and UAV render targets after reset.
- Fixed the release of resources before the swap chain is recreated.
- Refined the repeated cleanup of the 3D Fluid renderer.
- Fixed memory counter overflow and the accounting of render target sizes.
- Fixed memory leaks when script callbacks are added repeatedly.
- Fixed removal of callbacks by method names and between Lua coroutines.
- Fixed the release of C++ objects when a Lua finalizer errors.
- Fixed the lifetime of strings and windows of script attachments.
- Fixed removal of callbacks during their execution.
- Fixed an engine crash when saving during a transition between levels
- Fixed a crash on game shutdown in the `CRender` renderer destructor
- Fixed some crashes when loading saves
- other minor fixes