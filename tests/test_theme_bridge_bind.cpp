// Phase B1 (updated for 2b): ThemeBridge::bind coverage with a fake
// RibbonThemeSource. Links only qfr_ribbon + Qt6::Test — deliberately no
// find_package(QThemeEngine) here. Verifies that the snapshot drives input
// metrics and the 17 derived colors INTO THE BRIDGE'S OWN CACHE, that bind
// never writes bar.height, that a second source unbinds the first, and that
// RibbonBar derives bar.height at polish.
#include "qfluentribbon/ribbon_bar.hpp"
#include "qfluentribbon/ribbon_theme_source.hpp"
#include "qfluentribbon/ribbon_tokens.hpp"
#include "qfluentribbon/theme_bridge.hpp"

#include <QColor>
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

	int metric(qfluentribbon::ThemeBridge& bridge, const QString& role)
	{
		return bridge.metric(QStringLiteral("ribbon"), role, -1);
	}
} // namespace

class ThemeBridgeBindTest : public QObject
{
	Q_OBJECT

private slots:
	// Runs first: neither the bridge cache nor the global default store has
	// ribbon metrics yet.
	void bindOverwritesMetricsAndColorsWithoutBarHeight()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource source;
		qfluentribbon::RibbonThemeSnapshot snap;
		snap.metrics.insert(QStringLiteral("tab.height"), 40);
		snap.metrics.insert(QStringLiteral("group.height"), 100);
		snap.window = QColor(QStringLiteral("#101010"));
		snap.accent = QColor(QStringLiteral("#FF0000"));
		source.apply(snap);
		bridge.bind(&source);

		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 40);
		QCOMPARE(metric(bridge, QStringLiteral("group.height")), 100);
		QCOMPARE(bridge.color(QStringLiteral("ribbon"), QStringLiteral("bg")), QColor(QStringLiteral("#101010")));
		QCOMPARE(bridge.color(QStringLiteral("ribbon"), QStringLiteral("accent")), QColor(QStringLiteral("#FF0000")));
		// bind derives colors but must not seed bar.height (RibbonBar owns that).
		QVERIFY(!bridge.hasMetric(QStringLiteral("ribbon"), QStringLiteral("bar.height")));

		// Phase 2b: the bridge writes its OWN cache — the process-global
		// default store stays untouched (bridge-less consumers keep defaults).
		QCOMPARE(qfluentribbon::tokens::metric(QStringLiteral("ribbon"), QStringLiteral("tab.height"), -1), -1);
	}

	void themeChangedRefreshesMetricsAndColors()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource source;
		qfluentribbon::RibbonThemeSnapshot snap;
		snap.metrics.insert(QStringLiteral("tab.height"), 40);
		source.apply(snap);
		bridge.bind(&source);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 40);

		qfluentribbon::RibbonThemeSnapshot next;
		next.metrics.insert(QStringLiteral("tab.height"), 55);
		next.window = QColor(QStringLiteral("#202020"));
		source.apply(next);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 55);
		QCOMPARE(bridge.color(QStringLiteral("ribbon"), QStringLiteral("bg")), QColor(QStringLiteral("#202020")));
	}

	void secondSourceUnbindsFirst()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource first;
		FakeSource second;
		qfluentribbon::RibbonThemeSnapshot a;
		a.metrics.insert(QStringLiteral("tab.height"), 41);
		first.apply(a);
		bridge.bind(&first);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 41);

		qfluentribbon::RibbonThemeSnapshot b;
		b.metrics.insert(QStringLiteral("tab.height"), 42);
		second.apply(b);
		bridge.bind(&second);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 42);

		// The first source is unbound: its later changes must not reach the cache.
		qfluentribbon::RibbonThemeSnapshot stale;
		stale.metrics.insert(QStringLiteral("tab.height"), 99);
		first.apply(stale);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 42);
	}

	void nullUnbinds()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource source;
		qfluentribbon::RibbonThemeSnapshot snap;
		snap.metrics.insert(QStringLiteral("tab.height"), 43);
		source.apply(snap);
		bridge.bind(&source);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 43);

		bridge.bind(nullptr);
		qfluentribbon::RibbonThemeSnapshot stale;
		stale.metrics.insert(QStringLiteral("tab.height"), 99);
		source.apply(stale);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 43);
	}

	void ribbonBarDerivesBarHeightFromGroupMetric()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource source;
		qfluentribbon::RibbonThemeSnapshot snap;
		snap.metrics.insert(QStringLiteral("qat.height"), 26);
		snap.metrics.insert(QStringLiteral("tab.height"), 32);
		snap.metrics.insert(QStringLiteral("group.height"), 100);
		source.apply(snap);
		bridge.bind(&source);

		qfluentribbon::RibbonBar bar;
		bar.setThemeBridge(&bridge);
		bar.polishFromStore();
		QCOMPARE(metric(bridge, QStringLiteral("bar.height")), 26 + 32 + 100);
		// The derived height is also the bar's real layout height.
		QCOMPARE(bar.sizeHint().height(), 26 + 32 + 100);

		// Changing group.height and re-polishing immediately changes the bar height.
		snap.metrics.insert(QStringLiteral("group.height"), 120);
		source.apply(snap);
		bar.polishFromStore();
		QCOMPARE(metric(bridge, QStringLiteral("bar.height")), 26 + 32 + 120);
		QCOMPARE(bar.sizeHint().height(), 26 + 32 + 120);
	}

	// Phase 2b fix (P3-2): rebinding replaces the snapshot — keys unique to the
	// previous snapshot must not linger.
	void rebindReplacesSnapshotMetrics()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource first;
		FakeSource second;

		qfluentribbon::RibbonThemeSnapshot a;
		a.metrics.insert(QStringLiteral("tab.height"), 40);
		a.metrics.insert(QStringLiteral("gallery.item.width"), 77);
		first.apply(a);
		bridge.bind(&first);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 40);
		QCOMPARE(metric(bridge, QStringLiteral("gallery.item.width")), 77);

		// Second snapshot has a SMALLER key set.
		qfluentribbon::RibbonThemeSnapshot b;
		b.metrics.insert(QStringLiteral("tab.height"), 50);
		second.apply(b);
		bridge.bind(&second);
		QCOMPARE(metric(bridge, QStringLiteral("tab.height")), 50);
		// The stale key from snapshot A is gone (fallback, not 77).
		QCOMPARE(metric(bridge, QStringLiteral("gallery.item.width")), -1);
	}

	// Phase 2b fix (P2-2): the no-theme-engine path must honor the documented
	// global DPI knob — tokens::setDpiScale() has to reach a bridged control.
	void ensureCopiesGlobalDpiScale()
	{
		qfluentribbon::tokens::setDpiScale(2.0);
		qfluentribbon::ThemeBridge bridge;
		bridge.ensureRibbonTokens();

		// tab.height seeds to 32; the global 2.0 scale doubles the scaled read.
		QCOMPARE(bridge.metric(QStringLiteral("ribbon"), QStringLiteral("tab.height"), -1), 32);
		QCOMPARE(bridge.scaledMetric(QStringLiteral("ribbon"), QStringLiteral("tab.height"), -1), 64);

		// Real layout impact: the bridged bar is twice as tall as a 1.0x one.
		qfluentribbon::RibbonBar bar;
		bar.setThemeBridge(&bridge);
		bar.polishFromStore();
		QCOMPARE(bar.sizeHint().height(), 2 * (26 + 32 + 88));

		// Restore the global scale for the other tests in this binary.
		qfluentribbon::tokens::setDpiScale(1.0);
	}
};

QTEST_MAIN(ThemeBridgeBindTest)
#include "test_theme_bridge_bind.moc"
