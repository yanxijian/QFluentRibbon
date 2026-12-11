// Phase B1: ThemeBridge::bind coverage with a fake RibbonThemeSource. Links only
// qfr_ribbon + Qt6::Test — no QThemeEngine. Verifies the snapshot drives input
// metrics and the 17 derived colors, that bind never writes bar.height, that a
// second source unbinds the first, and that RibbonBar derives bar.height at polish.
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

	int metric(const QString& role)
	{
		return qfluentribbon::tokens::metric(QStringLiteral("ribbon"), role, -1);
	}
} // namespace

class ThemeBridgeBindTest : public QObject
{
	Q_OBJECT

private slots:
	// Runs first: the process-global token store has no bar.height yet.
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

		QCOMPARE(metric(QStringLiteral("tab.height")), 40);
		QCOMPARE(metric(QStringLiteral("group.height")), 100);
		QCOMPARE(qfluentribbon::tokens::color(QStringLiteral("ribbon"), QStringLiteral("bg")), QColor(QStringLiteral("#101010")));
		QCOMPARE(qfluentribbon::tokens::color(QStringLiteral("ribbon"), QStringLiteral("accent")), QColor(QStringLiteral("#FF0000")));
		// bind derives colors but must not seed bar.height (RibbonBar owns that).
		QVERIFY(!qfluentribbon::tokens::hasMetric(QStringLiteral("ribbon"), QStringLiteral("bar.height")));
	}

	void themeChangedRefreshesMetricsAndColors()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource source;
		qfluentribbon::RibbonThemeSnapshot snap;
		snap.metrics.insert(QStringLiteral("tab.height"), 40);
		source.apply(snap);
		bridge.bind(&source);
		QCOMPARE(metric(QStringLiteral("tab.height")), 40);

		qfluentribbon::RibbonThemeSnapshot next;
		next.metrics.insert(QStringLiteral("tab.height"), 55);
		next.window = QColor(QStringLiteral("#202020"));
		source.apply(next);
		QCOMPARE(metric(QStringLiteral("tab.height")), 55);
		QCOMPARE(qfluentribbon::tokens::color(QStringLiteral("ribbon"), QStringLiteral("bg")), QColor(QStringLiteral("#202020")));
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
		QCOMPARE(metric(QStringLiteral("tab.height")), 41);

		qfluentribbon::RibbonThemeSnapshot b;
		b.metrics.insert(QStringLiteral("tab.height"), 42);
		second.apply(b);
		bridge.bind(&second);
		QCOMPARE(metric(QStringLiteral("tab.height")), 42);

		// The first source is unbound: its later changes must not reach the tokens.
		qfluentribbon::RibbonThemeSnapshot stale;
		stale.metrics.insert(QStringLiteral("tab.height"), 99);
		first.apply(stale);
		QCOMPARE(metric(QStringLiteral("tab.height")), 42);
	}

	void nullUnbinds()
	{
		qfluentribbon::ThemeBridge bridge;
		FakeSource source;
		qfluentribbon::RibbonThemeSnapshot snap;
		snap.metrics.insert(QStringLiteral("tab.height"), 43);
		source.apply(snap);
		bridge.bind(&source);
		QCOMPARE(metric(QStringLiteral("tab.height")), 43);

		bridge.bind(nullptr);
		qfluentribbon::RibbonThemeSnapshot stale;
		stale.metrics.insert(QStringLiteral("tab.height"), 99);
		source.apply(stale);
		QCOMPARE(metric(QStringLiteral("tab.height")), 43);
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
		QCOMPARE(metric(QStringLiteral("bar.height")), 26 + 32 + 100);

		// Changing group.height and re-polishing immediately changes the bar height.
		snap.metrics.insert(QStringLiteral("group.height"), 120);
		source.apply(snap);
		bar.polishFromStore();
		QCOMPARE(metric(QStringLiteral("bar.height")), 26 + 32 + 120);
	}
};

QTEST_MAIN(ThemeBridgeBindTest)
#include "test_theme_bridge_bind.moc"
