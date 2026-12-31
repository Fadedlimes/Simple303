#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "S116Theme.h"
#include "SkinManager.h"
#include "SilverLookAndFeel.h"
#include "S116Widgets.h"
#include "S116Layout.h"
#include "StepLedStrip.h"

class Simple303AudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::Slider::Listener, private juce::ComboBox::Listener
{
public:
    Simple303AudioProcessorEditor(Simple303AudioProcessor&);
    ~Simple303AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateThemeColors();
    void setViewPage(int newPage);
    void setEditPattern(int newPattern);
    void handleBankClick(int bankIndex);
    void refreshUiFromProcessor();
    void showParamOnLcd(const juce::String& name, const juce::String& value);
    void sliderValueChanged(juce::Slider* s) override;
    void comboBoxChanged(juce::ComboBox* c) override;
    void setBtnActive(juce::TextButton& b, bool on);

    Simple303AudioProcessor& audioProcessor;
    SilverLookAndFeel silverLookAndFeel;

    // LED colour state (formerly in Simple303LookAndFeel)
    juce::Colour ledGlowColour      { 0xffff2828 };
    juce::Colour playheadColour     { 0xffffb703 };
    bool isTransPrideTheme = false;

    // View Navigation
    enum class TabView { Synth, Seq, FxRack, Settings };
    TabView currentTab = TabView::Synth;
    juce::TextButton synthTabBtn { "SYNTH" };
    juce::TextButton seqTabBtn { "SEQ" };
    juce::TextButton fxTabBtn { "FX RACK" };
    juce::TextButton settingsTabBtn { "SETTINGS" };

    // S-116 canvas and scaffolding
    juce::Component content;
    S116::ChassisBackground chassisBackground;
    S116::HeaderBar headerBar;
    S116::LcdText headerLcd;
    S116::SectionPanel synthPanel { "SYNTHESIZER" };
    S116::SectionPanel devilPanel { "DEVIL FISH" };
    S116::SectionPanel seqPanel { "SEQUENCER" };
    S116::SectionPanel fxDistPanel { "DISTORTION" };
    S116::SectionPanel fxDelayPanel { "DELAY" };
    S116::SectionPanel fxReverbPanel { "REVERB" };
    S116::SectionPanel appearancePanel { "APPEARANCE" };
    S116::SectionPanel presetsPanel { "PRESETS" };
    S116::LcdText settingsInfoLcd;
    StepLedStrip stepLeds;
    std::vector<std::unique_ptr<juce::Label>> rowLabels;

    std::vector<std::unique_ptr<juce::Label>> captionLabels;
    std::map<juce::Slider*, juce::Label*> captionFor;
    S116::layout::DecorSet decorSet;
    std::array<juce::Label, 16> stepNumLabels;

    // Standard 303 & Devil Fish Knobs
    juce::Slider tuningKnob, waveKnob, cutoffKnob, resonanceKnob, envModKnob, decayKnob, accentKnob, driveKnob, volumeKnob, tempoKnob;
    juce::Slider trackKnob, fmKnob, accDecayKnob, slideTimeKnob;

    // FX 1: Distortion 1 Controls
    juce::Slider ds1DistKnob, ds1ToneKnob, ds1LevelKnob, ds1MixKnob;

    // FX 2: Stereo Delay Controls
    juce::ComboBox dlyTimeBox;
    juce::Slider dlyFdbkKnob, dlyMixKnob;
    juce::TextButton dlyPingPongToggle { "PING PONG" };

    // FX 3: Plate Reverb Controls
    juce::Slider revSizeKnob, revDecayKnob, revPreDlyKnob, revHpfKnob, revLpfKnob, revMixKnob;

    // Attachments
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    // 16 Sequencer Step Knobs & Buttons
    std::array<juce::Slider, 16> pitchKnobs;
    std::array<juce::TextButton, 16> gateButtons;
    std::array<juce::TextButton, 16> accentButtons;
    std::array<juce::TextButton, 16> slideButtons;

    // Reorganized Bottom Bar Controls
    juce::TextButton playStopButton;
    juce::TextButton seqEnableBtn { "INT SEQ" };
    juce::ComboBox arpModeBox;
    juce::TextButton arpHoldBtn { "HOLD" };
    std::array<juce::TextButton, 4> pageBtns;
    juce::ComboBox seqLengthBox;
    std::array<juce::TextButton, 4> bankBtns;
    juce::TextButton chainButton { "CHAIN" };
    juce::TextButton followBtn { "FOLLOW" };
    juce::TextButton randomButton { "RANDOMIZE" };
    juce::ComboBox randRootBox;
    juce::ComboBox randScaleBox;
    juce::TextButton copyBtn { "COPY" };
    juce::TextButton pasteBtn { "PASTE" };

    int currentEditPattern = 0;
    int currentViewPage = 0;
    bool isFollowMode = true;
    std::array<StepData, 16> pageClipboard;
    bool hasClipboardData = false;
    int timerBlinkCounter = 0;
    bool uiReady = false;
    bool refreshingUi = false;

    // Settings Components
    juce::ComboBox themeSelector;
    juce::ComboBox chassisSelector;
    juce::ComboBox textSizeSelector;
    juce::Label themeLabel;
    juce::Label chassisLabel;
    juce::Label textSizeLabel;
    juce::Label dlyTimeLabel;
    juce::TextButton savePresetBtn { "SAVE XML PRESET" };
    juce::TextButton loadPresetBtn { "LOAD XML PRESET" };
    std::unique_ptr<juce::FileChooser> fileChooser;

#if JUCE_DEBUG
    void dumpControls();
    void auditLayout();
    void auditParams();
    void auditOverflow();
    void runSelfTest();
    void runSnapshots();
    void runContrastCheck();
    bool selfTestDone = false;
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Simple303AudioProcessorEditor)
};
