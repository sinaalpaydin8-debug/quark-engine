<div align="center">

<br />

# NextRay Engine

### High-FPS Multithreaded DirectX 11 Engine for S.T.A.L.K.E.R. Anomaly 1.5.3

<br />

<p>
  <a href="https://github.com/CnRJay/NextRay-Engine/releases/latest">
    <img src="https://img.shields.io/github/v/release/CnRJay/NextRay-Engine?include_prereleases&style=for-the-badge&logo=github&color=2ea043&label=Latest%20Release" alt="Latest Release" />
  </a>
  <a href="https://github.com/CnRJay/NextRay-Engine/releases">
    <img src="https://img.shields.io/github/downloads/CnRJay/NextRay-Engine/total?style=for-the-badge&color=0969da&label=Downloads" alt="Downloads" />
  </a>
  <a href="https://github.com/CnRJay/NextRay-Engine/wiki">
    <img src="https://img.shields.io/badge/Wiki-Documentation-8957e5?style=for-the-badge&logo=readthedocs&logoColor=white" alt="NextRay Engine Wiki" />
  </a>
  <img src="https://img.shields.io/badge/DirectX%2011-x64-0078D4?style=for-the-badge" alt="DirectX 11 x64" />
  <a href="./License.txt">
    <img src="https://img.shields.io/badge/License-Non--Commercial-d73a49?style=for-the-badge" alt="License" />
  </a>
</p>

<p>
  <a href="https://github.com/CnRJay/NextRay-Engine/releases/latest"><b>Download</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="https://github.com/CnRJay/NextRay-Engine/wiki"><b>Wiki</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="#features"><b>Features</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="#coming-in-20"><b>Coming in 2.0</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="#benchmarks"><b>Benchmarks</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="#installation"><b>Install</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="#settings"><b>Settings</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="#faq"><b>FAQ</b></a>
  &nbsp;&nbsp;|&nbsp;&nbsp;
  <a href="./CHANGELOG.md"><b>Changelog</b></a>
</p>

<br />

