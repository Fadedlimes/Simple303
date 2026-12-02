#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "StepLedStrip.h"
#include "Smiley.h"

#include "S116Theme.h"
#include "SkinManager.h"
#include "SilverLookAndFeel.h"
#include "S116Widgets.h"
#include "S116Layout.h"
#include "BinaryData.h"

// C1 text-size constants (one block, kit pixels).
namespace S303Text
{
    constexpr float caption   = 16.0f;
    constexpr float fieldLabel = 15.0f;
    constexpr float combo     = 14.0f;
    constexpr float plate     = 14.0f;
}

// Legacy look-and-feel. Kept only until C3 (listed for deletion); NOT installed.
class Simple303LookAndFeel : public juce::LookAndFeel_V4
{
public:
    juce::Colour ledGlowColour      { 0xffff2828 };
    juce::Colour playheadColour     { 0xffffb703 };
    const juce::Colour darkCharcoalText { 0xff111215 };
    bool isTransPrideTheme = false;
};

class Simple303AudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer,
                                      private juce::ChangeListener
{
public:
    Simple303AudioProcessorEditor (Simple303AudioProcessor&);
    ~Simple303AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // MouseListener (global gesture LCD); Component already declares these.
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    void layout();
    void showPage();
    void layoutSynthPage();
    void layoutFxPage();
    void layoutSettingsPage();
    void layoutBottomBar();

    void setViewPage (int newPage);
    void setEditPattern (int newPattern);
    void handleBankClick (int bankIndex);
    void refreshUiFromProcessor();
    void applyChassisTheme (int index);
    void applyLedTheme (int index);
    void syncThemeCombosFromState();
    void installFocusFlags (juce::Component& c);

    Simple303AudioProcessor& audioProcessor;
    SilverLookAndFeel silverLookAndFeel;   // the one active LAF (kit)

    // ---- page containers (visibility toggled per tab) ----
    juce::Component synthPage, fxPage, settingsPage;

    // ---- kit chrome ----
    S116::ChassisBackground chassisBackground;
    S116::HeaderBar headerBar;
    S116::LcdText headerLcd;
    juce::Label tempoBpmLabel, volumeCaption;
    juce::TextEditor tempoReadout;
    bool tempoEditing = false;
    juce::StringArray headerLcdLines;
    void setHeaderLcd (const juce::StringArray& lines) { headerLcdLines = lines; headerLcd.setLines (lines); }
    S116::SectionPanel synthPanel { "SYNTHESIZER" };
    S116::SectionPanel devilFishPanel { "DEVIL FISH" };
    S116::SectionPanel fxDistPanel { "DISTORTION 1" };
    S116::SectionPanel fxDelayPanel { "STEREO SYNCED DELAY" };
    S116::SectionPanel fxReverbPanel { "PLATE REVERB" };
    S116::SectionPanel settingsPanel { "SETTINGS" };

    // ---- header tabs (toggle state, not colour) ----
    enum class TabView { Synth, FxRack, Settings };
    TabView currentTab = TabView::Synth;
    S116::LedButton synthTabBtn { "SYNTH", true };
    S116::LedButton fxTabBtn { "FX RACK", true };
    S116::LedButton settingsTabBtn { "SETTINGS", true };

    // ---- captions (kit labels) ----
    std::vector<std::unique_ptr<juce::Label>> captions;
    juce::Label* addCaption (const juce::String& text, float size = S303Text::caption);
    juce::Label chassisCaption, themeCaption;
    std::vector<std::unique_ptr<juce::Label>> fxCaptions;
    juce::Label* addFxCaption (const juce::String& text);

    // ---- 303 & Devil Fish knobs (Small, NoTextBox; values in header LCD) ----
    juce::Slider tuningKnob, waveKnob, cutoffKnob, resonanceKnob, envModKnob,
                decayKnob, accentKnob, driveKnob, volumeKnob, tempoKnob;
    juce::Slider trackKnob, fmKnob, accDecayKnob, slideTimeKnob;

    // ---- FX 1: Distortion 1 ----
    juce::Slider ds1DistKnob, ds1ToneKnob, ds1LevelKnob, ds1MixKnob;

    // ---- FX 2: Stereo Delay ----
    juce::ComboBox dlyTimeBox;
    juce::Label dlyTimeCaption;
    juce::Slider dlyFdbkKnob, dlyMixKnob;
    S116::LedButton dlyPingPongToggle { "PING PONG", true };

    // ---- FX 3: Plate Reverb ----
    juce::Slider revSizeKnob, revDecayKnob, revPreDlyKnob, revHpfKnob, revLpfKnob, revMixKnob;

    // ---- 16 sequencer pitch knobs + 3x16 step buttons ----
    std::array<juce::Slider, 16> pitchKnobs;
    std::array<S116::LcdText, 16> notePlates;
    std::array<juce::String, 16> noteTexts;
    std::array<S116::StepButton, 16> gateButtons;
    std::array<S116::StepButton, 16> accentButtons;
    std::array<S116::StepButton, 16> slideButtons;

    // ---- bottom bar ----
    S116::LedButton playStopButton { "RUN", true };
    juce::ComboBox arpModeBox;
    S116::LedButton arpHoldBtn { "HOLD", true };
    std::array<juce::TextButton, 4> pageBtns;
    juce::ComboBox seqLengthBox;
    std::array<juce::TextButton, 4> bankBtns;
    S116::LedButton chainButton { "CHAIN", true };
    S116::LedButton followBtn { "FOLLOW", true };
    S116::LedButton randomButton { "RANDOMIZE", false };
    juce::ComboBox randRootBox;
    juce::ComboBox randScaleBox;
    S116::LedButton copyBtn { "COPY", false };
    S116::LedButton pasteBtn { "PASTE", false };

    int currentEditPattern = 0;
    int currentViewPage = 0;
    bool isFollowMode = true;
    std::array<StepData, 16> pageClipboard;
    bool hasClipboardData = false;
    int timerBlinkCounter = 0;

    // ---- settings ----
    juce::ComboBox themeSelector;
    juce::ComboBox chassisSelector;
    S116::LedButton savePresetBtn { "SAVE XML PRESET", false };
    S116::LedButton loadPresetBtn { "LOAD XML PRESET", false };
    std::unique_ptr<juce::FileChooser> fileChooser;

    // ---- live sequencer visuals (C2 restyles; behaviour kept) ----
    StepLedStrip stepLeds;
    Smiley smiley;
    juce::Rectangle<int> smileyRect;   // reserved for C2 artwork
    juce::Label gateRowLabel, accRowLabel, slideRowLabel;

    // ---- gesture header LCD ----
    juce::int64 lastGestureTime = 0;
    static constexpr int gestureHoldTicks = 45;   // 1.5 s at 30 Hz
    int gestureTicksLeft = 0;
    juce::String gestureText;
    int tempoDragStartY = 0;
    double tempoDragStartVal = 0;

    // ---- attachments (declared LAST so they are destroyed FIRST, before the controls) ----
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    // ---- debug audit (compile-time, default OFF) ----
#ifndef S303_ENABLE_DEBUG_AUDIT
 #define S303_ENABLE_DEBUG_AUDIT 0
#endif
#if S303_ENABLE_DEBUG_AUDIT
    void auditBounds (bool verbose);
    void auditOverlap (bool verbose);
    void auditContain (bool verbose);
    void auditExist (bool verbose);
    void auditStrip (bool verbose);
    void auditLogo (bool verbose);
    void auditText (bool verbose);
    void auditAttachments (bool verbose);
    void auditFocus (bool verbose);
    void auditRepaint (bool verbose);
    void auditContrast (bool verbose);
    void auditTabs (bool verbose);
    void auditPageBank (bool verbose);
    void auditButtonPixels (bool verbose);
    void auditAllPages (bool verbose);
    void auditContainLocal (bool verbose);
    void auditCaptions (bool verbose);
    void auditFxPlacement (bool verbose);
    void auditPanelBottom (bool verbose);
    void auditFootprint (bool verbose);
    void auditSpacing (bool verbose);
    void auditGrid (bool verbose);
    void auditCombos (bool verbose);
    void auditCapture (bool verbose);
    void auditTextSize (bool verbose);
    void auditGesture (bool verbose);
    void auditNotePlates (bool verbose);
    void auditRing (bool verbose);
    void auditSmiley (bool verbose);
    void auditIndicators (bool verbose);
    void auditEars (bool verbose);
    void auditLayoutConsistency (bool verbose);
    void auditBottomBar (bool verbose);
    void auditTextPng (bool verbose);
public:
    bool runAudits (bool verbose);
    void debugSetTab (int t) { currentTab = t == 0 ? TabView::Synth : t == 1 ? TabView::FxRack : TabView::Settings; showPage(); }
    void debugSaveScreenshot (const juce::String& path);
#endif

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Simple303AudioProcessorEditor)
};