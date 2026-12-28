<p align="center">
  <img src="docs/assets/perf.png" alt="Performance" width="100%">
</p>

<p align="center">
  <img src="docs/assets/lang-en-on.svg" alt="English"><a href="README.ru.md"><img src="docs/assets/lang-ru-off.svg" alt="Русский"></a>
</p>

<p align="center">
  <img src="docs/assets/status.svg" alt="Open beta - Windows x64 - DirectX 11 / AVX">
</p>

<p align="center">
  <b>An engine focused on higher performance, useful new features, and better overall stability</b>
</p>

<p align="center">
  <a href="https://github.com/quark-engine-stalker/quark-engine/releases"><img
  src="docs/assets/nav-download-en.svg" alt="Download / Releases"></a><a href="changelog/ENG"><img
  src="docs/assets/nav-changelog-en.svg" alt="Changelog"></a><a href="#documentation"><img
  src="docs/assets/nav-docs-en.svg" alt="Documentation"></a>
</p>

<a name="installation-and-requirements"></a>
> [!WARNING]
> Back up the `Anomaly\bin` and `Anomaly\gamedata` folders before installing, just in case

1. Make sure STALKER: Anomaly 1.5.3 and vanilla STALKER: GAMMA 0.9.5.1 are installed correctly
2. Download the latest `AnomalyDX11AVX.rar` archive from the [releases page](https://github.com/quark-engine-stalker/quark-engine/releases)
3. Drag the contents of the `AnomalyDX11AVX.rar` archive into the root `Anomaly` folder and confirm replacing the files
4. Launch ModOrganizer, select **Anomaly Launcher**, enable **Support for AVX CPU** and **Delete Shader Cache**, then start the game
5. The engine has its own control panel. Type `quark_panel` in the console or press `Fn + F11` for ImGUI to open it (it includes settings for REFLEX, DLSS, FSR, and much more)

<p align="center">
  <a href="https://aka.ms/vc14/vc_redist.x64.exe"><img
  src="docs/assets/link-vcredist.svg" alt="Microsoft Visual C++ Redistributable x64"></a>
</p>

<p align="center">
  <img src="docs/assets/install.png" alt="Copying files into the Anomaly folder" width="655">
  <img src="docs/assets/Launcher.png" alt="Starting the game with the launcher" width="655">
</p>

> [!TIP]
> <details>
> <summary><b>Must read</b> (click to expand)</summary>
>
> - Starting a new game after reinstalling the engine is recommended
> - Keeping the default graphics settings is recommended
> - If you install the engine on your own or any other modpack, you will most likely have to adapt the engine to your needs
> - Even if you have done everything correctly and followed the instructions, we cannot guarantee that the engine will be fully stable and compatible with vanilla GAMMA, since GAMMA has issues of its own and is updated independently of the engine
> - We only fix engine bugs. Bugs in scripts and mods should be fixed by their authors
>
> </details>

> [!IMPORTANT]
> **Found a bug?** Send us a message on Discord in the `bug-reports-ru` channel and attach the logs from:
> ```
> AppData\Roaming\QUARK-ENGINE\ERROR
> ```
>
> **Performance problems?** Open the **PROFILER** tab in `quark_panel`, press **START RECORDING**, reproduce the problem (15-20 seconds is enough) and press **STOP**. Send us the `.tracy` file from:
> ```
> AppData\Roaming\QUARK-ENGINE\TRACY
> ```

<p align="center">
  <img src="docs/assets/sec-source-en.svg" alt="Source and building">
</p>

```text
quark-engine/
├── .github/
│   └── workflows/
│       └── build.yml    # GitHub Actions build
├── src/                 # Main engine source code
│   ├── 3rd party/       # Third-party libraries and their source code
│   └── QUARK-ENGINE.sln
├── sdk/                 # Headers, codec sources, and libraries used for linking
├── gamedata/            # Engine scripts, configs, shaders, textures, and other files
├── docs/assets/         # Repository artwork
├── licenses/            # License texts for dependencies
├── BUILDING.md          # Build guide in English
├── BUILDING.ru.md       # Build guide in Russian
├── changelog/           # Version history, one file per version
│   ├── ENG/             # English
│   └── RU/              # Russian
└── License.txt          # X-Ray distribution terms
```

<a name="documentation"></a>
<p align="center">
  <img src="docs/assets/sec-docs-en.svg" alt="Documentation">
</p>

<p align="center">
  <a href="BUILDING.md"><img
  src="docs/assets/link-build-en.svg" alt="Building"></a><a href="BUILDING.md#building-with-github-actions"><img
  src="docs/assets/link-actions.svg" alt="GitHub Actions"></a>
</p>

<p align="center">
  <a href="License.txt"><img src="docs/assets/sec-license-en.svg" alt="License"></a>
</p>

The original X-Ray Engine, developed for the S.T.A.L.K.E.R. game series, is the intellectual property of **GSC Game World**. The terms of use, modification, and distribution of the source code are defined in the license

QUARK-ENGINE is an independent, non-commercial project based on:

<p align="center">
  <a href="https://github.com/themrdemonized/xray-monolith"><img
  src="docs/assets/link-xray.svg" alt="xray-monolith"></a>
</p>
