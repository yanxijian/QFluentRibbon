#ifndef __QFR_GALLERY_QTE_SYNC_H__
#define __QFR_GALLERY_QTE_SYNC_H__

#include "qfluentribbon/ribbon_theme_source.hpp"

namespace qtheme
{
	class Engine;
}

/// Gallery adapter: QThemeEngine is the single source of truth. This is a
/// RibbonThemeSource bound via ThemeBridge::bind — it no longer calls
/// ensureRibbonTokens. Links QTE here in the Gallery; the core qfr_ribbon library
/// never links QTE. Third parties without QTE still use ensureRibbonTokens.
class GalleryQteSync final : public qfluentribbon::RibbonThemeSource
{
	Q_OBJECT
public:
	explicit GalleryQteSync(qtheme::Engine* engine, QObject* parent = nullptr);
	[[nodiscard]] qfluentribbon::RibbonThemeSnapshot snapshot() const override;

private:
	qtheme::Engine* m_engine = nullptr;
};

#endif // __QFR_GALLERY_QTE_SYNC_H__
