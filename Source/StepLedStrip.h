#pragma once

#include "SkinManager.h"

// Live playhead strip: one LED per visible step, positioned by column centres.
// Kept from the S-116 port; C2 restyles it. Repaints only itself.
class StepLedStrip : public juce::Component
{
public:
    StepLedStrip() { setInterceptsMouseClicks (false, false); setOpaque (false); }

    void setColumns (std::vector<int> centresX, int ledWidth)
    {
        centres = std::move (centresX); ledW = ledWidth; repaint();
    }

    void setActive (int index)
    {
        if (index != active) { active = index; repaint(); }
    }

    int getActive() const { return active; }
    const std::vector<int>& getColumns() const { return centres; }

    void paint (juce::Graphics& g) override
    {
        const auto& t = S116::skin().theme();
        const float cy = (float) getHeight() * 0.5f;
        for (int i = 0; i < (int) centres.size(); ++i)
        {
            const bool on = (i == active);
            const juce::Rectangle<float> led ((float) centres[(size_t) i] - (float) ledW * 0.5f,
                                              cy - 2.0f, (float) ledW, 4.0f);
            if (on)
            {
                g.setColour (t.ledOn.withAlpha (0.12f)); g.fillRoundedRectangle (led.expanded (5.0f, 4.0f), 4.0f);
                g.setColour (t.ledOn.withAlpha (0.22f)); g.fillRoundedRectangle (led.expanded (2.5f, 2.0f), 3.0f);
            }
            g.setColour (on ? t.ledOn : t.ledOff);
            g.fillRoundedRectangle (led, 2.0f);
            if (on)
            {
                // bright LED with a white core (playhead)
                juce::Rectangle<float> core (led.getX() + led.getWidth() * 0.3f,
                                             led.getY() + led.getHeight() * 0.3f,
                                             led.getWidth() * 0.4f, led.getHeight() * 0.4f);
                g.setColour (juce::Colours::white.withAlpha (0.9f));
                g.fillRoundedRectangle (core, 1.5f);
            }
            else
            {
                g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.fillRect (led.getX() + 1.0f, led.getY(), led.getWidth() - 2.0f, 1.0f);
            }
        }
    }

    void lookAndFeelChanged() override { repaint(); }

private:
    std::vector<int> centres;
    int ledW = 28, active = -1;
};