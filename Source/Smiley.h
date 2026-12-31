#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "S303AssetsBinaryData.h"

// Melting smiley sticker. The SVG's Drawable reports 0x0 bounds (JUCE does not
// derive size from viewBox), so the fixed viewBox 300x370 is used for aspect.
// Rendered once to a cached 2x image (rebuilt only on size change), mouse-
// transparent, rotated -4deg, with a silhouette drop shadow painted in code.
class Smiley : public juce::Component
{
public:
    Smiley()
    {
        setInterceptsMouseClicks (false, false);
        setOpaque (false);
        rebuild();
    }

    void resized() override
    {
        const int targetH = stickerPixelHeight() * 2;   // 2x
        if (targetH != cachedH) { cachedH = targetH; rebuild(); }
    }

    void paint (juce::Graphics& g) override
    {
        if (image.isNull()) return;
        const float sh = (float) stickerPixelHeight();
        const float sw = sh * (300.0f / 370.0f);
        const int x = juce::roundToInt ((float) getWidth() * 0.5f - sw * 0.5f);
        const int y = juce::roundToInt ((float) getHeight() * 0.5f - sh * 0.5f);

        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::rotation (-4.0f * juce::MathConstants<float>::pi / 180.0f,
                                                          (float) getWidth() * 0.5f, (float) getHeight() * 0.5f));

        // silhouette shadow: black with the sticker's alpha, offset, translucent
        g.setOpacity (0.30f);
        g.drawImage (shadow, { (float) (x + 3), (float) (y + 5), sw, sh });
        g.setOpacity (0.12f);
        g.drawImage (shadow, { (float) (x + 6), (float) (y + 8), sw, sh });
        g.setOpacity (1.0f);

        g.drawImage (image, { (float) x, (float) y, sw, sh });
    }

private:
    int stickerPixelHeight() const { return getHeight() > 20 ? getHeight() - 20 : 110; }   // leave room for shadow

    void rebuild()
    {
        const int targetH = cachedH > 0 ? cachedH : 220;
        auto svg = juce::String (reinterpret_cast<const char*> (S303Assets::smiley_melt_sticker_svg),
                                 (size_t) S303Assets::smiley_melt_sticker_svgSize);
        auto xml = juce::XmlDocument::parse (svg);
        if (xml == nullptr) return;
        auto d = juce::Drawable::createFromSVG (*xml);
        if (d == nullptr) return;
        const int w = juce::roundToInt (300.0f / 370.0f * (float) targetH);   // fixed viewBox aspect
        image = juce::Image (juce::Image::ARGB, w, targetH, true);
        juce::Graphics g (image);
        g.fillAll (juce::Colours::transparentBlack);
        d->drawWithin (g, { 0.0f, 0.0f, (float) w, (float) targetH }, juce::RectanglePlacement::stretchToFit, 1.0f);

        // black silhouette from the alpha channel
        shadow = juce::Image (juce::Image::ARGB, w, targetH, true);
        for (int y = 0; y < targetH; ++y)
            for (int x = 0; x < w; ++x)
                shadow.setPixelAt (x, y, juce::Colour (0xff000000).withAlpha (image.getPixelAt (x, y).getAlpha()));
    }

    juce::Image image, shadow;
    int cachedH = 0;
};