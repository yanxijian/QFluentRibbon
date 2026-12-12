# QFluentRibbon 架构

> **English**：[../en/architecture.md](../en/architecture.md)  
> **地位**：产品主路径与边界的权威说明。开发节奏见 [dev-plan.md](dev-plan.md)。  
> **更新**：2026-12-13（主题单源：RibbonThemeSource / ThemeBridge::bind；核心库不链 QTE；适配器收敛为可选组件 qfr_qte）

---

## 1. 目标

在 **Qt Widgets** 上提供 Office-like **Ribbon** 框架：

1. **交互与结构**对齐业界成熟的 Ribbon 产品模型（参考 Fluent.Ribbon / MSDN Ribbon 指南）。
2. **外观与换肤**统一交给 **QThemeEngine（QTE）**，与应用内其它控件共用同一 ThemeStore。
3. 可被独立桌面应用集成；不为特定宿主产品预重构。

## 2. 非目标

| 非目标 | 说明 |
|--------|------|
| 移植 Fluent.Ribbon | WPF/XAML 栈不可复用；只参考概念与行为 |
| 成为第二套主题引擎 | 禁止私有 QSS / 平行色表 |
| 像素级复刻 WinUI / Web Fluent | 以 QTE Fluent Pack + Office 交互为准 |
| 一次做完整个 Office 套件 | Backstage / KeyTip / QAT 等分期交付 |
| QML / Quick 版本 | 本仓库仅 Widgets |

## 3. 分层

```text
┌─────────────────────────────────────────┐
│  Application / Demo                      │
├─────────────────────────────────────────┤
│  QFluentRibbon  Shell                    │
│  RibbonWindow · TabBar · Groups · QAT … │
│  （布局、缩略、命令绑定、状态）            │
├─────────────────────────────────────────┤
│  组内命令控件                             │
│  优先：QToolButton / QMenu / QAction      │
│  必要时：自绘 + qtheme::api               │
├─────────────────────────────────────────┤
│  QThemeEngine                            │
│  Engine · ThemeStore · QThemeStyle       │
└─────────────────────────────────────────┘
```

| 层 | 职责 | 不职责 |
|----|------|--------|
| **QTE** | Pack、色/度量、Style、Accent、偏好 | Ribbon 布局语义、KeyTip 遍历 |
| **QFluentRibbon** | Ribbon 树、动态缩略、QAT/Backstage/KeyTip | 自建 skin 格式、全局 QSS |

## 4. 与参考库的概念映射

