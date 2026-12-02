#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "S303AssetsBinaryData.h"

// Melting smiley sticker: SVG rendered once to a cached 2x image, rebuilt only on
// resize/scale change. Mouse-transparent. Soft drop shadow painted in code.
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
        const int targetH = getHeight() * 2;   // 2x
        if (targetH != cachedH) { cachedH = targetH; rebuild(); }
    }

    void paint (juce::Graphics& g) override
    {
        if (image.isNull()) return;
        const int h = getHeight();
        const int w = juce::roundToInt ((float) image.getWidth() / (float) image.getHeight() * (float) h);
        const float scale = (float) h / (float) image.getHeight();
        const int dw = juce::roundToInt ((float) image.getWidth() * scale);
        const int dh = h;
        const int x = (getWidth() - dw) / 2;
        const int y = (getHeight() - dh) / 2;

        // soft drop shadow (painted in code, no SVG filters)
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRect (x + 3, y + 5, dw, dh);
        g.setColour (juce::Colours::black.withAlpha (0.15f));
        g.fillRect (x + 6, y + 8, dw, dh);

        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::rotation (-4.0f * juce::MathConstants<float>::pi / 180.0f,
                                                          (float) getWidth() * 0.5f, (float) getHeight() * 0.5f));
        g.drawImageAt (image, (float) x, (float) y);
    }

private:
    void rebuild()
    {
        const int targetH = cachedH > 0 ? cachedH : 220;
        auto svg = juce::String (reinterpret_cast<const char*> (S303Assets::smiley_melt_sticker_svg),
                                 (size_t) S303Assets::smiley_melt_sticker_svgSize);
        auto xml = juce::XmlDocument::parse (svg);
        if (xml == nullptr) return;
        auto d = juce::Drawable::createFromSVG (*xml);
        if (d == nullptr) return;
        const int w = juce::roundToInt ((float) d->getWidth() / (float) d->getHeight() * (float) targetH);
        image = juce::Image (juce::Image::ARGB, w, targetH, true);
        juce::Graphics g (image);
        g.fillAll (juce::Colours::transparentBlack);
        d->drawWithin (g, { 0.0f, 0.0f, (float) w, (float) targetH }, juce::RectanglePlacement::stretchToFit, 1.0f);
    }

    juce::Image image;
    int cachedH = 0;
};