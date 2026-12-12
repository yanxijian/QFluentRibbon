#ifndef __QFR_QTE_THEME_SOURCE_H__
#define __QFR_QTE_THEME_SOURCE_H__

#include "qfluentribbon/ribbon_theme_source.hpp"

namespace qtheme
{
	class Engine;
}

namespace qfluentribbon
{
	/// Optional QThemeEngine adapter (installed component QFluentRibbon::qte).
	///
	/// QThemeEngine is the single source of truth: this RibbonThemeSource
	/// snapshots the engine's 7 base palette colors, the complete ribbon.*
	/// input metric set, and the logical DPI scale, and forwards every engine
	/// appearance change (pack / accent / color scheme / DPI) as themeChanged()
	/// for ThemeBridge::bind. Lives in the separate qfr_qte target, which links
	/// QThemeEngine; the core qfr_ribbon library never links QTE through it.
	class QteThemeSource final : public RibbonThemeSource
	{
		Q_OBJECT
	public:
		explicit QteThemeSource(qtheme::Engine* engine, QObject* parent = nullptr);

		[[nodiscard]] RibbonThemeSnapshot snapshot() const override;

	private:
		qtheme::Engine* m_engine = nullptr;
	};
} // namespace qfluentribbon

#endif // __QFR_QTE_THEME_SOURCE_H__