参考：[Fluent.Ribbon](https://github.com/fluentribbon/Fluent.Ribbon)（行为与信息架构，非 API 兼容层）。

| Fluent.Ribbon 概念 | 本库规划类型（暂定） | 备注 |
|--------------------|----------------------|------|
| `RibbonWindow` | `qfluentribbon::RibbonWindow` | 可先基于 `QMainWindow` |
| `Ribbon` | `RibbonBar` | 根条：tabs + 可选 QAT |
| `RibbonTabItem` / TabControl | `RibbonTab` | |
| `RibbonGroupBox` | `RibbonGroup` | Large / Medium / Small 缩略 |
| `QuickAccessToolBar` | `QuickAccessBar` | 分期 |
| `Backstage` | `Backstage` | 分期 |
| `Gallery` / `InRibbonGallery` | `RibbonGallery` | 后期 |
| `ScreenTip` / `KeyTip` | `ScreenTip` / `KeyTipService` | 后期 |
| `IsSimplified` | `RibbonBar::setSimplified` | 简化模式 |

命令绑定优先 **`QAction`**（与 Qt 生态一致），不强制 Fluent.Ribbon 的 `ICommand` 模型。

## 5. 主题合约（与 QTE）

### 5.1 原则

- `Engine::apply` 之后，Ribbon 与内容区控件共用同一 Store。
- 壳层与专用自绘：**只**通过 ThemeStore / `qtheme::api` 取色与度量。
- **禁止**对 Ribbon 壳 `setStyleSheet` 作为主题通道。

### 5.2 `ribbon.*` 键（ThemeStore 为 SSOT；QFR 只持快照缓存）

**单一数据源**：`ribbon.*` 输入度量与 `palette.*` 基色都以 QTE `ThemeStore` 为准。QFR 核心库**不链接 QTE**：可选组件 `QFluentRibbon::qte`（`qfr_qte`）提供 `QteThemeSource` 适配器，把 Store 快照（7 个基色 + `ribbon.*` 输入度量 + DPI）交给 `ThemeBridge::bind`；应用侧（Volition / MPS Demo / Gallery）只需链接该组件。QFR 只持有这份快照缓存（`qfluentribbon::tokens`）。

**度量**：输入度量由快照覆盖写入。`bar.height` **不在快照内**，由 `RibbonBar::syncBarHeightMetric` 在 polish 时按 `qat.height + tab.height + group.height` 派生。壳层几何按 DPI 比例换算。

**颜色**：`ThemeBridge::bind` 在 `themeChanged` 时调用 `deriveRibbonColors`，从 7 个基色派生 17 个颜色键（不写 `bar.height`、不调用 `seedDefaults`）。`seedDefaults` 仅留给没有 `RibbonThemeSource` 的第三方回退。

| 角色 | 类型 | 默认 / 来源 |
|------|------|-------------|
| `ribbon/bar.height` | metric | `tab.height` + `group.height` |
| `ribbon/tab.height` | metric | 32 |
| `ribbon/group.height` | metric | 88 |
| `ribbon/group.padding` | metric | 6 |
| `ribbon/group.titleHeight` | metric | 18 |
| `ribbon/accent.underline` | metric | 3 |
| `ribbon/border.width` | metric | 1 |
| `ribbon/icon.large` / `medium` / `small` | metric | 32 / 16 / 16 |
| `ribbon/group.height.simplified` | metric | 40 |
| `ribbon/qat.height` | metric | 26 |
| `ribbon/backstage.nav.width` | metric | 180 |
| `ribbon/gallery.item.width` / `height` | metric | 56 / 64 |
| `ribbon/bg` | color | ← `palette/window` |
| `ribbon/qat.bg` | color | ← `palette/window` |
| `ribbon/tab.row.bg` | color | ← `palette/window` |
| `ribbon/panel.bg` | color | ← `palette/surface` |
| `ribbon/border` | color | ← `palette/stroke` |
| `ribbon/fg` / `fg.secondary` | color | ← `palette/text` / `text.tertiary` |
| `ribbon/accent` | color | ← `palette/accent` |
| `ribbon/screentip.bg` / `fg` / `fg.secondary` / `border` | color | ← panel / text / tertiary / stroke |
| `ribbon/backstage.bg` / `nav.bg` / `fg` | color | ← surface / window / text |
| `ribbon/keytip.bg` / `fg` | color | ← accent / `palette/accent.text` |

派生色始终由 Bridge 从基色生成，保证与 palette 一致；壳层在 DPI 变化时重测几何。改 Pack 的 `ribbon/group.height` 后，已 bind 的 `RibbonBar` 经 `polishFromStore → syncBarHeightMetric` 立即更新条高。

### 5.3 换肤

应用侧：

```cpp
qtheme::Engine engine;
engine.apply(&app);
// …
ribbon->polishFromStore(); // 或监听 Store generation / Engine 信号刷新壳
engine.switchPack(QString::fromUtf8(qtheme::kPackFluentDark));
```

本库提供明确的「Store 变更 → 壳重测/重绘」路径，避免各控件私自缓存过期色。

## 6. 模块边界（当前目录）

```text
include/qfluentribbon/
  ribbon_bar.hpp / ribbon_tab.hpp / ribbon_group.hpp / ribbon_window.hpp
  ribbon_tokens.hpp        # 进程内 token 快照缓存（不依赖主题引擎）
  theme_bridge.hpp         # ensureRibbonTokens / bind / notifyTokensChanged
  ribbon_theme_source.hpp  # RibbonThemeSnapshot / RibbonThemeSource（应用侧适配）
  qte_theme_source.hpp     # QteThemeSource（QTE 适配器，可选组件 qfr_qte）
  layout/collapse.hpp      # 缩略规则
  …
src/
  layout/collapse.cpp      # 缩略与行布局算法（可单测）
  ribbon_*.cpp / theme_bridge.cpp / ribbon_tokens.cpp / ribbon_theme_source.cpp
examples/gallery/          # Showcase（经 QFluentRibbon::qte 适配器接入 QTE）
tests/                     # 布局/缩略规则 + 假 RibbonThemeSource 的 bind 覆盖
```

**深模块优先**：缩略规则、组内 item 尺寸选择等纯逻辑放进可测单元，再接到 Widgets。核心库 `qfr_ribbon` 只公开链接 `Qt6::Widgets`；QTE 适配器收敛为可选组件 `qfr_qte`（`QFluentRibbon::qte`），核心库的安装头与运行时依赖仍不含 QTE。

## 7. 构建与依赖（规划）

| 项 | 规划 |
|----|------|
| CMake | 独立工程；选项 `QFR_BUILD_EXAMPLES` / `QFR_BUILD_TESTS` |
| QTE | `find_package(QThemeEngine)` 或 `FetchContent` / 本地 path（开发初期可用 path） |
| Qt | 6.8+ Widgets |
| 平台 | 首期 Windows；布局逻辑保持平台无关 |

## 8. 验收视角

- **皮肤**：切换 QTE light/dark/hc（及 Accent）时，Ribbon 壳与组内原生控件同步变化，无第二套色。
- **交互**：经典模式下 Tab/Group/命令可点；缩略在窄宽度下可演示至少两档。
- **参考**：Showcase 行为可对照 Fluent.Ribbon Showcase（不要求像素一致）。

## 9. 相关文档

| 文档 | 角色 |
|------|------|
| [dev-plan.md](dev-plan.md) | 里程碑与近中期姿态 |
| QTE [architecture](https://github.com/yanxijian/QThemeEngine/blob/main/docs/zh/architecture.md) | 主题引擎权威 |
| Fluent.Ribbon README / docs | 交互参考（外部） |
