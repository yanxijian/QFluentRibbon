#include "qfluentribbon/ribbon_tokens.hpp"

#include "token_table.hpp"

#include <QMutex>
#include <QtGlobal>

namespace qfluentribbon::tokens
{
	namespace
	{
		// Process-global DEFAULT cache (Phase 2b): the read entry for bridge-less
		// controls and third-party code via tokens::. Behavior is identical to
		// the pre-2b static table; ThemeBridge-bound controls read their own
		// bridge's cache instead.
		struct Store
		{
			QMutex mutex;
			token_detail::TokenTable table;
		};

		Store& store()
		{
			static Store s;
			return s;
		}
	} // namespace

	QColor color(const QString& group, const QString& role, const QColor& fallback)
	{
		QMutexLocker lock(&store().mutex);
		return store().table.color(group, role, fallback);
	}

	int metric(const QString& group, const QString& role, int fallback)
	{
		QMutexLocker lock(&store().mutex);
		return store().table.metric(group, role, fallback);
	}

	int scaledMetric(const QString& group, const QString& role, int fallback)
	{
		QMutexLocker lock(&store().mutex);
		return store().table.scaledMetric(group, role, fallback);
	}

	void setColor(const QString& group, const QString& role, const QColor& value)
	{
		QMutexLocker lock(&store().mutex);
		store().table.setColor(group, role, value);
	}

	void setMetric(const QString& group, const QString& role, int value)
	{
		QMutexLocker lock(&store().mutex);
		store().table.setMetric(group, role, value);
	}

	bool hasColor(const QString& group, const QString& role)
	{
		QMutexLocker lock(&store().mutex);
		return store().table.hasColor(group, role);
	}

	bool hasMetric(const QString& group, const QString& role)
	{
		QMutexLocker lock(&store().mutex);
		return store().table.hasMetric(group, role);
	}

	void setDpiScale(qreal scale)
	{
		QMutexLocker lock(&store().mutex);
		store().table.setDpiScale(scale);
	}

	qreal dpiScale()
	{
		QMutexLocker lock(&store().mutex);
		return store().table.dpi;
	}

	void seedDefaults(const QColor& window, const QColor& surface, const QColor& stroke, const QColor& text, const QColor& accent,
					  const QColor& tertiary, const QColor& accentText)
	{
		QMutexLocker lock(&store().mutex);
		store().table.seedDefaults(window, surface, stroke, text, accent, tertiary, accentText);
	}

	void deriveRibbonColors(const QColor& window, const QColor& surface, const QColor& stroke, const QColor& text, const QColor& accent,
							const QColor& tertiary, const QColor& accentText)
	{
		QMutexLocker lock(&store().mutex);
		store().table.deriveRibbonColors(window, surface, stroke, text, accent, tertiary, accentText);
	}
} // namespace qfluentribbon::tokens
