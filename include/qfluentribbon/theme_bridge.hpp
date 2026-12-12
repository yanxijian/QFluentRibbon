#ifndef __QFR_THEME_BRIDGE_H__
#define __QFR_THEME_BRIDGE_H__

#include <QColor>
#include <QObject>
#include <qfluentribbon/qfluentribbon_export.hpp>

namespace qfluentribbon
{
	class RibbonThemeSource;

	/// Owns notification for ribbon chrome when tokens change.
	/// Does not depend on any external theme engine; apps (e.g. Gallery) seed
	/// qfluentribbon::tokens then call ensureRibbonTokens() / notifyTokensChanged().
	///
	/// Lifetime (Phase 2a, precondition for the 2b per-bridge cache): the
	/// CALLER guarantees the bridge outlives every RibbonBar it is attached to.
	/// Bars observe the bridge through a QPointer and never own or delete it;
	/// a bridge destroyed first leaves bar->themeBridge() null and the bar
	/// reads the default token cache on the next polish.
	class QFR_EXPORT ThemeBridge final : public QObject
	{
		Q_OBJECT
	public:
		explicit ThemeBridge(QObject* parent = nullptr);

		/// Bind a theme source (single source of truth). On themeChanged the snapshot
		/// overwrites the ribbon.* input metrics and deriveRibbonColors refreshes the
		/// 17 color keys, then ribbonTokensChanged fires. bind never calls seedDefaults
		/// (which would write bar.height). A second source unbinds the first; nullptr
		/// unbinds. Apps without a theme engine keep using ensureRibbonTokens().
		void bind(RibbonThemeSource* source);

		/// Seed built-in defaults into the local token store (using optional palette colors) and emit.
		void ensureRibbonTokens(const QColor& window = QColor(QStringLiteral("#F3F3F3")),
								const QColor& surface = QColor(QStringLiteral("#FFFFFF")),
								const QColor& stroke = QColor(QStringLiteral("#D1D1D1")),
								const QColor& text = QColor(QStringLiteral("#1A1A1A")),
								const QColor& accent = QColor(QStringLiteral("#0078D4")),
								const QColor& tertiary = QColor(QStringLiteral("#8D8D8D")), const QColor& accentText = QColor(Qt::white));

		/// Emit ribbonTokensChanged after an external writer updated qfluentribbon::tokens.
		void notifyTokensChanged();

	signals:
		void ribbonTokensChanged();

	private slots:
		void onSourceChanged();

	private:
		RibbonThemeSource* m_source = nullptr;
	};
} // namespace qfluentribbon

#endif // __QFR_THEME_BRIDGE_H__
