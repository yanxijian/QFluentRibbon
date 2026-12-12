#include "qfluentribbon/theme_bridge.hpp"

#include "qfluentribbon/ribbon_theme_source.hpp"
#include "qfluentribbon/ribbon_tokens.hpp"
#include "token_table.hpp"

#include <QMutex>

namespace qfluentribbon
{
	// Per-bridge token cache (Phase 2b): one table per ThemeBridge, serialized
	// by its own mutex. The process-global tokens:: store is untouched by the
	// source path — it stays the default cache for bridge-less controls.
	class ThemeBridge::Cache
	{
	public:
		QMutex mutex;
		token_detail::TokenTable table;
	};

	ThemeBridge::ThemeBridge(QObject* parent)
		: QObject(parent)
		// Allocated once here (P2-1 fix): the public read API promises
		// thread-safety, and a lazy first-touch allocation could not honor it.
		, m_cache(std::make_unique<Cache>())
	{
	}

	// Out-of-line: Cache is incomplete in the header, and the implicit
	// destructor would be instantiated in every consumer TU otherwise.
	ThemeBridge::~ThemeBridge() = default;

	ThemeBridge::Cache& ThemeBridge::cache() const
	{
		return *m_cache;
	}

	void ThemeBridge::bind(RibbonThemeSource* source)
	{
		if (m_source == source)
		{
			return;
		}
		if (m_source)
		{
			QObject::disconnect(m_source, nullptr, this, nullptr);
		}
		m_source = source;
		if (m_source)
		{
			QObject::connect(m_source, &RibbonThemeSource::themeChanged, this, &ThemeBridge::onSourceChanged);
			onSourceChanged();
		}
	}

	void ThemeBridge::onSourceChanged()
	{
		if (!m_source)
		{
			return;
		}
		const RibbonThemeSnapshot snap = m_source->snapshot();
		{
			Cache& c = cache();
			QMutexLocker lock(&c.mutex);
			c.table.setDpiScale(snap.dpiScale);
			// Rebind replaces the snapshot (P3-2 fix): drop the previous
			// snapshot's ribbon metric keys first so a smaller key set does
			// not inherit stale values. bar.height is re-derived at polish.
			// The 17 derived colors are always written in full by
			// deriveRibbonColors below.
			c.table.clearMetrics(QStringLiteral("ribbon"));
			for (auto it = snap.metrics.constBegin(); it != snap.metrics.constEnd(); ++it)
			{
				c.table.setMetric(QStringLiteral("ribbon"), it.key(), it.value());
			}
			// Colors only — never seedDefaults (which would write bar.height). RibbonBar
			// derives bar.height from the input metrics at polish time.
			c.table.deriveRibbonColors(snap.window, snap.surface, snap.stroke, snap.text, snap.accent, snap.tertiary, snap.accentText);
		}
		emit ribbonTokensChanged();
	}

	QColor ThemeBridge::color(const QString& group, const QString& role, const QColor& fallback) const
	{
		Cache& c = cache();
		QMutexLocker lock(&c.mutex);
		return c.table.color(group, role, fallback);
	}

	int ThemeBridge::metric(const QString& group, const QString& role, int fallback) const
	{
		Cache& c = cache();
		QMutexLocker lock(&c.mutex);
		return c.table.metric(group, role, fallback);
	}

	int ThemeBridge::scaledMetric(const QString& group, const QString& role, int fallback) const
	{
		Cache& c = cache();
		QMutexLocker lock(&c.mutex);
		return c.table.scaledMetric(group, role, fallback);
	}

	bool ThemeBridge::hasColor(const QString& group, const QString& role) const
	{
		Cache& c = cache();
		QMutexLocker lock(&c.mutex);
		return c.table.hasColor(group, role);
	}

	bool ThemeBridge::hasMetric(const QString& group, const QString& role) const
	{
		Cache& c = cache();
		QMutexLocker lock(&c.mutex);
		return c.table.hasMetric(group, role);
	}

	void ThemeBridge::setMetric(const QString& group, const QString& role, int value)
	{
		{
			Cache& c = cache();
			QMutexLocker lock(&c.mutex);
			c.table.setMetric(group, role, value);
		}
	}

	void ThemeBridge::ensureRibbonTokens(const QColor& window, const QColor& surface, const QColor& stroke, const QColor& text,
										 const QColor& accent, const QColor& tertiary, const QColor& accentText)
	{
		{
			Cache& c = cache();
			QMutexLocker lock(&c.mutex);
			// P2-2 fix: the no-theme-engine path keeps its documented DPI knob.
			// The global scale set through tokens::setDpiScale() is copied in so
			// bridged controls scale exactly like bridge-less ones; without this
			// the bridge stayed at 1.0 forever.
			c.table.setDpiScale(tokens::dpiScale());
			c.table.seedDefaults(window, surface, stroke, text, accent, tertiary, accentText);
		}
		emit ribbonTokensChanged();
	}

	void ThemeBridge::notifyTokensChanged()
	{
		emit ribbonTokensChanged();
	}
} // namespace qfluentribbon
