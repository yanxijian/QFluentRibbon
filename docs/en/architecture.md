# QFluentRibbon architecture

<!-- translated-from: docs/zh/architecture.md sha256:3a5311e11816 -->

> **中文主文档**：[../zh/architecture.md](../zh/architecture.md)  
> Canonical text is Chinese; this is a synced summary.  
> **Updated**: 2026-12-13 (single theme source: RibbonThemeSource / ThemeBridge::bind; core lib does not link QTE; adapter converged into the optional qfr_qte component)

## Goal

Office-like Ribbon on **Qt Widgets**:

- Structure/interaction inspired by Fluent.Ribbon / MSDN Ribbon guidance.
- **Appearance & skinning owned by QTE** (shared ThemeStore with the rest of the app).
- Suitable for standalone desktop apps — no pre-refactor for a specific host product.

## Non-goals

- Porting Fluent.Ribbon code (WPF).
- A second theme engine or Ribbon-private QSS.
- Pixel-matching WinUI / Web Fluent tokens.
- Shipping full Office surface in one milestone (QAT / Backstage / KeyTip are phased).

## Layers

```text
App → QFluentRibbon shell (layout, collapse, commands)
    → Prefer native QToolButton/QMenu (QThemeStyle)
    → Owner-draw chrome via qtheme::api when needed
    → QThemeEngine (Engine / Store / Style)
```

## Theme contract

- After `Engine::apply`, Ribbon and content share one store.
- No `setStyleSheet` as the theme channel for the shell.
- **SSOT is the QTE ThemeStore.** The core `qfr_ribbon` library does **not** link QTE. The
  optional `qfr_qte` component (`QFluentRibbon::qte`) provides `QteThemeSource`, which passes a
  snapshot (7 base colors + `ribbon.*` input metrics + DPI) to `ThemeBridge::bind`; apps
  (Volition / MPS Demo / Gallery) just link that component. QFR holds only the snapshot cache
  (`qfluentribbon::tokens`).
- `bind` calls `deriveRibbonColors` (17 color keys from the 7 base colors) on `themeChanged`;
  it never calls `seedDefaults` and never writes `bar.height`. `RibbonBar::syncBarHeightMetric`
  derives `bar.height` at polish time. `seedDefaults` remains the fallback for third parties
  without a `RibbonThemeSource`.

## See also

[dev-plan.md](dev-plan.md) for milestones.
