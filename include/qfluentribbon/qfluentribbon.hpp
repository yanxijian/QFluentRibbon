#ifndef __QFR_QFLUENTRIBBON_H__
#define __QFR_QFLUENTRIBBON_H__

// Compatibility umbrella (Phase 2a): everything the historical umbrella
// exposed, now assembled from the split entry sets. Prefer including the
// narrow ribbon.hpp (stable application surface) or ribbon_advanced.hpp
// (KeyTip / Gallery / Backstage / ScreenTip / collapse functions) directly;
// this header keeps existing consumers compiling unchanged.

#include "qfluentribbon/ribbon.hpp"
#include "qfluentribbon/ribbon_advanced.hpp"
#include "qfluentribbon/ribbon_tokens.hpp"

#include <qfluentribbon/qfluentribbon_export.hpp>

#endif // __QFR_QFLUENTRIBBON_H__
