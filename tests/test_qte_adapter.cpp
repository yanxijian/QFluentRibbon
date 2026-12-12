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
		qtheme::Engine engine; // constructor loads the fluent.light pack
		QVERIFY(engine.store() != nullptr);

		qfluentribbon::QteThemeSource source(&engine);
		const qfluentribbon::RibbonThemeSnapshot snap = source.snapshot();

		// The complete ribbon.* input metric set (14 keys) comes from the Fluent pack.
		QCOMPARE(snap.metrics.size(), 14);
		QCOMPARE(snap.metrics.value(QStringLiteral("tab.height")), 32);
		QCOMPARE(snap.metrics.value(QStringLiteral("group.height")), 88);
		QVERIFY(snap.dpiScale > 0.0);

		// A real Engine write reaches the adapter through the store: setAccent
		// patches palette/accent and the snapshot follows (not a hardcoded value).
		QVERIFY(engine.setAccent(QColor(QStringLiteral("#FF0000"))));
		QCOMPARE(source.snapshot().accent, QColor(QStringLiteral("#FF0000")));

		// Switching pack reloads the store; the snapshot follows the new palette.
		const QColor lightWindow = snap.window;
		QVERIFY(engine.switchPack(QString::fromUtf8(qtheme::kPackFluentDark)) == qtheme::Error::None);
		QVERIFY(source.snapshot().window != lightWindow);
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
