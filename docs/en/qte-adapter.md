# Using QFluentRibbon::qte from a third-party project

<!-- translated-from: docs/zh/qte-adapter.md sha256:968333cc01fa -->

> **Chinese source**: [../zh/qte-adapter.md](../zh/qte-adapter.md)

This page is for applications that already use QThemeEngine but build **outside the
QFluentRibbon source tree**. It shows how to use
`find_package(QFluentRibbon COMPONENTS qte)` and `QFluentRibbon::qte` so the Ribbon follows
`qtheme::Engine` colors, metrics, and DPI.

## When to use it

- the application already uses QThemeEngine (`qtheme::Engine` + `ThemeStore`) for theming;
- it uses QFluentRibbon's `RibbonWindow` / `RibbonBar`;
- the application does not want the core `qfr_ribbon` library to link QThemeEngine.

If these do not apply, do not request the `qte` component: link only
`QFluentRibbon::ribbon` and use `ThemeBridge::ensureRibbonTokens()` or the default token
cache.

## Dependency direction

```text
qtheme::Engine
    ↓  QteThemeSource::snapshot()
7 base colors + 14 ribbon.* metrics + logical DPI
    ↓  ThemeBridge::bind(&source)
per-bridge token cache
    ↓
RibbonWindow / RibbonBar / RibbonTab / RibbonGroup / QAT / Gallery
```

`qfr_ribbon` still depends on Qt only. `qfr_qte` is a **separate static component** that
links `qfr_ribbon` and `QThemeEngine::engine`. That is why it must be consumed as an
optional component instead of adding QTE to the core library.

## CMake

Assume Qt, QThemeEngine, and QFluentRibbon are installed into separate prefixes:

```cmake
cmake_minimum_required(VERSION 3.21)
project(my_ribbon_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
find_package(QThemeEngine CONFIG REQUIRED)
find_package(QFluentRibbon CONFIG REQUIRED COMPONENTS qte)

add_executable(my_ribbon_app main.cpp)

target_link_libraries(my_ribbon_app PRIVATE
    QFluentRibbon::qte
    Qt6::Widgets
)
```

Put all three prefixes on `CMAKE_PREFIX_PATH`:

```bat
cmake -S . -B build -G Ninja ^
  -DCMAKE_PREFIX_PATH="<Qt-prefix>;<QTE-prefix>;<QFR-prefix>"
cmake --build build --config Release
```

When building inside the QFluentRibbon tree, the adapter is controlled by
`QFR_BUILD_QTE_ADAPTER`; it defaults to `ON` when QThemeEngine is found, and the install
exports `QFluentRibbon::qte` plus `QFluentRibbonQteTargets.cmake`. Use
`-DQFR_BUILD_QTE_ADAPTER=OFF` to skip it when building only the core library.

## Minimal code

```cpp
#include <QApplication>
#include <qfluentribbon/qte_theme_source.hpp>
#include <qfluentribbon/ribbon_window.hpp>
#include <qfluentribbon/theme_bridge.hpp>
#include <qtheme/engine.hpp>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    qtheme::Engine engine;
    engine.apply(&app);

    // These three must outlive the window. Declaration order matters:
    // window is destroyed first, then bridge, source, engine.
    qfluentribbon::QteThemeSource source(&engine);
    qfluentribbon::ThemeBridge bridge;
    bridge.bind(&source);

    qfluentribbon::RibbonWindow window;
    window.setWindowTitle(QStringLiteral("My Ribbon App"));
    window.setThemeBridge(&bridge);

    auto* home = window.ribbonBar()->addTab(QStringLiteral("Home"));
    auto* file = home->addGroup(QStringLiteral("File"));
    file->addAction(QStringLiteral("Open"));

    window.resize(1024, 640);
    window.show();
    return app.exec();
}
```

Key points:

- `QteThemeSource` is a `RibbonThemeSource`; it snapshots QTE's 7 base colors, 14
  `ribbon.*` metrics, and logical DPI into a `RibbonThemeSnapshot`;
- `ThemeBridge::bind(&source)` gives the bridge its own token cache;
- `window.setThemeBridge(&bridge)` propagates the same bridge to the RibbonBar, tabs,
  groups, QAT, and Backstage;
- QTE pack / accent / colorScheme / dpiScale changes are forwarded as `themeChanged()`;
  no manual `tokens::setColor()` calls are needed.

## Multiple windows or RibbonBars

Each window can own its bridge:

```cpp
qfluentribbon::ThemeBridge bridgeA;
qfluentribbon::ThemeBridge bridgeB;
bridgeA.bind(&sourceA);
bridgeB.bind(&sourceB);

windowA.setThemeBridge(&bridgeA);
windowB.setThemeBridge(&bridgeB);
```

Bridges do not share token caches; changing A's theme does not leak into B. If several
bars should show the same theme, give them the same bridge.

A `RibbonGallery` added by the application also needs the bridge explicitly:

```cpp
gallery->setThemeBridge(&bridge);
```

## Without QThemeEngine

Use only the core library:

```cmake
find_package(QFluentRibbon CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE QFluentRibbon::ribbon Qt6::Widgets)
```

```cpp
qfluentribbon::ThemeBridge bridge;
bridge.ensureRibbonTokens(); // seeds this bridge; no QTE dependency
bar.setThemeBridge(&bridge);
```

Controls without a bridge still read the process-default token cache; that path has no
QTE dependency.

## Troubleshooting

**`find_package` cannot find the `qte` component**

- QFluentRibbon was built without QThemeEngine, or with `-DQFR_BUILD_QTE_ADAPTER=OFF`;
- ensure `QFR_BUILD_QTE_ADAPTER=ON` and that `QThemeEngine_DIR` or `CMAKE_PREFIX_PATH`
  points at an installed QTE;
- do not request `COMPONENTS qte` when only the core library is needed.

**`qte_engine.dll` is missing at runtime**

`qfr_qte` is a static component, but QTE itself is a shared library. Deploy
`qte_engine.dll` beside the application, or add QTE's `bin` directory to `PATH`.

**The Ribbon does not follow theme changes**

- bind the source before calling `window.setThemeBridge(&bridge)`;
- keep `source` and `bridge` alive longer than the window;
- the QTE `Engine` must have been applied to the application, and changes must arrive via
  `packChanged` / `accentChanged` / `colorSchemeChanged` / `dpiScaleChanged`.

**Can QThemeEngine be linked directly into `qfr_ribbon`?**

No. The core library's dependency law forbids linking QThemeEngine; `qfr_qte` is the
optional component for applications that need QTE.
