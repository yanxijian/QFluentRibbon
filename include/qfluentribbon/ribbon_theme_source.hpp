#ifndef __QFR_RIBBON_THEME_SOURCE_H__
#define __QFR_RIBBON_THEME_SOURCE_H__

#include <QColor>
#include <QHash>
#include <QObject>
#include <QString>
#include <qfluentribbon/qfluentribbon_export.hpp>

namespace qfluentribbon
{
	/// Immutable theme input for the ribbon: the 7 base palette colors, the
	/// ribbon.* input metrics (logical, unscaled), and the DPI scale. Carries no
	/// derived colors and no bar.height — those are produced inside ThemeBridge /
	/// RibbonBar. Independent of any external theme engine.
	struct QFR_EXPORT RibbonThemeSnapshot
	{
		QColor window{QStringLiteral("#F3F3F3")};
		QColor surface{QStringLiteral("#FFFFFF")};
		QColor stroke{QStringLiteral("#D1D1D1")};
		QColor text{QStringLiteral("#1A1A1A")};
		QColor accent{QStringLiteral("#0078D4")};
		QColor tertiary{QStringLiteral("#8D8D8D")};
		QColor accentText{Qt::white};
		qreal dpiScale = 1.0;
		/// ribbon.* input metrics keyed by role (e.g. "tab.height", "group.height").
		/// Never contains "bar.height" (derived by RibbonBar::syncBarHeightMetric).
		QHash<QString, int> metrics;
	};

	/// Abstract theme source the ribbon binds to. Apps (Volition / MPS Demo / QFR
	/// Gallery) subclass this to read their theme engine and emit themeChanged().
	/// The core qfr_ribbon library never links a theme engine through this type.
	class QFR_EXPORT RibbonThemeSource : public QObject
	{
		Q_OBJECT
	public:
		explicit RibbonThemeSource(QObject* parent = nullptr);
		~RibbonThemeSource() override;
		[[nodiscard]] virtual RibbonThemeSnapshot snapshot() const;

	signals:
		void themeChanged();

	protected:
		RibbonThemeSnapshot m_snapshot;
	};
} // namespace qfluentribbon

#endif // __QFR_RIBBON_THEME_SOURCE_H__
