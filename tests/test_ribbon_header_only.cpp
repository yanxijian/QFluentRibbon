// Phase 2a umbrella-split acceptance: a consumer that includes ONLY
// qfluentribbon/ribbon.hpp must compile and drive the stable surface
// (window chrome entry points: bar, tabs, groups, QAT, the QAction model,
// the observed ThemeBridge). KeyTip / Gallery / Backstage / ScreenTip are
// deliberately NOT referenced here — they live in ribbon_advanced.hpp.
//
// Also locks the ThemeBridge lifetime contract (the 2b precondition):
// the bar OBSERVES the bridge via QPointer — after the bridge is destroyed,
// themeBridge() returns null and polishFromStore() falls back to the default
// token cache without crashing.
#include "qfluentribbon/qfr_macros.hpp"
#include "qfluentribbon/ribbon.hpp"

#include <QColor>
#include <QString>
#include <QTest>
#include <QVariant>

class RibbonHeaderOnlyTest : public QObject
{
	Q_OBJECT

private slots:
	void stableSurfaceCompilesAndWorks();
	void themeBridgeIsObservedNotOwned();
};

void RibbonHeaderOnlyTest::stableSurfaceCompilesAndWorks()
{
	qfluentribbon::RibbonBar bar;
	QCOMPARE(bar.tabCount(), 0);
	QCOMPARE(bar.currentIndex(), -1);
	QVERIFY(bar.themeBridge() == nullptr);

	auto* home = bar.addTab(QStringLiteral("Home"));
	QVERIFY(home != nullptr);
	QCOMPARE(bar.tabCount(), 1);

	auto* group = home->addGroup(QStringLiteral("Clipboard"));
	QVERIFY(group != nullptr);
	auto* action = group->addAction(QStringLiteral("Paste"));
	QVERIFY(action != nullptr);
	QCOMPARE(group->actions().size(), 1);

	bar.setCurrentIndex(0);
	QCOMPARE(bar.currentIndex(), 0);
	QCOMPARE(bar.tabAt(0), home);
	QVERIFY(bar.quickAccessBar() != nullptr);
	QVERIFY(!bar.isSimplified());
	bar.setSimplified(true);
	QVERIFY(bar.isSimplified());

	// polishFromStore() with no bridge: default token cache path.
	bar.polishFromStore();
}

void RibbonHeaderOnlyTest::themeBridgeIsObservedNotOwned()
{
	qfluentribbon::RibbonBar bar;
	QFR_IGNORE_RESULT(bar.addTab(QStringLiteral("Home")));

	QVERIFY(bar.themeBridge() == nullptr);

	{
		qfluentribbon::ThemeBridge bridge;
		bar.setThemeBridge(&bridge);
		QCOMPARE(bar.themeBridge(), &bridge);

		// Re-polish while the bridge is alive: the observed bridge stays.
		bar.polishFromStore();
		QCOMPARE(bar.themeBridge(), &bridge);

		// The bridge is destroyed FIRST (caller-owned lifetime): the bar must
		// not crash, must report null, and must fall back to the default cache.
	}
	QVERIFY(bar.themeBridge() == nullptr);
	bar.polishFromStore();
	QVERIFY(bar.themeBridge() == nullptr);
}

QTEST_MAIN(RibbonHeaderOnlyTest)
#include "test_ribbon_header_only.moc"
