#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_core/juce_core.h>

#include "S116Theme.h"
#include "SkinManager.h"
#include "SilverLookAndFeel.h"
#include "S116Widgets.h"
#include "S116Layout.h"

#include "BinaryData.h"

using namespace S116;

class DummyProcessor : public juce::AudioProcessor
{
public:
    DummyProcessor() : juce::AudioProcessor (BusesProperties()) {}
    const juce::String getName() const override { return "Dummy"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

static juce::AudioProcessorValueTreeState::ParameterLayout createParams()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("knob", "Knob", 0.0f, 1.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("mode", "Mode", juce::StringArray { "A", "B", "C" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterBool> ("toggle", "Toggle", false));
    return { params.begin(), params.end() };
}

class MainComponent : public juce::Component
{
public:
    MainComponent (juce::AudioProcessorValueTreeState& apvts)
        : panel ("PANEL"),
          knob (apvts, "knob", "KNOB"),
          bigKnob (apvts, "knob", "BIG", KnobCell::Options { KnobCell::Size::Big }),
          momentary ("MOM", false),
          toggle ("TOG", true),
          combo (apvts, "mode", "MODE"),
          lcd ()
    {
        lcd.setLines ({ "LCD TEST", "1.00" });
        addAndMakeVisible (chassis);
        addAndMakeVisible (header);
        addAndMakeVisible (panel);
        addAndMakeVisible (knob);
        addAndMakeVisible (bigKnob);
        addAndMakeVisible (momentary);
        addAndMakeVisible (toggle);
        addAndMakeVisible (combo);
        addAndMakeVisible (lcd);
        addAndMakeVisible (scope);
        scope.setLabels ("TEST CRT // RED", "ZOOM 1.00x");
        setSize (900, 700);
    }

    void resized() override
    {
        chassis.setBounds (getLocalBounds());
        header.setBounds (36, 14, getWidth() - 72, 72);
        panel.setBounds (36, 100, getWidth() - 72, getHeight() - 140);
        auto a = panel.getContentArea();
        knob.setBounds (a.getX(), a.getY(), 120, knob.getIdealHeight());
        bigKnob.setBounds (a.getX() + 140, a.getY(), 140, bigKnob.getIdealHeight());
        momentary.setBounds (buttonBoundsFromFace ({ a.getX() + 300, a.getY() + 10, 100, 34 }));
        toggle.setBounds (buttonBoundsFromFace ({ a.getX() + 300, a.getY() + 60, 100, 34 }));
        combo.setBounds (a.getX() + 420, a.getY(), 180, 52);
        lcd.setBounds (a.getX() + 420, a.getY() + 70, 180, 60);
        scope.setBounds (a.getX() + 620, a.getY(), 220, 220);
    }

private:
    ChassisBackground chassis;
    HeaderBar header;
    SectionPanel panel;
    KnobCell knob;
    KnobCell bigKnob;
    LedButton momentary;
    LedButton toggle;
    LabelledCombo combo;
    LcdText lcd;
    CrtScopeFrame scope;
};

int main()
{
    juce::ScopedJuceInitialiser_GUI init;

    auto barlow = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedBold_ttf,
                                                           BinaryData::BarlowCondensedBold_ttfSize);
    auto mono = juce::Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf,
                                                         BinaryData::ShareTechMonoRegular_ttfSize);
    S116::skin().setTypefaces (barlow, mono);

    DummyProcessor processor;
    juce::AudioProcessorValueTreeState apvts (processor, nullptr, "PARAMS", createParams());

    MainComponent comp (apvts);
    juce::DocumentWindow window ("s116-ui-test", juce::Colours::black, juce::DocumentWindow::allButtons);
    window.setContentNonOwned (&comp, true);
    window.setSize (900, 700);
    window.setVisible (true);

   #if S116_LCD_COMBO
    juce::File outDir = juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                            .getChildFile ("s116-ui/test/out-lcdcombo");
   #else
    juce::File outDir = juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                            .getChildFile ("s116-ui/test/out");
   #endif
    outDir.createDirectory();

    const char* names[] = { "Graphite", "JP-8000 Blue", "Classic Silver", "SH-101 Red" };
    for (int ti = 0; ti < 4; ++ti)
    {
        S116::skin().setTheme (static_cast<S116::ThemeId> (ti));
        juce::Timer::callAfterDelay (300, [] { juce::MessageManager::getInstance()->stopDispatchLoop(); });
        juce::MessageManager::getInstance()->runDispatchLoop();
        auto img = comp.createComponentSnapshot (comp.getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        juce::FileOutputStream os (outDir.getChildFile (juce::String ("chassis_") + juce::String (ti) + "_" + names[ti] + ".png"));
        if (os.openedOk()) png.writeImageToStream (img, os);
    }

    // print file list
    auto files = outDir.findChildFiles (juce::File::findFiles, false, "*.png");
    files.sort();
    for (auto& f : files)
        std::cout << f.getFullPathName() << std::endl;

    window.setVisible (false);
    return 0;
}
