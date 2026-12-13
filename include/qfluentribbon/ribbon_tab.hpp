#ifndef __QFR_RIBBON_TAB_H__
#define __QFR_RIBBON_TAB_H__

#include <QList>
#include <QPointer>
#include <QString>
#include <QWidget>
#include <qfluentribbon/qfluentribbon_export.hpp>

class QResizeEvent;
class QShowEvent;

namespace qfluentribbon
{
	class RibbonGroup;
	class ThemeBridge;

	/// One ribbon page: horizontal row of RibbonGroup widgets.
	class QFR_EXPORT RibbonTab final : public QWidget
	{
		Q_OBJECT
	public:
		explicit RibbonTab(const QString& title, QWidget* parent = nullptr);

		void setTitle(const QString& title);
		[[nodiscard]] QString title() const
		{
			return m_title;
		}

		/// KeyTip prefix shown on the tab strip while Alt KeyTips are active.
		void setKeyTipPrefix(const QString& prefix);
		[[nodiscard]] QString keyTipPrefix() const
		{
			return m_keyTipPrefix;
		}

		void setThemeBridge(ThemeBridge* bridge);
		[[nodiscard]] RibbonGroup* addGroup(const QString& title);
		[[nodiscard]] QList<RibbonGroup*> groups() const
		{
			return m_groups;
		}

		void setSimplified(bool simplified);
		[[nodiscard]] bool isSimplified() const
		{
			return m_simplified;
		}

		void applyCollapse(int availableWidth);

	public slots:
		void polishFromStore();

	protected:
		void resizeEvent(QResizeEvent* event) override;
		void showEvent(QShowEvent* event) override;

	private:
		void relayout();

		/// Observed, never owned: auto-nulls when the bridge is destroyed (2a-tail).
		QPointer<ThemeBridge> m_bridge;
		QString m_title;
		QString m_keyTipPrefix;
		QList<RibbonGroup*> m_groups;
		bool m_simplified = false;
	};
} // namespace qfluentribbon

#endif // __QFR_RIBBON_TAB_H__
