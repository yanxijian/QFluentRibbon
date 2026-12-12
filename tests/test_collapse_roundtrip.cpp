// Phase 0 lock: fixed-width round-trip collapse behavior of RibbonBar.
//
// Shrinks a RibbonBar from a wide width to a narrow one and back, offscreen
// with a pinned DPI scale, and asserts:
//   1. the uniform collapse tier is monotonic while shrinking (Large -> Medium
//      -> Small, never back up) and monotonic again while expanding;
//   2. the round trip ends on the same tier it started from;
//   3. the total number of LayoutRequest events delivered inside the bar's
//      widget tree stays below a fixed upper bound — a collapse/layout loop
//      would either blow the budget or hang the test (ctest TIMEOUT guards
//      the hang case).
//
// No pixel golden images are involved; this is a behavior bound, not a
// rendering comparison.
#include "qfluentribbon/ribbon_bar.hpp"
#include "qfluentribbon/ribbon_group.hpp"
#include "qfluentribbon/ribbon_tab.hpp"
#include "qfluentribbon/ribbon_types.hpp"

#include <QEvent>
#include <QObject>
#include <QTest>
#include <QWidget>

namespace
{
	class LayoutRequestCounter : public QObject
	{
	public:
		explicit LayoutRequestCounter(QWidget* root)
			: m_root(root)
		{
			qApp->installEventFilter(this);
		}

		~LayoutRequestCounter() override
		{
			qApp->removeEventFilter(this);
		}

		[[nodiscard]] int count() const
		{
			return m_count;
		}

	private:
		bool eventFilter(QObject* watched, QEvent* event) override
		{
			if (event->type() == QEvent::LayoutRequest && isInsideRoot(watched))
			{
				++m_count;
			}
			return QObject::eventFilter(watched, event);
		}

		[[nodiscard]] bool isInsideRoot(QObject* watched) const
		{
			const auto* widget = qobject_cast<const QWidget*>(watched);
			if (!widget)
			{
				return false;
			}
			return widget == m_root || m_root->isAncestorOf(const_cast<QWidget*>(widget));
		}

		QWidget* m_root = nullptr;
		int m_count = 0;
	};
} // namespace

class CollapseRoundTripTest : public QObject
{
	Q_OBJECT

private slots:
	void widthRoundTripKeepsTiersMonotonicAndBoundsLayoutRequests();

private:
	int m_lastTierDuringShrink = static_cast<int>(qfluentribbon::RibbonItemSize::Large);
	int m_lastTierDuringExpand = static_cast<int>(qfluentribbon::RibbonItemSize::Small);
};

void CollapseRoundTripTest::widthRoundTripKeepsTiersMonotonicAndBoundsLayoutRequests()
{
	qfluentribbon::RibbonBar bar;
	auto* tab = bar.addTab(QStringLiteral("Home"));
	// Enough actions per group that the three tiers have clearly different
	// widths (see RibbonGroup::widthHints: large/medium/small differ).
	for (int g = 0; g < 6; ++g)
	{
		auto* group = tab->addGroup(QStringLiteral("Group %1").arg(g + 1));
		for (int a = 0; a < 5; ++a)
		{
			(void)group->addAction(QStringLiteral("Action %1").arg(a + 1));
		}
	}
	// Note on tiers with action-only groups: RibbonGroup::widthHints() computes
	// large = 12 + 60*n, medium = 12 + 72*n, small = 12 + 36*n per group, so the
	// Medium tier is WIDER than Large and is skipped when shrinking; the round
	// trip exercises Large <-> Small (the reachable tiers for real groups).
	// 6 groups x 5 actions: Large sum = 1872, Medium sum = 2232, Small sum = 1152.
	bar.resize(2000, bar.sizeHint().height());
	bar.show();

	// Uniform tier of the tab (Large=0, Medium=1, Small=2); reports uniformity
	// through the out-param because QVERIFY cannot return from an int lambda.
	const auto tierOf = [tab](bool* uniform) -> int
	{
		const QList<qfluentribbon::RibbonGroup*> groups = tab->groups();
		if (groups.isEmpty())
		{
			*uniform = false;
			return -1;
		}
		int tier = static_cast<int>(groups.first()->itemSize());
		*uniform = true;
		for (const qfluentribbon::RibbonGroup* group : groups)
		{
			if (static_cast<int>(group->itemSize()) != tier)
			{
				*uniform = false;
			}
		}
		return tier;
	};

	const auto settle = []()
	{
		// Two passes so posted LayoutRequest / resize deliveries settle.
		qApp->processEvents();
		qApp->processEvents();
	};

	settle();
	bool uniform = false;
	int tier = tierOf(&uniform);
	QVERIFY2(uniform, "tab must have at least one group and a uniform tier");
	QCOMPARE(tier, static_cast<int>(qfluentribbon::RibbonItemSize::Large));

	LayoutRequestCounter counter(&bar);

	// Shrinking phase: tier may only go down (ordinal up: Large=0 .. Small=2).
	QList<int> widths;
	for (int w = 1950; w >= 700; w -= 50)
	{
		widths << w;
	}
	for (int w : widths)
	{
		bar.resize(w, bar.sizeHint().height());
		settle();
		tier = tierOf(&uniform);
		QVERIFY(uniform);
		QVERIFY2(
			tier >= m_lastTierDuringShrink,
			qPrintable(QStringLiteral("tier went UP while shrinking at width %1: %2 -> %3").arg(w).arg(m_lastTierDuringShrink).arg(tier)));
		m_lastTierDuringShrink = tier;
	}
	QVERIFY(m_lastTierDuringShrink >= static_cast<int>(qfluentribbon::RibbonItemSize::Small));

	// Expanding phase: tier may only go back up.
	for (int w = 750; w <= 2000; w += 50)
	{
		bar.resize(w, bar.sizeHint().height());
		settle();
		tier = tierOf(&uniform);
		QVERIFY(uniform);
		QVERIFY2(tier <= m_lastTierDuringExpand,
				 qPrintable(
					 QStringLiteral("tier went DOWN while expanding at width %1: %2 -> %3").arg(w).arg(m_lastTierDuringExpand).arg(tier)));
		m_lastTierDuringExpand = tier;
	}

	// Round trip ends where it started.
	tier = tierOf(&uniform);
	QVERIFY(uniform);
	QCOMPARE(tier, static_cast<int>(qfluentribbon::RibbonItemSize::Large));

	// Layout churn budget: a collapse loop would blow this (or hang, which the
	// ctest TIMEOUT property catches). 62 resize steps -> generous flat budget.
	QVERIFY2(counter.count() <= 300,
			 qPrintable(QStringLiteral("LayoutRequest explosion inside RibbonBar: %1 events").arg(counter.count())));
}

QTEST_MAIN(CollapseRoundTripTest)
#include "test_collapse_roundtrip.moc"
