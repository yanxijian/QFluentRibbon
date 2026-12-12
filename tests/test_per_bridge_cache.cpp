// Phase 2b hard gate: per-bridge token caches. Two RibbonBars bound to two
// ThemeBridges with different snapshots must not cross-contaminate: changing
// one source's colors repolishes only that bar. A bridge-less control keeps
// reading the process-global default cache (tokens::), and a bridged control
// ignores global writes. Links only qfr_ribbon + Qt6::Test (no QThemeEngine).
#include "qfluentribbon/ribbon_bar.hpp"
#include "qfluentribbon/ribbon_gallery.hpp"
#include "qfluentribbon/ribbon_group.hpp"
#include "qfluentribbon/ribbon_tab.hpp"
#include "qfluentribbon/ribbon_theme_source.hpp"
#include "qfluentribbon/ribbon_tokens.hpp"
#include "qfluentribbon/theme_bridge.hpp"

#include <QColor>
#include <QPalette>
#include <QTest>

namespace
{
	class FakeSource : public qfluentribbon::RibbonThemeSource
	{
	public:
		void apply(const qfluentribbon::RibbonThemeSnapshot& snapshot)
		{
			m_snapshot = snapshot;
			emit themeChanged();
		}
	};

	QColor barWindow(const qfluentribbon::RibbonBar& bar)
	{
		// polishFromStore() writes the resolved ribbon bg into Window.
		return bar.palette().color(QPalette::Window);
	}
} // namespace

class PerBridgeCacheTest : public QObject
{
	Q_OBJECT

private slots:
	// THE 2b acceptance: two bars, two bridges, two snapshots — changing one
	// source's colors must leave the other bar untouched.
	void twoBarsDoNotCrossContaminate();
	// Bridge-less controls read the default cache; bridged controls ignore it.
	void bridgelessBarReadsDefaultCacheOnly();
	// Metrics and DPI scale are per-bridge too.
	void metricsAndDpiArePerBridge();
	// Light routing coverage beyond the bar itself: groups (via bar -> tab ->
	// group propagation) and galleries (direct) resolve their own bridge.
	void groupsAndGalleriesReadTheirOwnBridge();

private:
	qfluentribbon::RibbonThemeSnapshot snapshotWith(const QColor& window, const QColor& accent, int tabHeight, qreal dpi);
};

qfluentribbon::RibbonThemeSnapshot PerBridgeCacheTest::snapshotWith(const QColor& window, const QColor& accent, int tabHeight, qreal dpi)
{
	qfluentribbon::RibbonThemeSnapshot snap;
	snap.window = window;
	snap.accent = accent;
	snap.dpiScale = dpi;
	snap.metrics.insert(QStringLiteral("qat.height"), 26);
	snap.metrics.insert(QStringLiteral("tab.height"), tabHeight);
	snap.metrics.insert(QStringLiteral("group.height"), 88);
	return snap;
}

void PerBridgeCacheTest::twoBarsDoNotCrossContaminate()
{
	FakeSource sourceA;
	FakeSource sourceB;
	sourceA.apply(snapshotWith(QColor(QStringLiteral("#101010")), QColor(QStringLiteral("#FF0000")), 32, 1.0));
	sourceB.apply(snapshotWith(QColor(QStringLiteral("#F0F0F0")), QColor(QStringLiteral("#00AA00")), 44, 1.0));

	qfluentribbon::ThemeBridge bridgeA;
	qfluentribbon::ThemeBridge bridgeB;
	bridgeA.bind(&sourceA);
	bridgeB.bind(&sourceB);

	qfluentribbon::RibbonBar barA;
	qfluentribbon::RibbonBar barB;
	barA.setThemeBridge(&bridgeA);
	barB.setThemeBridge(&bridgeB);
	barA.polishFromStore();
	barB.polishFromStore();

	// Each bar carries its own snapshot's colors.
	QCOMPARE(barWindow(barA), QColor(QStringLiteral("#101010")));
	QCOMPARE(barWindow(barB), QColor(QStringLiteral("#F0F0F0")));
	QCOMPARE(bridgeA.color(QStringLiteral("ribbon"), QStringLiteral("accent")), QColor(QStringLiteral("#FF0000")));
	QCOMPARE(bridgeB.color(QStringLiteral("ribbon"), QStringLiteral("accent")), QColor(QStringLiteral("#00AA00")));

	// Change source A's colors: only bar A follows. THE gate.
	sourceA.apply(snapshotWith(QColor(QStringLiteral("#303030")), QColor(QStringLiteral("#0000FF")), 32, 1.0));
	QCOMPARE(barWindow(barA), QColor(QStringLiteral("#303030")));
	QCOMPARE(barWindow(barB), QColor(QStringLiteral("#F0F0F0")));
	QCOMPARE(bridgeB.color(QStringLiteral("ribbon"), QStringLiteral("accent")), QColor(QStringLiteral("#00AA00")));

	// ... and vice versa.
	sourceB.apply(snapshotWith(QColor(QStringLiteral("#E0E0E0")), QColor(QStringLiteral("#AA00AA")), 44, 1.0));
	QCOMPARE(barWindow(barA), QColor(QStringLiteral("#303030")));
	QCOMPARE(barWindow(barB), QColor(QStringLiteral("#E0E0E0")));
}

