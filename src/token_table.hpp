#ifndef __QFR_SRC_TOKEN_TABLE_H__
#define __QFR_SRC_TOKEN_TABLE_H__

// Internal (Phase 2b): the token table both the process-global default cache
// (ribbon_tokens.cpp) and every ThemeBridge's per-bridge cache are built on.
// No locking here - the owners serialize access.

#include <QColor>
#include <QHash>
#include <QString>
#include <QtGlobal>

namespace qfluentribbon::token_detail
{
	struct TokenTable
	{
		QHash<QString, QColor> colors;
		QHash<QString, int> metrics;
		qreal dpi = 1.0;

		[[nodiscard]] static QString key(const QString& group, const QString& role)
		{
			return group + QLatin1Char('/') + role;
		}

		[[nodiscard]] QColor color(const QString& group, const QString& role, const QColor& fallback) const
		{
			const auto it = colors.constFind(key(group, role));
			return it == colors.constEnd() ? fallback : *it;
		}

		[[nodiscard]] int metric(const QString& group, const QString& role, int fallback) const
		{
			const auto it = metrics.constFind(key(group, role));
			return it == metrics.constEnd() ? fallback : *it;
		}

		[[nodiscard]] int scaledMetric(const QString& group, const QString& role, int fallback) const
		{
			return qRound(static_cast<qreal>(metric(group, role, fallback)) * dpi);
		}

		void setColor(const QString& group, const QString& role, const QColor& value)
		{
			colors.insert(key(group, role), value);
		}

		void setMetric(const QString& group, const QString& role, int value)
		{
			metrics.insert(key(group, role), value);
		}

		/// Drop every metric of one group (used when a rebind replaces a
		/// snapshot: a smaller key set must not inherit stale keys).
		void clearMetrics(const QString& group)
		{
			const QString prefix = group + QLatin1Char('/');
			for (auto it = metrics.begin(); it != metrics.end();)
			{
				if (it.key().startsWith(prefix))
				{
					it = metrics.erase(it);
				}
				else
				{
					++it;
				}
			}
		}

		[[nodiscard]] bool hasColor(const QString& group, const QString& role) const
		{
			return colors.contains(key(group, role));
		}

		[[nodiscard]] bool hasMetric(const QString& group, const QString& role) const
		{
			return metrics.contains(key(group, role));
		}

		void setDpiScale(qreal scale)
		{
			dpi = scale > 0.0 ? scale : 1.0;
		}

		/// Seed built-in Fluent ribbon metrics/colors when keys are missing; refresh
		/// chrome colors from palette roles. Mirrors tokens::seedDefaults exactly.
		void seedDefaults(const QColor& window, const QColor& surface, const QColor& stroke, const QColor& text, const QColor& accent,
						  const QColor& tertiary, const QColor& accentText)
		{
			const QString ribbon = QStringLiteral("ribbon");
			auto setMetricIfAbsent = [this, &ribbon](const QString& role, int value)
			{
				if (!hasMetric(ribbon, role))
				{
					setMetric(ribbon, role, value);
				}
			};

			setMetricIfAbsent(QStringLiteral("tab.height"), 32);
			setMetricIfAbsent(QStringLiteral("group.height"), 88);
			setMetricIfAbsent(QStringLiteral("group.padding"), 6);
			setMetricIfAbsent(QStringLiteral("group.titleHeight"), 18);
			setMetricIfAbsent(QStringLiteral("border.width"), 1);
			setMetricIfAbsent(QStringLiteral("accent.underline"), 3);
			setMetricIfAbsent(QStringLiteral("icon.large"), 32);
			setMetricIfAbsent(QStringLiteral("icon.medium"), 16);
			setMetricIfAbsent(QStringLiteral("icon.small"), 16);
			setMetricIfAbsent(QStringLiteral("group.height.simplified"), 40);
			setMetricIfAbsent(QStringLiteral("qat.height"), 26);
			setMetricIfAbsent(QStringLiteral("backstage.nav.width"), 180);
			setMetricIfAbsent(QStringLiteral("gallery.item.width"), 56);
			setMetricIfAbsent(QStringLiteral("gallery.item.height"), 64);

			setMetric(ribbon, QStringLiteral("bar.height"),
					  metric(ribbon, QStringLiteral("qat.height"), 26) + metric(ribbon, QStringLiteral("tab.height"), 32)
						  + metric(ribbon, QStringLiteral("group.height"), 88));

			deriveRibbonColors(window, surface, stroke, text, accent, tertiary, accentText);
		}

		/// Write the 17 derived ribbon color keys from the 7 base palette colors.
		/// Does NOT seed metrics and does NOT write bar.height.
		void deriveRibbonColors(const QColor& window, const QColor& surface, const QColor& stroke, const QColor& text, const QColor& accent,
								const QColor& tertiary, const QColor& accentText)
		{
			const QString ribbon = QStringLiteral("ribbon");
			setColor(ribbon, QStringLiteral("bg"), window);
			setColor(ribbon, QStringLiteral("tab.row.bg"), window);
			setColor(ribbon, QStringLiteral("panel.bg"), surface);
			setColor(ribbon, QStringLiteral("border"), stroke);
			setColor(ribbon, QStringLiteral("fg"), text);
			setColor(ribbon, QStringLiteral("fg.secondary"), tertiary);
			setColor(ribbon, QStringLiteral("accent"), accent);
			setColor(ribbon, QStringLiteral("screentip.bg"), surface);
			setColor(ribbon, QStringLiteral("screentip.fg"), text);
			setColor(ribbon, QStringLiteral("screentip.fg.secondary"), tertiary);
			setColor(ribbon, QStringLiteral("screentip.border"), stroke);
			setColor(ribbon, QStringLiteral("qat.bg"), window);
			setColor(ribbon, QStringLiteral("backstage.bg"), surface);
			setColor(ribbon, QStringLiteral("backstage.nav.bg"), window);
			setColor(ribbon, QStringLiteral("backstage.fg"), text);
			setColor(ribbon, QStringLiteral("keytip.bg"), accent);
			setColor(ribbon, QStringLiteral("keytip.fg"), accentText);
		}
	};
} // namespace qfluentribbon::token_detail

#endif // __QFR_SRC_TOKEN_TABLE_H__