Built for heavily modded Anomaly setups like **G.A.M.M.A.**<br />
Higher FPS, smoother combat, faster loading, DLSS and FSR, 3D volumetric fog, and True PIP scopes.<br />
Guides, settings, and modder docs are on the **[Wiki](https://github.com/CnRJay/NextRay-Engine/wiki)**.

<br />

</div>

---

## Features

Everything in this section is in the [latest release](https://github.com/CnRJay/NextRay-Engine/releases/latest).

### Performance
- **Dedicated render thread.** The game prepares the next frame while the current one is being drawn, for higher FPS and fewer drops.
- **Smoother firefights.** AI and sound work is spread out so big squad fights don't tank your framerate.
- **Faster loading.** Mod files, configs, and models load across multiple CPU cores.
- **Lower VRAM use.** Textures load only as sharp as they look on your screen, and uncompressed mod textures are compressed in the background for your next launch.
- **Uses your CPU properly.** AVX2, AMD X3D cache, and Intel P-cores are picked up automatically, and older 64-bit CPUs still work.

### Graphics
- **Upscaling and anti-aliasing.** NVIDIA DLSS 4.5 and DLAA, AMD FSR 3.1, or built-in TAA. Menus, HUD, and scopes stay at full resolution.
- **3D volumetric fog.** Sunbeams, flashlights, campfires, and weather all light up the fog.
- **Better lighting.** Ambient occlusion, contact shadows, reflections, bloom, auto-exposure, and an interior darkness slider are built in.
- **HDR10 output.** For HDR monitors, with its own settings menu.
- **Lower input lag.** Includes NVIDIA Reflex and a low latency mode.

### Scopes
- **True PIP scopes.** Only the lens is zoomed, and the world around it stays normal. Based on the work of TheLostInPlace.
- **See-through weapon.** Your gun fades out inside the scope as you zoom in, or you can hide it completely.
- **Hybrid optics.** Supports magnifiers, canted sights, and thermal scopes, with an in-game optic editor (`F11`).

### Big modpacks
- **64-bit Lua.** Removes the old 2 GB script memory limit that crashed large modpacks.
- **Over 1 million object IDs.** Up from 65,535, so long playthroughs don't run out.
- **Works with your mods.** G.A.M.M.A., MO2, DLTX, DXML, 3DSS, Screen Space Shaders 24, Atmospherics 2.69, and Beef's NVG.

---

## Coming in 2.0

> [!NOTE]
> **None of this is in the current release yet.** Version 2.0 is still in development. The full list is on the [What's New in 2.0](https://github.com/CnRJay/NextRay-Engine/wiki/Whats-New-in-2.0) wiki page.

### New DirectX 12 version
A second exe that sits next to the DX11 one, so you can pick either.

- **Ray tracing.** Global illumination, shadows, reflections, and lights.
- **Frame Generation.** NVIDIA DLSS on RTX 40 and 50 cards, or AMD FSR on any DX12 card.
- **Physical sky and weather.** 3D clouds, moving cloud shadows, and storms that roll in from the horizon.
- **Real rain.** 3D raindrops, puddles that form in low ground, and water dripping off roofs.
- **Better anomalies and fire.** Gravity anomalies bend light, and explosions and campfires get volumetric effects.
- **Faster texture loading.** Uses DirectStorage on NVMe drives.
- **Night vision and thermals.** Night vision adjusts to bright light, and hot objects show up in thermal scopes.

### Both DX11 and DX12
- **Reworked A-Life.** Squads spawn spread out, walk across the map while offline, remember fights, and react to nearby gunfire.
- **Better NPC movement.** Smoother animations, fewer hallway traffic jams, hit reactions, and ragdolls that stumble and catch themselves.
- **3D audio.** Headphone surround (HRTF), sound muffled by walls, room echo, and optional Steam Audio.
- **Photo Mode.** Pause the game, change the time, weather, and focus, then save a clean screenshot.
- **HDR and color options.** HDR10 brightness calibration and new tonemappers for HDR and SDR.
- **Smoother quick-saves.** F5 saves are written in the background.
- **Physical shell casings.** Ejected brass bounces, clinks, and stays on the ground.
- **Faster grass, collision, and startup.** Lighter distant grass, quicker bullet and AI checks, and cached configs.

---

## Benchmarks

Measured in Cordon on a heavily modded G.A.M.M.A. install.

| | Before | NextRay Engine |
| :--- | :---: | :---: |
| **Average FPS** | 97 | **163 to 177** |
| **1% low FPS** | 23 | **106 to 115** |
| **Stutters over 50 ms** | 28 | **0** |
| **Mod scan at startup** | 17.5 s | **5.2 to 6.3 s** |

<sub>Ryzen 9 9950X3D, 1440p native with TAA, Atmospherics 2.69 and SSS 24, 3,000 frames per scene on v1.0.0. This is one PC, so your results will depend on your hardware, settings, and modlist.</sub>

---

## Installation

> [!IMPORTANT]
> Don't install this as an MO2 mod. The files go straight into your Anomaly folder.

1. **Back up** the `bin` and `gamedata` folders in your Anomaly folder.
2. **Delete** `ANOMALY/gamedata`, **except `gamedata/configs/axr_options.ltx`** if you have one there (that file holds your in-game and MCM settings if it isn't already stored inside an MO2 mod). Deleting the rest clears out old engine files that can cause conflicts. G.A.M.M.A. and MO2 mods are safe because they live in `GAMMA/mods`. If you put mods in `ANOMALY/gamedata` by hand, you will need to add them back afterwards.
3. **Download** `STALKER-Anomaly-DX11_<version>.zip` from the [latest release](https://github.com/CnRJay/NextRay-Engine/releases/latest).
4. **Extract** `bin` and `gamedata` into your Anomaly folder and overwrite when asked.
5. **Launch** `AnomalyDX11.exe` through MO2 or directly. Don't use `AnomalyDX11AVX.exe`, since AVX2 is picked up automatically.

Existing Modded Exes saves load normally, and you don't need to delete your shader cache. See the [Installation & Upgrading wiki page](https://github.com/CnRJay/NextRay-Engine/wiki/Installation-and-Upgrading) for full details.

<details>
<summary><b>Using Screen Space Shaders 24 or Atmospherics 2.69?</b></summary>
<br />

- **Screen Space Shaders 24:** install it with whatever modules you like.
- **Atmospherics 2.69:** turn on SSS 24 support and leave **Experimental Grass Instancing** off, since the engine already does this. Only tick Soundscape Overhaul support if you have that mod.
- **Older shader patches:** disable anything made for SSS 23, such as puddle or water patches, so it doesn't overwrite the newer shaders.

</details>

<details>
<summary><b>Which zip do I need?</b></summary>
<br />

- **DX11:** the normal version. Get this one.
- **ProfiledDX11:** for performance reports. It runs a little slower and doesn't replace your normal exe.
- **Files ending in `_pdb`:** debug files for developers.

</details>

<details>
<summary><b>How do I uninstall it?</b></summary>
<br />

Delete `bin` and `gamedata` from your Anomaly folder, then put your backups back.

</details>

---

## Settings

The defaults are ready to play. To change things, go to **Options > Modded Exes > Visual**:

- **Advanced Graphics** has the quality presets (Off, Low, Medium, High, Ultra) and a setting for each effect.
- **Upscaling & Anti-Aliasing** is where you pick TAA, DLSS, or FSR, plus Reflex and low latency.
- **Picture in Picture** has the True PIP scope options. Press `F11` in-game for the live optic editor.
- **HDR 10** is for HDR monitors.

The [Menu Reference](https://github.com/CnRJay/NextRay-Engine/wiki/Menu-Reference) on the wiki lists every menu.

<details>
<summary><b>Console commands</b></summary>
<br />

Open the console with `~`.

| Command | Range | Default | What it does |
| :--- | :---: | :---: | :--- |
| `r4_native_graphics` | 0 to 1 | 1 | Built-in graphics effects |
| `r4_native_preset` | 1 to 5 | 3 | Quality preset, 1 is Off and 5 is Ultra |
| `r4_upscaler` | 0 to 3 | 1 | 0 off, 1 TAA, 2 DLSS, 3 FSR |
| `r__mt_decouple` | 0 to 1 | 1 | Dedicated render thread |
| `r4_low_latency` | 0 to 2 | 1 | Low latency mode |
| `r4_tex_stream` | 0 to 1 | 1 | Texture streaming |
| `r4_gpu_grass_cull` | 0 to 1 | 1 | Skips drawing grass you can't see |
| `r4_meshlets` | 0 to 1 | 1 | Skips drawing world geometry you can't see |
| `r4_sun_cascade_cache` | 0 to 8 | 1 | Reuses distant sun shadows between frames |
| `r4_volumetric_froxels` | 0 to 1 | 1 | 3D volumetric fog |
| `r4_volumetric_quality` | 0 to 2 | 1 | Fog quality |
| `r4_volumetric_range` | 30 to 250 | 120 | Fog distance in meters |
| `r4_volumetric_density` | 0 to 4 | 1 | Fog thickness |
| `r4_volumetric_anisotropy` | -0.5 to 0.92 | 0.65 | How strongly light beams glow toward the light |

</details>

---

## Requirements

| | Minimum | Recommended |
| :--- | :--- | :--- |
| **System** | Windows 10 (1903) 64-bit | Windows 10 or 11 64-bit |
| **CPU** | Any 64-bit CPU | Multi-core with AVX2 |
| **RAM** | 8 GB | 16 to 32 GB for G.A.M.M.A. |
| **GPU** | DirectX 11 | 6 GB of VRAM or more |

You also need Anomaly 1.5.3, 3DSS (included in G.A.M.M.A.), and the [Visual C++ Redistributable](https://www.techpowerup.com/download/visual-c-redistributable-runtime-package-all-in-one/).

---

## FAQ

<details>
<summary><b>The game uses a lot of RAM. Is it a memory leak?</b></summary>
<br />

Usually not. With a big modpack, 6 to 12 GB or more is normal. The engine keeps memory ready to avoid stutters, and scripts can now use more than 2 GB.

</details>

<details>
<summary><b>My screen is black but I can see the HUD.</b></summary>
<br />

Check that both `bin` and `gamedata` were extracted into your Anomaly folder, and turn off any SSS 23 shader patches in MO2. If it's still black, delete `appdata/shaders_cache` and launch again.

</details>

<details>
<summary><b>Something looks wrong or crashes. How do I find the cause?</b></summary>
<br />

Open the console with `~` and turn these off one at a time:

- `r4_native_graphics 0` for built-in graphics effects
- `r4_upscaler 0` for TAA, DLSS, and FSR
- `r4_volumetric_froxels 0` for volumetric fog
- `r4_tex_stream 0` for texture streaming
- `r4_meshlets 0` for world geometry culling
- `r__mt_decouple 0` for the render thread

If one of them fixes it, include that in your report. See the [Troubleshooting & FAQ wiki page](https://github.com/CnRJay/NextRay-Engine/wiki/Troubleshooting-Profiling-and-FAQ) for more steps.

</details>

<details>
<summary><b>How do I report a bug?</b></summary>
<br />

[Open an issue](https://github.com/CnRJay/NextRay-Engine/issues) and say what happened and how to repeat it. Attach the newest `xray_*.log` from `appdata/logs`, plus the `.mdmp` file if there is one.

For low FPS or stutters, use the **ProfiledDX11** zip, run `prof_capture 1000` in the console when it happens, and attach the `.opt` file from `appdata/logs`.

</details>

---

## Building from Source

<details>
<summary><b>Build steps and contributing</b></summary>
<br />

You need Git and Visual Studio 2026 with the **Desktop development with C++** workload.

1. Open `src/engine-vs2026.sln`.
2. Set the platform to **x64** and the configuration to **DX11** or **DX12** (or **ProfiledDX11** / **ProfiledDX12** for profiling).
3. Build. The exe goes to `_build/_game/bin_dbg/`.

Or from PowerShell:

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" `
  "src\engine-vs2026.sln" /p:Configuration=DX12 /p:Platform=x64 /m /nologo /v:minimal
```

**Pull requests**
- Test in-game and make sure `DX11|x64` (and `DX12|x64` for rendering changes) builds before opening one.
- Never call Lua, `_CreateShader`, or `_CreateTexture` from the render thread or TBB workers.
- Guard renderer-specific code in `src/Layers/xrRender/` with `#if RENDER == R_R4` / `#if RENDER == R_R5` or `#if defined(USE_DX11)` / `USE_DX12`.

</details>

---

## Support the Project

<div align="center">

NextRay Engine is free, and every feature stays free for everyone.<br />
If it made your time in the Zone smoother and you'd like to buy me a coffee, you can do that here.

<a href="https://ko-fi.com/cnrjay"><img src="https://storage.ko-fi.com/cdn/kofi5.png?v=6" height="40" alt="Buy me a coffee on Ko-fi" /></a>

</div>

---

## Credits & License

- **X-Ray Monolith**: [TheMrDemonized](https://github.com/themrdemonized/xray-monolith)
- **Physical Objective-Camera True PIP & Intel MOC Integration**: [TheLostInPlace](https://github.com/TheLostInPlace/xray-monolith-pip)
- **Original True PIP Concept**: [m22spencer](https://github.com/m22spencer/xray-monolith)
- **Quark Engine**: Big thanks to [Quark Engine](https://github.com/quark-engine-stalker/quark-engine) for inspiration and several of the CPU, threading, shadow caching, AI/scheduler, audio, Lua/Luabind, and SIMD performance improvements.
- **OpenXRay Team**: [OpenXRay](https://github.com/openxray)
- **Libraries**: [NVIDIA Streamline / DLSS](https://github.com/NVIDIA-RTX/Streamline), [AMD FidelityFX FSR 3.1](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK), [Intel oneTBB](https://github.com/oneapi-src/oneTBB), [Intel Masked Occlusion Culling](https://github.com/GameTechDev/MaskedOcclusionCulling), [LuaJIT](https://luajit.org/), [meshoptimizer](https://github.com/zeux/meshoptimizer), [mimalloc](https://github.com/microsoft/mimalloc), [Steam Audio](https://github.com/ValveSoftware/steam-audio), [RVO2](https://github.com/snape/RVO2), [msdfgen](https://github.com/Chlumsky/msdfgen), [Optick](https://github.com/bombomby/optick)

Contents of this repository are licensed under a custom GSC Game World proprietary license for non-commercial use. See [License.txt](./License.txt) for full terms.

<div align="center">
  <br />
  <a href="#nextray-engine">Back to top</a>
</div>
