#ifndef __QFR_SRC_BRIDGE_READ_H__
#define __QFR_SRC_BRIDGE_READ_H__

// Internal (Phase 2b): token read routing for themed controls. A control
// attached to a ThemeBridge reads the bridge's per-bridge cache; a control
// without one falls back to the process-global default cache (tokens::),
// which is byte-identical to the pre-2b static table behavior.

#include "qfluentribbon/ribbon_tokens.hpp"
#include "qfluentribbon/theme_bridge.hpp"

namespace qfluentribbon::bridge_detail
{
	[[nodiscard]] inline QColor color(const ThemeBridge* bridge, const QString& group, const QString& role, const QColor& fallback)
	{
		return bridge ? bridge->color(group, role, fallback) : tokens::color(group, role, fallback);
	}

	[[nodiscard]] inline int metric(const ThemeBridge* bridge, const QString& group, const QString& role, int fallback)
	{
		return bridge ? bridge->metric(group, role, fallback) : tokens::metric(group, role, fallback);
	}

	[[nodiscard]] inline int scaledMetric(const ThemeBridge* bridge, const QString& group, const QString& role, int fallback)
	{
		return bridge ? bridge->scaledMetric(group, role, fallback) : tokens::scaledMetric(group, role, fallback);
	}
} // namespace qfluentribbon::bridge_detail

#endif // __QFR_SRC_BRIDGE_READ_H__
