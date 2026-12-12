#include "qfluentribbon/qte_theme_source.hpp"

#include "qtheme/engine.hpp"
#include "qtheme/store.hpp"
#include "qtheme/types.hpp"

#include <QColor>

namespace qfluentribbon
{
	namespace
	{
		QColor pick(const qtheme::ThemeStore* store, const QString& role, const QColor& fallback)
		{
			if (!store)
			{
				return fallback;
			}
			const qtheme::ColorValue cv = store->color(QStringLiteral("palette"), role, fallback);
			return cv.ok ? cv.value : fallback;
		}

		int metric(const qtheme::ThemeStore* store, const QString& role, int fallback)
		{
			if (!store)
			{
				return fallback;
			}
			return store->metric(QStringLiteral("ribbon"), role, fallback);
		}
	} // namespace

	QteThemeSource::QteThemeSource(qtheme::Engine* engine, QObject* parent)
		: RibbonThemeSource(parent)
		, m_engine(engine)
	{
		if (!m_engine)
		{
			return;
		}
		connect(m_engine, &qtheme::Engine::packChanged, this,
				[this]()
				{
					emit themeChanged();
				});
		connect(m_engine, &qtheme::Engine::accentChanged, this,
				[this]()
				{
					emit themeChanged();
				});
		connect(m_engine, &qtheme::Engine::colorSchemeChanged, this,
				[this]()
				{
					emit themeChanged();
				});
		connect(m_engine, &qtheme::Engine::dpiScaleChanged, this,
				[this]()
				{
					emit themeChanged();
				});
	}

	RibbonThemeSnapshot QteThemeSource::snapshot() const
	{
		RibbonThemeSnapshot snap;
		const qtheme::ThemeStore* store = m_engine ? m_engine->store() : nullptr;

		// Logical DPI scale from this engine's style (1.0 = 96 DPI). Reads the
		// bound engine, not the process-global api:: facade, so one adapter
		// never leaks another engine's scale.
		snap.dpiScale = 1.0;
		if (m_engine && m_engine->style())
		{
			snap.dpiScale = m_engine->style()->dpiScale();
		}

		snap.window = pick(store, QStringLiteral("window"), QColor(QStringLiteral("#F3F3F3")));
		snap.surface = pick(store, QStringLiteral("surface"), QColor(QStringLiteral("#FFFFFF")));
		snap.stroke = pick(store, QStringLiteral("stroke"), QColor(QStringLiteral("#D1D1D1")));
		snap.text = pick(store, QStringLiteral("text"), QColor(QStringLiteral("#1A1A1A")));
		snap.accent = pick(store, QStringLiteral("accent"), QColor(QStringLiteral("#0078D4")));
		snap.tertiary = pick(store, QStringLiteral("text.tertiary"), QColor(QStringLiteral("#8D8D8D")));
		snap.accentText = pick(store, QStringLiteral("accent.text"), QColor(Qt::white));

		// Complete ribbon.* input metric set (14 keys) — matches the QTE Fluent
		// pack contract, so a pack metric change reaches the ribbon unchanged.
		snap.metrics.insert(QStringLiteral("tab.height"), metric(store, QStringLiteral("tab.height"), 32));
		snap.metrics.insert(QStringLiteral("group.height"), metric(store, QStringLiteral("group.height"), 88));
		snap.metrics.insert(QStringLiteral("group.padding"), metric(store, QStringLiteral("group.padding"), 6));
		snap.metrics.insert(QStringLiteral("group.titleHeight"), metric(store, QStringLiteral("group.titleHeight"), 18));
		snap.metrics.insert(QStringLiteral("border.width"), metric(store, QStringLiteral("border.width"), 1));
		snap.metrics.insert(QStringLiteral("accent.underline"), metric(store, QStringLiteral("accent.underline"), 3));
		snap.metrics.insert(QStringLiteral("icon.large"), metric(store, QStringLiteral("icon.large"), 32));
		snap.metrics.insert(QStringLiteral("icon.medium"), metric(store, QStringLiteral("icon.medium"), 16));
		snap.metrics.insert(QStringLiteral("icon.small"), metric(store, QStringLiteral("icon.small"), 16));
		snap.metrics.insert(QStringLiteral("group.height.simplified"), metric(store, QStringLiteral("group.height.simplified"), 40));
		snap.metrics.insert(QStringLiteral("qat.height"), metric(store, QStringLiteral("qat.height"), 26));
		snap.metrics.insert(QStringLiteral("backstage.nav.width"), metric(store, QStringLiteral("backstage.nav.width"), 180));
		snap.metrics.insert(QStringLiteral("gallery.item.width"), metric(store, QStringLiteral("gallery.item.width"), 56));
		snap.metrics.insert(QStringLiteral("gallery.item.height"), metric(store, QStringLiteral("gallery.item.height"), 64));
		return snap;
	}
} // namespace qfluentribbon
