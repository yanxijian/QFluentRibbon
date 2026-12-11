#include "qte_sync.hpp"

#include "qtheme/api.hpp"
#include "qtheme/engine.hpp"
#include "qtheme/store.hpp"
#include "qtheme/types.hpp"

#include <QColor>

GalleryQteSync::GalleryQteSync(qtheme::Engine* engine, QObject* parent)
	: qfluentribbon::RibbonThemeSource(parent)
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

qfluentribbon::RibbonThemeSnapshot GalleryQteSync::snapshot() const
{
	qfluentribbon::RibbonThemeSnapshot snap;
	snap.dpiScale = qtheme::api::dpiScale();
	if (!m_engine || !m_engine->store())
	{
		return snap;
	}
	qtheme::ThemeStore* store = m_engine->store();
	auto pick = [store](const QString& role, const QColor& fallback) -> QColor
	{
		const qtheme::ColorValue cv = store->color(QStringLiteral("palette"), role, fallback);
		return cv.ok ? cv.value : fallback;
	};
	snap.window = pick(QStringLiteral("window"), QColor(QStringLiteral("#F3F3F3")));
	snap.surface = pick(QStringLiteral("surface"), QColor(QStringLiteral("#FFFFFF")));
	snap.stroke = pick(QStringLiteral("stroke"), QColor(QStringLiteral("#D1D1D1")));
	snap.text = pick(QStringLiteral("text"), QColor(QStringLiteral("#1A1A1A")));
	snap.accent = pick(QStringLiteral("accent"), QColor(QStringLiteral("#0078D4")));
	snap.tertiary = pick(QStringLiteral("text.tertiary"), QColor(QStringLiteral("#8D8D8D")));
	snap.accentText = pick(QStringLiteral("accent.text"), QColor(Qt::white));

	auto metric = [store](const QString& role, int fallback) -> int
	{
		return store->metric(QStringLiteral("ribbon"), role, fallback);
	};
	snap.metrics.insert(QStringLiteral("tab.height"), metric(QStringLiteral("tab.height"), 32));
	snap.metrics.insert(QStringLiteral("group.height"), metric(QStringLiteral("group.height"), 88));
	snap.metrics.insert(QStringLiteral("group.padding"), metric(QStringLiteral("group.padding"), 6));
	snap.metrics.insert(QStringLiteral("group.titleHeight"), metric(QStringLiteral("group.titleHeight"), 18));
	snap.metrics.insert(QStringLiteral("border.width"), metric(QStringLiteral("border.width"), 1));
	snap.metrics.insert(QStringLiteral("accent.underline"), metric(QStringLiteral("accent.underline"), 3));
	snap.metrics.insert(QStringLiteral("icon.large"), metric(QStringLiteral("icon.large"), 32));
	snap.metrics.insert(QStringLiteral("icon.medium"), metric(QStringLiteral("icon.medium"), 16));
	snap.metrics.insert(QStringLiteral("icon.small"), metric(QStringLiteral("icon.small"), 16));
	snap.metrics.insert(QStringLiteral("group.height.simplified"), metric(QStringLiteral("group.height.simplified"), 40));
	snap.metrics.insert(QStringLiteral("qat.height"), metric(QStringLiteral("qat.height"), 26));
	snap.metrics.insert(QStringLiteral("backstage.nav.width"), metric(QStringLiteral("backstage.nav.width"), 180));
	snap.metrics.insert(QStringLiteral("gallery.item.width"), metric(QStringLiteral("gallery.item.width"), 56));
	snap.metrics.insert(QStringLiteral("gallery.item.height"), metric(QStringLiteral("gallery.item.height"), 64));
	return snap;
}
