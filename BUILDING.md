<p align="center">
  <img src="docs/assets/lang-en-on.svg" alt="English"><a href="BUILDING.ru.md"><img src="docs/assets/lang-ru-off.svg" alt="Русский"></a>
</p>

<a name="building-with-github-actions"></a>
<p align="center">
  <img src="docs/assets/build-1-en.svg" alt="Building with GitHub Actions">
</p>

1. Fork QUARK-ENGINE. Open the **Actions** tab in your fork and enable GitHub Actions
2. Select **Build QUARK-ENGINE**, click **Run workflow**, choose a branch, and start the build. GitHub builds QUARK-ENGINE from the selected branch of your fork
3. Once the build succeeds, open the workflow run and download `QUARK-ENGINE-DX11-AVX-x64-<SHA>` from **Artifacts**. The `<SHA>` in the archive name is the hash of the commit used for the build

<p align="center">
  <a href="https://github.com/quark-engine-stalker/quark-engine"><img
  src="docs/assets/link-fork.svg" alt="QUARK-ENGINE on GitHub"></a>
</p>

The archive contains only `AnomalyDX11AVX.exe` and its matching `AnomalyDX11AVX.pdb`

Pushes to `main` that change `src/`, `sdk/`, or `.github/workflows/build.yml` also trigger a build

<a name="tools"></a>
<p align="center">
  <img src="docs/assets/build-2-en.svg" alt="Tools">
</p>

- Windows x64.
- Visual Studio 2026 with the **Desktop development with C++** workload.
- **MSVC v145**, x64/x86 build tools; the projects use this toolset.
- Windows 10/11 SDK.
- **C++ ATL** and **C++ MFC** components for v145.
- Git to obtain and update the source code.

See `src/MsvcToolset.props` for the local build requirements. Use MSVC **14.52.37025**.

<p align="center">
  <a href="src/MsvcToolset.props"><img
  src="docs/assets/link-toolset.svg" alt="src/MsvcToolset.props"></a>
</p>

Dependencies are included in this source tree; an additional `git submodule update` is not required. LuaJIT, OpenAL Soft, LuaBind, ODE and codecs with included projects are built from source. Required prebuilt link libraries are located in `sdk/libraries/x64` and `src/3rd party/stackwalker/lib`.

<a name="getting-the-source-code"></a>
<p align="center">
  <img src="docs/assets/build-3-en.svg" alt="Getting the source code">
</p>

```powershell
git clone https://github.com/quark-engine-stalker/quark-engine.git
cd quark-engine
```

<a name="building-with-visual-studio"></a>
<p align="center">
  <img src="docs/assets/build-4-en.svg" alt="Building with Visual Studio">
</p>

1. Open **`src/QUARK-ENGINE.sln`**.
2. Select the **`DX11-AVX`** configuration and **`x64`** platform.
3. From the **Build** menu, select **Build Solution**.

The internal projects use `ReleaseR4-AVX` and `Release-AVX`; the solution already provides the required configuration mappings. The configuration name is retained for compatibility, but the main build uses **AVX**.

<a name="building-with-msbuild"></a>
<p align="center">
  <img src="docs/assets/build-5-en.svg" alt="Building with MSBuild">
</p>

Open **Developer PowerShell for VS 2026** at the repository root:

```powershell
msbuild "src\QUARK-ENGINE.sln" /t:Build /p:Configuration=DX11-AVX /p:Platform=x64 /p:PlatformToolset=v145 /m:4 /p:CL_MPCount=4
```

Adjust the number of parallel processes to fit the available memory. Use the same command for subsequent builds; for a full rebuild, replace `/t:Build` with `/t:Rebuild`.

Building individual `.vcxproj` files outside the solution context may fail to locate `Common.props`: relative paths are defined through `$(SolutionDir)`.

<a name="build-output"></a>
<p align="center">
  <img src="docs/assets/build-6-en.svg" alt="Build output">
</p>

The main output files are:

```text
_build/_game/bin_dbg/AnomalyDX11AVX.exe
_build/_game/bin_dbg/AnomalyDX11AVX.pdb
```

Other projects also create intermediate `.lib` and `.obj` files in `_build`. These files are excluded from Git.

To use the build in the game, replace the corresponding files in **`Anomaly\bin`** as shown in the installation guide. If the `.pdb` is used for diagnostics, it must match that exact `.exe`.

<p align="center">
  <a href="README.md#installation-and-requirements"><img
  src="docs/assets/link-install-en.svg" alt="Installation"></a>
</p>

There is no separate profiling build: Tracy 0.15.1 is already built into the engine, and a trace is recorded from `quark_panel`. Open the resulting `.tracy` file in `tracy-profiler` of the same version.

<p align="center">
  <a href="https://github.com/wolfpld/tracy/releases/tag/v0.15.1"><img
  src="docs/assets/link-tracy.svg" alt="Tracy 0.15.1"></a>
</p>
