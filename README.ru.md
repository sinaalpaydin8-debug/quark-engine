<p align="center">
  <img src="docs/assets/perf.png" alt="Performance" width="100%">
</p>

<p align="center">
  <a href="README.md"><img src="docs/assets/lang-en-off.svg" alt="English"></a><img src="docs/assets/lang-ru-on.svg" alt="Русский">
</p>

<p align="center">
  <img src="docs/assets/status.svg" alt="Открытая бета - Windows x64 - DirectX 11 / AVX">
</p>

<p align="center">
  <b>Движок, приоритет которого заключается в повышении производительности, добавлении новых полезных фич и улучшении общей стабильности</b>
</p>

<p align="center">
  <a href="https://github.com/quark-engine-stalker/quark-engine/releases"><img
  src="docs/assets/nav-download-ru.svg" alt="Скачать / Releases"></a><a href="changelog/RU"><img
  src="docs/assets/nav-changelog-ru.svg" alt="История изменений"></a><a href="#документация"><img
  src="docs/assets/nav-docs-ru.svg" alt="Документация"></a>
</p>

<a name="установка-и-требования"></a>
> [!WARNING]
> На всякий случай перед установкой сделайте резервную копию папок `Anomaly\bin` и `Anomaly\gamedata`

1. Убедитесь, что STALKER: Anomaly 1.5.3 и ванильная STALKER: GAMMA 0.9.5.1 установлены корректно
2. Скачайте последний архив `AnomalyDX11AVX.rar` со [страницы релизов](https://github.com/quark-engine-stalker/quark-engine/releases)
3. Содержимое архива `AnomalyDX11AVX.rar` перетащите в корневую папку `Anomaly` с подтверждением замены файлов
4. Запустите ModOrganizer, выберите **Anomaly Launcher**, включите **Support for AVX CPU** и **Delete Shader Cache** и запустите игру
5. В движке есть собственная панель. Введите в консоль `quark_panel` или `Fn + F11` для ImGUI, чтобы открыть её (в ней есть настройки REFLEX, DLSS, FSR и многое другое)

<p align="center">
  <a href="https://aka.ms/vc14/vc_redist.x64.exe"><img
  src="docs/assets/link-vcredist.svg" alt="Microsoft Visual C++ Redistributable x64"></a>
</p>

<p align="center">
  <img src="docs/assets/install.png" alt="Копирование файлов в папку Anomaly" width="655">
  <img src="docs/assets/Launcher.png" alt="Запуск через лаунчер" width="655">
</p>

> [!TIP]
> <details>
> <summary><b>Обязательно к прочтению</b> (нажмите, чтобы развернуть)</summary>
>
> - После переустановки движка рекомендуется начать новую игру
> - Настройки графики рекомендуется оставить по умолчанию
> - Если вы ставите движок на свою или любую другую сборку, вам, скорее всего, придется адаптировать движок под свои нужды
> - Даже если вы все сделали правильно и по инструкции, мы не можем гарантировать полную стабильность и совместимость движка с ванильной GAMMA, поскольку она сама содержит проблемы и обновляется независимо от движка
> - Мы исправляем только движковые баги, баги на стороне скриптов и модов должны исправляться их авторами
>
> </details>

> [!IMPORTANT]
> **Нашли ошибку?** Отправьте нам сообщение в Discord, в канал `bug-reports-ru`, и приложите логи из папки:
> ```
> AppData\Roaming\QUARK-ENGINE\ERROR
> ```
>
> **Проблемы с производительностью?** Откройте в `quark_panel` вкладку **ПРОФАЙЛЕР**, нажмите **НАЧАТЬ ЗАПИСЬ**, воспроизведите проблему (хватит 15-20 секунд) и нажмите **ОСТАНОВИТЬ**. Отправьте нам файл `.tracy` из папки:
> ```
> AppData\Roaming\QUARK-ENGINE\TRACY
> ```

<p align="center">
  <img src="docs/assets/sec-source-ru.svg" alt="Исходники и сборка">
</p>

```text
quark-engine/
├── .github/
│   └── workflows/
│       └── build.yml    # Сборка через GitHub Actions
├── src/                 # Основной код движка
│   ├── 3rd party/       # Сторонние библиотеки и их исходники
│   └── QUARK-ENGINE.sln
├── sdk/                 # Заголовки, исходники кодеков, библиотеки для линковки
├── gamedata/            # Скрипты, конфиги, шейдеры, текстуры и прочие файлы движка
├── docs/assets/         # Оформление репозитория
├── licenses/            # Лицензионные тексты зависимостей
├── BUILDING.md          # Инструкция по сборке на английском
├── BUILDING.ru.md       # Инструкция по сборке на русском
├── changelog/           # История версий, отдельный файл на каждую версию
│   ├── ENG/             # На английском
│   └── RU/              # На русском
└── License.txt          # Условия распространения X-Ray
```

<a name="документация"></a>
<p align="center">
  <img src="docs/assets/sec-docs-ru.svg" alt="Документация">
</p>

<p align="center">
  <a href="BUILDING.ru.md"><img
  src="docs/assets/link-build-ru.svg" alt="Сборка"></a><a href="BUILDING.ru.md#сборка-через-github-actions"><img
  src="docs/assets/link-actions.svg" alt="GitHub Actions"></a>
</p>

<p align="center">
  <a href="License.txt"><img src="docs/assets/sec-license-ru.svg" alt="Лицензия"></a>
</p>

Оригинальный X-Ray Engine, разработанный для серии игр S.T.A.L.K.E.R., является интеллектуальной собственностью **GSC Game World**. Условия использования, модификации и распространения исходного кода определены в лицензии

QUARK-ENGINE - это независимый некоммерческий проект на основе:

<p align="center">
  <a href="https://github.com/themrdemonized/xray-monolith"><img
  src="docs/assets/link-xray.svg" alt="xray-monolith"></a>
</p>
