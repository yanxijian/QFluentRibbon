#include "qfluentribbon/ribbon_theme_source.hpp"

namespace qfluentribbon
{
	RibbonThemeSource::RibbonThemeSource(QObject* parent)
		: QObject(parent)
	{
	}

	RibbonThemeSource::~RibbonThemeSource() = default;

	RibbonThemeSnapshot RibbonThemeSource::snapshot() const
	{
		return m_snapshot;
	}
} // namespace qfluentribbon
