#ifndef __QFR_THEME_BRIDGE_H__
#define __QFR_THEME_BRIDGE_H__

#include <QColor>
#include <QObject>
#include <QString>
#include <qfluentribbon/qfluentribbon_export.hpp>

#include <memory>

class QMutex;

namespace qfluentribbon
{
	class RibbonThemeSource;

	/// Owns notification for ribbon chrome when tokens change.
	/// Does not depend on any external theme engine.
	///
	/// Phase 2b read model: this bridge holds its OWN token cache. Controls
	/// attached via setThemeBridge() read it through color()/metric()/
	/// scaledMetric(); the process-global qfluentribbon::tokens:: store serves
	/// ONLY bridge-less controls — global writes never reach a bridged
	/// control. Use bind(RibbonThemeSource) for theme-engine apps, or
	/// ensureRibbonTokens() for apps without one.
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
		~ThemeBridge() override;

		/// Bind a theme source (single source of truth). On themeChanged the
		/// snapshot REPLACES the ribbon metric keys of this bridge's cache (a
		/// smaller key set does not inherit the previous snapshot's keys —
		/// P3-2) and deriveRibbonColors refreshes the 17 color keys, then
		/// ribbonTokensChanged fires. bind never calls seedDefaults (which
		/// would write bar.height). A second source unbinds the first; nullptr
		/// unbinds. Snapshots should carry a complete ribbon metric key set.
		void bind(RibbonThemeSource* source);

		/// Read the per-bridge cache (thread-safe). Controls attached to this
		/// bridge resolve their tokens here; unattached controls fall back to
		/// the process-global tokens:: default cache.
		[[nodiscard]] QColor color(const QString& group, const QString& role, const QColor& fallback = {}) const;
		[[nodiscard]] int metric(const QString& group, const QString& role, int fallback = 0) const;
		[[nodiscard]] int scaledMetric(const QString& group, const QString& role, int fallback = 0) const;
		[[nodiscard]] bool hasColor(const QString& group, const QString& role) const;
		[[nodiscard]] bool hasMetric(const QString& group, const QString& role) const;
		/// Write into the per-bridge cache (thread-safe). Reserved for
		/// attached controls deriving their own keys (RibbonBar writes
		/// ribbon/bar.height here); the theme source path writes through bind().
		void setMetric(const QString& group, const QString& role, int value);

		/// Seed built-in defaults INTO THIS BRIDGE's cache and emit. The
		/// current global DPI scale (tokens::setDpiScale) is copied in first,
		/// so bridged controls scale like bridge-less ones. Seeds only this
		/// bridge: the process-global store is untouched, and global writes
		/// (e.g. tokens::setColor) do NOT reach a bridged control.
		void ensureRibbonTokens(const QColor& window = QColor(QStringLiteral("#F3F3F3")),
								const QColor& surface = QColor(QStringLiteral("#FFFFFF")),
								const QColor& stroke = QColor(QStringLiteral("#D1D1D1")),
								const QColor& text = QColor(QStringLiteral("#1A1A1A")),
								const QColor& accent = QColor(QStringLiteral("#0078D4")),
								const QColor& tertiary = QColor(QStringLiteral("#8D8D8D")), const QColor& accentText = QColor(Qt::white));

		/// Emit ribbonTokensChanged ONLY. Attached controls re-polish from
		/// THIS bridge's cache — nothing is copied from the global store. Use
		/// it after writing this bridge's cache directly (e.g. setMetric); the
		/// pre-2b "global tokens:: writer + notify" flow no longer exists.
		void notifyTokensChanged();

	signals:
		void ribbonTokensChanged();

	private slots:
		void onSourceChanged();

	private:
		RibbonThemeSource* m_source = nullptr;
		class Cache;
		/// Lazily allocated per-bridge token table (see theme_bridge.cpp).
		mutable std::unique_ptr<Cache> m_cache;
		Cache& cache() const;
	};
} // namespace qfluentribbon

#endif // __QFR_THEME_BRIDGE_H__
