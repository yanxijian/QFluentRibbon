#ifndef __QFR_RIBBON_H__
#define __QFR_RIBBON_H__

// Stable application entry set (Phase 2a umbrella split): window, bar, tabs,
// groups, the quick-access bar, and the QAction command model, plus the
// theme bridge the bar observes. Applications normally need only this header.
// Advanced pieces (KeyTip, Gallery, Backstage, ScreenTip, the collapse sizing
// functions) live in ribbon_advanced.hpp; the full legacy umbrella remains
// qfluentribbon.hpp.

#include "qfluentribbon/quick_access_bar.hpp"
#include "qfluentribbon/ribbon_bar.hpp"
#include "qfluentribbon/ribbon_group.hpp"
#include "qfluentribbon/ribbon_tab.hpp"
#include "qfluentribbon/ribbon_types.hpp"
#include "qfluentribbon/ribbon_window.hpp"
#include "qfluentribbon/theme_bridge.hpp"

#endif // __QFR_RIBBON_H__
