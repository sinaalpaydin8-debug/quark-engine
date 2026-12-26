<p align="center">
  <a href="BUILDING.md"><img src="docs/assets/lang-en-off.svg" alt="English"></a><img src="docs/assets/lang-ru-on.svg" alt="Русский">
</p>

<a name="сборка-через-github-actions"></a>
<p align="center">
  <img src="docs/assets/build-1-ru.svg" alt="Сборка через GitHub Actions">
</p>

1. Создайте форк QUARK-ENGINE. Откройте вкладку **Actions** в своем форке и включите GitHub Actions
2. Выберите **Build QUARK-ENGINE**, нажмите **Run workflow**, укажите ветку и запустите сборку. GitHub соберет QUARK-ENGINE из исходников выбранной ветки вашего форка
3. После успешной сборки откройте страницу запуска и скачайте архив `QUARK-ENGINE-DX11-AVX-x64-<SHA>` из раздела **Artifacts**. Вместо `<SHA>` в имени указан хеш собранного коммита

<p align="center">
  <a href="https://github.com/quark-engine-stalker/quark-engine"><img
  src="docs/assets/link-fork.svg" alt="QUARK-ENGINE on GitHub"></a>
</p>

В архиве только `AnomalyDX11AVX.exe` и соответствующий ему `AnomalyDX11AVX.pdb`

Сборка также запускается автоматически при отправке в `main` изменений в `src/`, `sdk/` или `.github/workflows/build.yml`

<a name="инструменты"></a>
<p align="center">
  <img src="docs/assets/build-2-ru.svg" alt="Инструменты">
</p>

- Windows x64.
- Visual Studio 2026 с workload **Desktop development with C++**.
- **MSVC v145**, x64/x86 build tools; проекты используют этот toolset.
- Windows 10/11 SDK.
- Компоненты **C++ ATL** и **C++ MFC** для v145.
- Git для получения и обновления исходников.

Версии для локальной сборки указаны в `src/MsvcToolset.props`. Используйте MSVC **14.52.37025**.

<p align="center">
  <a href="src/MsvcToolset.props"><img
  src="docs/assets/link-toolset.svg" alt="src/MsvcToolset.props"></a>
</p>

В этой копии исходников библиотеки vendored: дополнительный `git submodule update` не требуется. LuaJIT, OpenAL Soft, LuaBind, ODE и кодеки, для которых включены проекты, собираются из исходников. Необходимые готовые библиотеки для линковки находятся в `sdk/libraries/x64` и `src/3rd party/stackwalker/lib`.

<a name="получение-исходников"></a>
<p align="center">
  <img src="docs/assets/build-3-ru.svg" alt="Получение исходников">
</p>

```powershell
git clone https://github.com/quark-engine-stalker/quark-engine.git
cd quark-engine
```

<a name="через-visual-studio"></a>
<p align="center">
  <img src="docs/assets/build-4-ru.svg" alt="Через Visual Studio">
</p>

1. Откройте **`src/QUARK-ENGINE.sln`**.
2. Выберите **`DX11-AVX`** и платформу **`x64`**.
3. В меню **Build** выберите **Build Solution**.

Внутренние проекты используют `ReleaseR4-AVX` и `Release-AVX`; нужное соответствие уже задано в solution. Имя конфигурации сохранено для совместимости, однако основная сборка использует **AVX**.

<a name="через-msbuild"></a>
<p align="center">
  <img src="docs/assets/build-5-ru.svg" alt="Через MSBuild">
</p>

Откройте **Developer PowerShell for VS 2026** в корне репозитория:

```powershell
msbuild "src\QUARK-ENGINE.sln" /t:Build /p:Configuration=DX11-AVX /p:Platform=x64 /p:PlatformToolset=v145 /m:4 /p:CL_MPCount=4
```

Число параллельных процессов можно изменить с учётом доступной памяти. Для повторной сборки используйте ту же команду; для полной пересборки замените `/t:Build` на `/t:Rebuild`.

Сборка отдельных `.vcxproj` без контекста solution может не найти `Common.props`: относительные пути определены через `$(SolutionDir)`.

<a name="результат"></a>
<p align="center">
  <img src="docs/assets/build-6-ru.svg" alt="Результат">
</p>

Основные выходные файлы:

```text
_build/_game/bin_dbg/AnomalyDX11AVX.exe
_build/_game/bin_dbg/AnomalyDX11AVX.pdb
```

Другие проекты также создают промежуточные `.lib` и `.obj` в `_build`. Эти файлы исключены из Git.

Для игры замените соответствующие файлы в **`Anomaly\bin`**, как показано в инструкции по установке. `.pdb` должен соответствовать именно этому `.exe`, если он используется для диагностики.

<p align="center">
  <a href="README.ru.md#установка-и-требования"><img
  src="docs/assets/link-install-ru.svg" alt="Установка"></a>
</p>

Отдельной сборки для профилирования нет: Tracy 0.15.1 уже встроен в движок, а запись трейса запускается из `quark_panel`. Готовый файл `.tracy` открывается в `tracy-profiler` той же версии.

<p align="center">
  <a href="https://github.com/wolfpld/tracy/releases/tag/v0.15.1"><img
  src="docs/assets/link-tracy.svg" alt="Tracy 0.15.1"></a>
</p>
