#ifndef __QFR_RIBBON_GROUP_H__
#define __QFR_RIBBON_GROUP_H__

#include "qfluentribbon/layout/collapse.hpp"
#include "qfluentribbon/ribbon_types.hpp"

#include <QList>
#include <QPointer>
#include <QString>
#include <QWidget>
#include <qfluentribbon/qfluentribbon_export.hpp>

class QAction;
class QActionGroup;
class QPaintEvent;
class QResizeEvent;
class QToolButton;

namespace qfluentribbon
{
	class ThemeBridge;

	/// One labeled group of QAction-backed tool buttons (Large / Medium / Small).
	class QFR_EXPORT RibbonGroup final : public QWidget
	{
		Q_OBJECT
	public:
		explicit RibbonGroup(const QString& title, QWidget* parent = nullptr);
		~RibbonGroup() override;

		void setTitle(const QString& title);
		[[nodiscard]] QString title() const
		{
			return m_title;
		}

		void setThemeBridge(ThemeBridge* bridge);
		[[nodiscard]] QAction* addAction(QAction* action);
		[[nodiscard]] QAction* addAction(const QString& text);
		/// Detach without deleting; also invoked automatically when the action dies.
		bool removeAction(QAction* action);
		/// Optional custom content (e.g. RibbonGallery) laid out after command buttons.
		void addWidget(QWidget* widget);
		[[nodiscard]] QList<QAction*> actions() const
		{
			return m_actions;
		}

		void setItemSize(RibbonItemSize size);
		[[nodiscard]] RibbonItemSize itemSize() const
		{
			return m_itemSize;
		}

		void setSimplified(bool simplified);
		[[nodiscard]] bool isSimplified() const
		{
			return m_simplified;
		}

		/// Office-style dialog launcher in the group title band (bottom-right).
		void setDialogLauncher(QAction* action);
		[[nodiscard]] QAction* dialogLauncher() const
		{
			return m_launcherAction;
		}

		/// Put checkable actions into an exclusive QActionGroup (created on demand).
		/// Survives simplified ↔ classic rebuilds because check state lives on QAction.
		void setExclusiveActions(const QList<QAction*>& actions);
		[[nodiscard]] QActionGroup* exclusiveActionGroup() const
		{
			return m_exclusiveGroup;
		}

		[[nodiscard]] layout::GroupWidthHints widthHints() const;
		[[nodiscard]] QSize sizeHint() const override;
		[[nodiscard]] QSize minimumSizeHint() const override;

	public slots:
		void polishFromStore();

	signals:
		void dialogLauncherClicked();

	protected:
		void paintEvent(QPaintEvent* event) override;
		void resizeEvent(QResizeEvent* event) override;

	private:
		void rebuildButtons();
		void ensureLauncherButton();
		void relayoutButtons();
		void applyButtonStyle(QToolButton* button) const;
		[[nodiscard]] bool actionHasIcon(const QToolButton* button) const;
		[[nodiscard]] int titleBandHeight() const;
		[[nodiscard]] int contentHeight() const;
		[[nodiscard]] int launcherReserve() const;

		/// Observed, never owned: auto-nulls when the bridge is destroyed (2a-tail).
		QPointer<ThemeBridge> m_bridge;
		QString m_title;
		RibbonItemSize m_itemSize = RibbonItemSize::Large;
		bool m_simplified = false;
		QList<QAction*> m_actions;
		QList<QToolButton*> m_buttons;
		QList<QWidget*> m_extraWidgets;
		QAction* m_launcherAction = nullptr;
		QMetaObject::Connection m_launcherConn;
		QToolButton* m_launcherButton = nullptr;
		QActionGroup* m_exclusiveGroup = nullptr;
	};
} // namespace qfluentribbon

#endif // __QFR_RIBBON_GROUP_H__