void PerBridgeCacheTest::bridgelessBarReadsDefaultCacheOnly()
{
	// A bridge-less bar reads the process-global default cache (empty here):
	// reads fall back to the caller-provided palette color, exactly as pre-2b.
	QCOMPARE(qfluentribbon::tokens::color(QStringLiteral("ribbon"), QStringLiteral("bg"), QColor(QStringLiteral("#DDDDDD"))),
			 QColor(QStringLiteral("#DDDDDD")));
	qfluentribbon::RibbonBar plain;
	const QColor plainBefore = plain.palette().color(QPalette::Window);
	plain.polishFromStore();
	QCOMPARE(barWindow(plain), plainBefore);

	// Global writes repolish the bridge-less bar...
	qfluentribbon::tokens::setColor(QStringLiteral("ribbon"), QStringLiteral("bg"), QColor(QStringLiteral("#CDCDCD")));
	plain.polishFromStore();
	QCOMPARE(barWindow(plain), QColor(QStringLiteral("#CDCDCD")));

	// ... but never leak into a bridged bar.
	FakeSource source;
	source.apply(snapshotWith(QColor(QStringLiteral("#101010")), QColor(QStringLiteral("#FF0000")), 32, 1.0));
	qfluentribbon::ThemeBridge bridge;
	bridge.bind(&source);
	qfluentribbon::RibbonBar bridged;
	bridged.setThemeBridge(&bridge);
	bridged.polishFromStore();
	QCOMPARE(barWindow(bridged), QColor(QStringLiteral("#101010")));

	qfluentribbon::tokens::setColor(QStringLiteral("ribbon"), QStringLiteral("bg"), QColor(QStringLiteral("#BDBDBD")));
	bridged.polishFromStore();
	QCOMPARE(barWindow(bridged), QColor(QStringLiteral("#101010")));
}

void PerBridgeCacheTest::metricsAndDpiArePerBridge()
{
	FakeSource sourceA;
	FakeSource sourceB;
	sourceA.apply(snapshotWith(QColor(QStringLiteral("#101010")), QColor(QStringLiteral("#FF0000")), 30, 1.0));
	sourceB.apply(snapshotWith(QColor(QStringLiteral("#F0F0F0")), QColor(QStringLiteral("#00AA00")), 50, 2.0));

	qfluentribbon::ThemeBridge bridgeA;
	qfluentribbon::ThemeBridge bridgeB;
	bridgeA.bind(&sourceA);
	bridgeB.bind(&sourceB);

	// Metrics resolve per bridge...
	QCOMPARE(bridgeA.metric(QStringLiteral("ribbon"), QStringLiteral("tab.height"), -1), 30);
	QCOMPARE(bridgeB.metric(QStringLiteral("ribbon"), QStringLiteral("tab.height"), -1), 50);
	// ... and so does the DPI-scaled read (2.0 doubles the logical value).
	QCOMPARE(bridgeB.scaledMetric(QStringLiteral("ribbon"), QStringLiteral("tab.height"), -1), 100);

	// Real layout impact: bar B is taller than bar A.
	qfluentribbon::RibbonBar barA;
	qfluentribbon::RibbonBar barB;
	barA.setThemeBridge(&bridgeA);
	barB.setThemeBridge(&bridgeB);
	barA.polishFromStore();
	barB.polishFromStore();
	QVERIFY(barB.sizeHint().height() > barA.sizeHint().height());
}

void PerBridgeCacheTest::groupsAndGalleriesReadTheirOwnBridge()
{
	FakeSource sourceA;
	FakeSource sourceB;
	qfluentribbon::RibbonThemeSnapshot snapA = snapshotWith(QColor(QStringLiteral("#101010")), QColor(QStringLiteral("#FF0000")), 32, 1.0);
	snapA.metrics.insert(QStringLiteral("icon.large"), 32);
	snapA.metrics.insert(QStringLiteral("gallery.item.width"), 56);
	sourceA.apply(snapA);
	qfluentribbon::RibbonThemeSnapshot snapB = snapshotWith(QColor(QStringLiteral("#F0F0F0")), QColor(QStringLiteral("#00AA00")), 32, 1.0);
	snapB.metrics.insert(QStringLiteral("icon.large"), 16);
	snapB.metrics.insert(QStringLiteral("gallery.item.width"), 112);
	sourceB.apply(snapB);

	qfluentribbon::ThemeBridge bridgeA;
	qfluentribbon::ThemeBridge bridgeB;
	bridgeA.bind(&sourceA);
	bridgeB.bind(&sourceB);

	// Groups: bar -> tab -> group propagation with different icon sizes.
	qfluentribbon::RibbonBar barA;
	qfluentribbon::RibbonBar barB;
	barA.setThemeBridge(&bridgeA);
	barB.setThemeBridge(&bridgeB);
	auto* tabA = barA.addTab(QStringLiteral("Home"));
	auto* tabB = barB.addTab(QStringLiteral("Home"));
	(void)tabA->addGroup(QStringLiteral("G"))->addAction(QStringLiteral("Action"));
	(void)tabB->addGroup(QStringLiteral("G"))->addAction(QStringLiteral("Action"));
	barA.polishFromStore();
	barB.polishFromStore();
	// icon.large drives the group width hints: A (32) is wider than B (16).
	QVERIFY(tabA->groups().first()->sizeHint().width() > tabB->groups().first()->sizeHint().width());

	// Galleries: direct bridge attachment with different item widths.
	qfluentribbon::RibbonGallery galleryA;
	qfluentribbon::RibbonGallery galleryB;
	galleryA.setThemeBridge(&bridgeA);
	galleryB.setThemeBridge(&bridgeB);
	galleryA.polishFromStore();
	galleryB.polishFromStore();
	QVERIFY(galleryB.sizeHint().width() > galleryA.sizeHint().width());
}

QTEST_MAIN(PerBridgeCacheTest)
#include "test_per_bridge_cache.moc"
