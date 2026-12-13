# 在第三方项目中使用 QFluentRibbon::qte

> **English**：[../en/qte-adapter.md](../en/qte-adapter.md)

本文面向**已经使用 QThemeEngine、但不在 QFluentRibbon 源码树内**的第三方应用，说明如何用
`find_package(QFluentRibbon COMPONENTS qte)` 接入 `QFluentRibbon::qte`，让 Ribbon 跟随
`qtheme::Engine` 的颜色、度量和 DPI。

## 适用场景

- 应用已经用 QThemeEngine 管主题（`qtheme::Engine` + `ThemeStore`）；
- 应用使用 QFluentRibbon 的 `RibbonWindow` / `RibbonBar`；
- 不希望 QFluentRibbon 核心库 `qfr_ribbon` 链接 QThemeEngine。

不满足这些条件时，不要引入 `qte` 组件：只链 `QFluentRibbon::ribbon`，用
`ThemeBridge::ensureRibbonTokens()` 或默认 token 缓存即可。

## 依赖方向

```text
qtheme::Engine
    ↓  QteThemeSource::snapshot()
7 个基础色 + 14 个 ribbon.* 度量 + 逻辑 DPI
    ↓  ThemeBridge::bind(&source)
每桥 token 缓存
    ↓
RibbonWindow / RibbonBar / RibbonTab / RibbonGroup / QAT / Gallery
```

`qfr_ribbon` 仍然只依赖 Qt；`qfr_qte` 是**独立静态组件**，它链接 `qfr_ribbon` 和
`QThemeEngine::engine`。这就是为什么必须用组件方式接入，而不是把 QTE 加进核心库。

## CMake

假设 Qt、QThemeEngine、QFluentRibbon 都已经安装到各自的前缀：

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

配置时把三个前缀都放进 `CMAKE_PREFIX_PATH`：

```bat
cmake -S . -B build -G Ninja ^
  -DCMAKE_PREFIX_PATH="<Qt-prefix>;<QTE-prefix>;<QFR-prefix>"
cmake --build build --config Release
```

在 QFluentRibbon 源码树内构建时，适配器由 `QFR_BUILD_QTE_ADAPTER` 控制；默认在找到
QThemeEngine 时为 `ON`，安装后会导出 `QFluentRibbon::qte` 和
`QFluentRibbonQteTargets.cmake`。只构建核心库时可用 `-DQFR_BUILD_QTE_ADAPTER=OFF`
跳过它。

## 最小代码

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

要点：

- `QteThemeSource` 是 `RibbonThemeSource`，它把 QTE 的 7 个基础色、14 个
  `ribbon.*` 度量和逻辑 DPI 快照成 `RibbonThemeSnapshot`；
- `ThemeBridge::bind(&source)` 让桥持有自己的 token 缓存；
- `window.setThemeBridge(&bridge)` 把同一个桥传给 RibbonBar、Tab、Group、QAT、Backstage；
- QTE 的 pack / accent / colorScheme / dpiScale 变化会以 `themeChanged()` 转发到桥，
  不需要手工调用 `tokens::setColor()`。

## 多个窗口或多个 RibbonBar

每个窗口可以有自己的 `ThemeBridge`：

```cpp
qfluentribbon::ThemeBridge bridgeA;
qfluentribbon::ThemeBridge bridgeB;
bridgeA.bind(&sourceA);
bridgeB.bind(&sourceB);

windowA.setThemeBridge(&bridgeA);
windowB.setThemeBridge(&bridgeB);
```

桥之间不共享 token 缓存；改 A 的主题不会串到 B。若多个 Bar 要显示同一个主题，
让它们共用一个桥即可。

应用自己添加的 `RibbonGallery` 也需要显式传播桥：

```cpp
gallery->setThemeBridge(&bridge);
```

## 不用 QTE 的替代路径

只使用 QFluentRibbon 核心库：

```cmake
find_package(QFluentRibbon CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE QFluentRibbon::ribbon Qt6::Widgets)
```

```cpp
qfluentribbon::ThemeBridge bridge;
bridge.ensureRibbonTokens(); // 种子写入本桥；无 QTE 依赖
bar.setThemeBridge(&bridge);
```

没有桥的控件仍然读进程默认 token 缓存；行为与 QTE 无关。

## 常见问题

**`find_package` 报 `qte` 组件找不到**

- QFluentRibbon 构建时没有找到 QThemeEngine，或用了 `-DQFR_BUILD_QTE_ADAPTER=OFF`；
- 确认 `QFR_BUILD_QTE_ADAPTER=ON`、`QThemeEngine_DIR` 或 `CMAKE_PREFIX_PATH` 指向已安装的 QTE；
- 只使用核心库时不要请求 `COMPONENTS qte`。

**运行时报找不到 `qte_engine.dll`**

`qfr_qte` 本身是静态组件，但 QTE 是动态库；把 `qte_engine.dll` 部署到应用目录，
或把 QTE 的 `bin` 加入 `PATH`。

**Ribbon 没有跟随主题变化**

- 确认 `bridge.bind(&source)` 在 `window.setThemeBridge(&bridge)` 之前；
- 确认 `source`、`bridge` 的生命周期比窗口长；
- QTE 的 `Engine` 必须已经 `apply(&app)`，且变化通过 `packChanged` / `accentChanged` /
  `colorSchemeChanged` / `dpiScaleChanged` 发出。

**可以把 QTE 直接链进 `qfr_ribbon` 吗**

不可以。核心库的依赖法律禁止它链接 QThemeEngine；`qfr_qte` 就是为需要 QTE 的应用
准备的可选组件。
