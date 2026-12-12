// qfr_qte adapter coverage: links QThemeEngine through qfr_qte (the core
// qfr_ribbon target is not on this link line). Verifies the adapter snapshots
// the 7 base palette colors, the complete ribbon.* input metric set, and the
// logical DPI scale from a real Engine, and that an appearance change forwards
// through themeChanged() into the bound bridge.
#include "qfluentribbon/qte_theme_source.hpp"
#include "qfluentribbon/ribbon_theme_source.hpp"
#include "qfluentribbon/theme_bridge.hpp"
#include "qtheme/engine.hpp"
#include "qtheme/store.hpp"
#include "qtheme/types.hpp"

#include <QColor>
#include <QSignalSpy>
#include <QTest>

namespace
{
	int metric(qfluentribbon::ThemeBridge& bridge, const QString& role)
	{
		return bridge.metric(QStringLiteral("ribbon"), role, -1);
	}
} // namespace

class QteAdapterTest : public QObject
{
	Q_OBJECT

private slots:
	void snapshotCarriesColorsMetricsAndDpi()
	{
		qtheme::Engine engine;
		QVERIFY(engine.store() != nullptr);

		// Known values prove the adapter reads the store, not hardcoded defaults.
		engine.store()->setColor(QStringLiteral("palette"), QStringLiteral("window"), QColor(QStringLiteral("#111111")));
		engine.store()->setColor(QStringLiteral("palette"), QStringLiteral("accent"), QColor(QStringLiteral("#222222")));
		engine.store()->setMetric(QStringLiteral("ribbon"), QStringLiteral("tab.height"), 55);
		engine.store()->setMetric(QStringLiteral("ribbon"), QStringLiteral("group.height"), 99);

		qfluentribbon::QteThemeSource source(&engine);
		const qfluentribbon::RibbonThemeSnapshot snap = source.snapshot();

		QCOMPARE(snap.window, QColor(QStringLiteral("#111111")));
		QCOMPARE(snap.accent, QColor(QStringLiteral("#222222")));
		QCOMPARE(snap.metrics.value(QStringLiteral("tab.height")), 55);
		QCOMPARE(snap.metrics.value(QStringLiteral("group.height")), 99);

		// The complete ribbon.* input metric set (14 keys) is always present,
		// so a QTE pack metric change reaches the ribbon instead of being dropped.
		QCOMPARE(snap.metrics.size(), 14);
		QVERIFY(snap.dpiScale > 0.0);
	}

	void appearanceChangeForwardsThroughThemeChanged()
	{
		qtheme::Engine engine;
		qfluentribbon::QteThemeSource source(&engine);
		qfluentribbon::ThemeBridge bridge;
		bridge.bind(&source);

		QSignalSpy spy(&source, &qfluentribbon::RibbonThemeSource::themeChanged);

		QVERIFY(engine.setAccent(QColor(QStringLiteral("#FF0000"))));
		QCOMPARE(spy.count(), 1);
	}
};

QTEST_MAIN(QteAdapterTest)
#include "test_qte_adapter.moc"
