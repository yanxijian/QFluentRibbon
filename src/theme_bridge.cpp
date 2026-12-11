#include "qfluentribbon/theme_bridge.hpp"

#include "qfluentribbon/ribbon_theme_source.hpp"
#include "qfluentribbon/ribbon_tokens.hpp"

namespace qfluentribbon
{
	ThemeBridge::ThemeBridge(QObject* parent)
		: QObject(parent)
	{
	}

	void ThemeBridge::bind(RibbonThemeSource* source)
	{
		if (m_source == source)
		{
			return;
		}
		if (m_source)
		{
			QObject::disconnect(m_source, nullptr, this, nullptr);
		}
		m_source = source;
		if (m_source)
		{
			QObject::connect(m_source, &RibbonThemeSource::themeChanged, this, &ThemeBridge::onSourceChanged);
			onSourceChanged();
		}
	}

	void ThemeBridge::onSourceChanged()
	{
		if (!m_source)
		{
			return;
		}
		const RibbonThemeSnapshot snap = m_source->snapshot();
		tokens::setDpiScale(snap.dpiScale);
		for (auto it = snap.metrics.constBegin(); it != snap.metrics.constEnd(); ++it)
		{
			tokens::setMetric(QStringLiteral("ribbon"), it.key(), it.value());
		}
		// Colors only — never seedDefaults (which would write bar.height). RibbonBar
		// derives bar.height from the input metrics at polish time.
		tokens::deriveRibbonColors(snap.window, snap.surface, snap.stroke, snap.text, snap.accent, snap.tertiary, snap.accentText);
		emit ribbonTokensChanged();
	}

	void ThemeBridge::ensureRibbonTokens(const QColor& window, const QColor& surface, const QColor& stroke, const QColor& text,
										 const QColor& accent, const QColor& tertiary, const QColor& accentText)
	{
		tokens::seedDefaults(window, surface, stroke, text, accent, tertiary, accentText);
		emit ribbonTokensChanged();
	}

	void ThemeBridge::notifyTokensChanged()
	{
		emit ribbonTokensChanged();
	}
} // namespace qfluentribbon
