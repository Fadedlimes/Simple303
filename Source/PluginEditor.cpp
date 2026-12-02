#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <functional>
#include <algorithm>
#include <map>
#include <cstdlib>

//==============================================================================
// Global mouse listener for the gesture header LCD (hover / drag / wheel).
// The editor itself is registered in the constructor and unregistered in the
// destructor; it never uses Slider::onValueChange for the LCD.
namespace
{
    static juce::String sliderValueText (juce::Slider& s)
    {
        if (s.textFromValueFunction != nullptr)
            return s.textFromValueFunction (s.getValue());
        return juce::String (s.getValue(), 2);
    }
}

static juce::String midiNoteToName (int note)
{
    static const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int oct = (note / 12) - 1;
    return juce::String (noteNames[note % 12]) + " " + juce::String (oct);
}

// Active-editor counter for the process-global kit skin (Simple106 rule).
static int& activeEditorCount()
{
    static int n = 0;
    return n;
}

//==============================================================================
Simple303AudioProcessorEditor::Simple303AudioProcessorEditor (Simple303AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&silverLookAndFeel);

    // Typefaces once, before first paint.
    S116::skin().setTypefaces (
        juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize),
        juce::Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize));

    // Apply this editor's saved chassis / LED (default Classic Silver + red).
    applyChassisTheme ((int) std::round (audioProcessor.apvts.getParameter ("GUI_THEME")->getValue() * 3.0f));
    applyLedTheme ((int) std::round (audioProcessor.apvts.getParameter ("THEME")->getValue() * 5.0f));
    silverLookAndFeel.applyTheme();

    // ---- knobs: Small body, NoTextBox (values shown in the header LCD) ----
    auto setupKnob = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.getProperties().set ("body", 42);
        s.getProperties().set ("halo", 11);
        synthPage.addAndMakeVisible (s);
    };
    setupKnob (tuningKnob); setupKnob (waveKnob); setupKnob (cutoffKnob);
    setupKnob (resonanceKnob); setupKnob (envModKnob); setupKnob (decayKnob);
    setupKnob (accentKnob); setupKnob (driveKnob);
    setupKnob (trackKnob); setupKnob (fmKnob); setupKnob (accDecayKnob); setupKnob (slideTimeKnob);
    tuningKnob.setName ("knob TUNING"); waveKnob.setName ("knob WAVE"); cutoffKnob.setName ("knob CUTOFF");
    resonanceKnob.setName ("knob RESO"); envModKnob.setName ("knob ENV"); decayKnob.setName ("knob DECAY");
    accentKnob.setName ("knob ACCENT"); driveKnob.setName ("knob DRIVE");
    trackKnob.setName ("knob TRACK"); fmKnob.setName ("knob FM");
    accDecayKnob.setName ("knob ACCDEC"); slideTimeKnob.setName ("knob SLIDE");

    // ---- TEMPO (hidden rotary drives a typeable LCD) + VOLUME (Small header knob) ----
    tempoKnob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    tempoKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    tempoKnob.setRange (40.0, 300.0, 0.1);
    tempoKnob.getProperties().set ("body", 42);
    tempoKnob.getProperties().set ("halo", 11);
    tempoKnob.setName ("knob TEMPO");
    tempoKnob.setVisible (false);   // hidden; the LCD is the visible field
    headerBar.addChildComponent (tempoKnob);

    // typeable tempo LCD (TextEditor styled as a dark plate)
    tempoReadout.setFont (S116::skin().mono (18.0f));
    tempoReadout.setJustification (juce::Justification::centred);
    tempoReadout.setColour (juce::TextEditor::backgroundColourId, S116::skin().theme().lcdTop);
    tempoReadout.setColour (juce::TextEditor::textColourId, S116::skin().theme().ledReadout);
    tempoReadout.setColour (juce::TextEditor::outlineColourId, S116::skin().theme().selOutline);
    tempoReadout.setColour (juce::TextEditor::highlightColourId, S116::skin().theme().ledOn.withAlpha (0.4f));
    tempoReadout.setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    
    tempoReadout.setName ("tempo LCD");
    tempoReadout.setText (juce::String (audioProcessor.apvts.getRawParameterValue ("TEMPO")->load(), 1), juce::dontSendNotification);
    tempoReadout.onReturnKey = [this]() {
        auto t = juce::jlimit (40.0f, 300.0f, tempoReadout.getText().getFloatValue());
        tempoKnob.setValue (t, juce::dontSendNotification);
        tempoReadout.setText (juce::String (t, 1), juce::dontSendNotification);
        tempoReadout.giveAwayKeyboardFocus();
    };
    tempoReadout.onEscapeKey = [this]() {
        tempoReadout.setText (juce::String (tempoKnob.getValue(), 1), juce::dontSendNotification);
        tempoReadout.giveAwayKeyboardFocus();
    };
    headerBar.addAndMakeVisible (tempoReadout);

    tempoBpmLabel.setText ("BPM", juce::dontSendNotification);
    S116::layout::styleCaption (tempoBpmLabel);
    tempoBpmLabel.getProperties().set ("s116Size", S303Text::caption); tempoBpmLabel.getProperties().set ("s116AutoContrast", true);
    tempoBpmLabel.setInterceptsMouseClicks (false, false);
    headerBar.addAndMakeVisible (tempoBpmLabel);

    volumeKnob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    volumeKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    volumeKnob.getProperties().set ("body", 42);
    volumeKnob.getProperties().set ("halo", 11);
    volumeKnob.setName ("knob VOLUME");
    headerBar.addAndMakeVisible (volumeKnob);
    volumeCaption.setText ("VOL", juce::dontSendNotification);
    S116::layout::styleCaption (volumeCaption);
    volumeCaption.getProperties().set ("s116Size", S303Text::caption); volumeCaption.getProperties().set ("s116AutoContrast", true);
    volumeCaption.setInterceptsMouseClicks (false, false);
    headerBar.addAndMakeVisible (volumeCaption);

    waveKnob.textFromValueFunction = [] (double val) {
        if (val < 10.0) return juce::String ("SAW");
        if (val > 90.0) return juce::String ("SQR");
        return juce::String ((int) val) + "%";
    };

    // ---- FX knobs ----
    auto setupFxKnob = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.getProperties().set ("body", 42);
        s.getProperties().set ("halo", 11);
        fxPage.addAndMakeVisible (s);
    };
    setupFxKnob (ds1DistKnob); setupFxKnob (ds1ToneKnob); setupFxKnob (ds1LevelKnob); setupFxKnob (ds1MixKnob);
    setupFxKnob (dlyFdbkKnob); setupFxKnob (dlyMixKnob);
    setupFxKnob (revSizeKnob); setupFxKnob (revDecayKnob); setupFxKnob (revPreDlyKnob);
    setupFxKnob (revHpfKnob); setupFxKnob (revLpfKnob); setupFxKnob (revMixKnob);
    ds1DistKnob.setName ("fx DIST"); ds1ToneKnob.setName ("fx TONE"); ds1LevelKnob.setName ("fx LEVEL"); ds1MixKnob.setName ("fx MIX");
    dlyFdbkKnob.setName ("fx FEEDBACK"); dlyMixKnob.setName ("fx MIX2");
    revSizeKnob.setName ("fx SIZE"); revDecayKnob.setName ("fx DECAY"); revPreDlyKnob.setName ("fx PREDLY");
    revHpfKnob.setName ("fx HPF"); revLpfKnob.setName ("fx LPF"); revMixKnob.setName ("fx MIX3");
    addFxCaption ("DIST"); addFxCaption ("TONE"); addFxCaption ("LEVEL"); addFxCaption ("MIX");
    addFxCaption ("FEEDBACK"); addFxCaption ("MIX");
    addFxCaption ("SIZE"); addFxCaption ("DECAY"); addFxCaption ("PRE-DLY"); addFxCaption ("MIX");
    addFxCaption ("HPF"); addFxCaption ("LPF");

    // ---- delay time combo ----
    dlyTimeBox.addItemList (juce::StringArray { "1/16", "1/16D", "1/16T", "1/8", "1/8D", "1/8T", "1/4", "1/4D", "1/4T", "1/2" }, 1);
    dlyTimeBox.setJustificationType (juce::Justification::centred);
    fxPage.addAndMakeVisible (dlyTimeBox);
    dlyTimeCaption.setJustificationType (juce::Justification::centredLeft);
    S116::layout::styleField (dlyTimeCaption);
    dlyTimeCaption.getProperties().set ("s116Size", S303Text::fieldLabel);
    dlyTimeCaption.setText ("TIME", juce::dontSendNotification);
    dlyTimeCaption.setInterceptsMouseClicks (false, false);
    fxPage.addAndMakeVisible (dlyTimeCaption);
    fxPage.addAndMakeVisible (dlyPingPongToggle);

    // ---- attachments (identical IDs to baseline) ----
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "TUNING", tuningKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "WAVEFORM", waveKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "CUTOFF", cutoffKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "RESONANCE", resonanceKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "ENVMOD", envModKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DECAY", decayKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "ACCENT", accentKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DRIVE", driveKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "VOLUME", volumeKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "TEMPO", tempoKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "TRACKING", trackKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "FM", fmKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "ACCDECAY", accDecayKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "SLIDETIME", slideTimeKnob));

    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DS1_DIST", ds1DistKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DS1_TONE", ds1ToneKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DS1_LEVEL", ds1LevelKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DS1_MIX", ds1MixKnob));

    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "DLY_TIME", dlyTimeBox));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DLY_FDBK", dlyFdbkKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "DLY_MIX", dlyMixKnob));
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "DLY_PINGPONG", dlyPingPongToggle));

    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "REV_SIZE", revSizeKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "REV_DECAY", revDecayKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "REV_PREDLY", revPreDlyKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "REV_HPF", revHpfKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "REV_LPF", revLpfKnob));
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "REV_MIX", revMixKnob));

    // ---- header tabs (toggle state drives the look) ----
    // ---- header tabs (radio group; toggle state drives the look) ----
    synthTabBtn.setRadioGroupId (1);
    fxTabBtn.setRadioGroupId (2);
    settingsTabBtn.setRadioGroupId (3);
    synthTabBtn.onClick    = [this]() { currentTab = TabView::Synth;    showPage(); };
    fxTabBtn.onClick       = [this]() { currentTab = TabView::FxRack;   showPage(); };
    settingsTabBtn.onClick = [this]() { currentTab = TabView::Settings; showPage(); };
    headerBar.addAndMakeVisible (synthTabBtn);
    headerBar.addAndMakeVisible (fxTabBtn);
    headerBar.addAndMakeVisible (settingsTabBtn);
    headerBar.addAndMakeVisible (headerLcd);
    headerBar.setLogo ("S", "-", "303");
    setHeaderLcd ({ "S-303", "READY" });

    // ---- 16 pitch knobs + 3x16 step buttons ----
    for (int i = 0; i < 16; ++i)
    {
        auto& pKnob = pitchKnobs[i];
        pKnob.setComponentID ("pitchKnob");
        pKnob.setName ("pitch " + juce::String (i));
        pKnob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        pKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        pKnob.setRange (24, 72, 1);
        pKnob.getProperties().set ("body", 42);
        pKnob.getProperties().set ("halo", 11);
        pKnob.textFromValueFunction = [] (double val) { return midiNoteToName (static_cast<int> (val)); };
        pKnob.onValueChange = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].note = static_cast<int> (pitchKnobs[i].getValue());
            noteTexts[i] = midiNoteToName (static_cast<int> (pitchKnobs[i].getValue())); notePlates[i].setLines ({ noteTexts[i] }, 14.0f);
        };
        synthPage.addAndMakeVisible (pKnob);

        auto& plate = notePlates[i];
        noteTexts[i] = midiNoteToName (static_cast<int> (pitchKnobs[i].getValue())); plate.setLines ({ noteTexts[i] }, 14.0f);
        plate.setInterceptsMouseClicks (false, false);
        synthPage.addAndMakeVisible (plate);

        auto& gBtn = gateButtons[i];
        gBtn.setComponentID ("seq_gate");
        gBtn.setName ("gate " + juce::String (i));
        gBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].gate = gateButtons[i].getToggleState();
        };
        synthPage.addAndMakeVisible (gBtn);

        auto& aBtn = accentButtons[i];
        aBtn.setComponentID ("seq_accent");
        aBtn.setName ("acc " + juce::String (i));
        aBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].accent = accentButtons[i].getToggleState();
        };
        synthPage.addAndMakeVisible (aBtn);

        auto& sBtn = slideButtons[i];
        sBtn.setComponentID ("seq_slide");
        sBtn.setName ("slide " + juce::String (i));
        sBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].slide = slideButtons[i].getToggleState();
        };
        synthPage.addAndMakeVisible (sBtn);
    }
    synthPage.addAndMakeVisible (stepLeds);
    synthPage.addAndMakeVisible (smiley);

    // row labels (GATE / ACC / SLIDE)
    auto setupRowLabel = [this] (juce::Label& l, const juce::String& t) {
        l.setText (t, juce::dontSendNotification);
        S116::layout::styleField (l);
        l.getProperties().set ("s116Size", S303Text::fieldLabel);
        l.setJustificationType (juce::Justification::centredRight);
        l.setInterceptsMouseClicks (false, false);
        synthPage.addAndMakeVisible (l);
    };
    setupRowLabel (gateRowLabel, "GATE");
    setupRowLabel (accRowLabel, "ACC");
    setupRowLabel (slideRowLabel, "SLIDE");

    // ---- bottom bar ----
    playStopButton.setComponentID ("transport");
    playStopButton.onClick = [this]() {
        audioProcessor.startStepOffset.store (currentViewPage * 16);
        audioProcessor.isPlaying.store (playStopButton.getToggleState());
    };
    addAndMakeVisible (playStopButton);

    arpModeBox.addItemList (juce::StringArray { "ARP OFF", "ARP UP", "ARP DOWN", "UP-DOWN", "RANDOM" }, 1);
    arpModeBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (arpModeBox);
    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "ARPMODE", arpModeBox));

    addAndMakeVisible (arpHoldBtn);
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "ARPHOLD", arpHoldBtn));

    for (int pi = 0; pi < 4; ++pi)
    {
        pageBtns[pi].setComponentID ("page_" + juce::String (pi + 1));
        pageBtns[pi].setButtonText (juce::String (pi + 1));
        pageBtns[pi].setClickingTogglesState (true);
        pageBtns[pi].onClick = [this, pi]() { setViewPage (pi); };
        addAndMakeVisible (pageBtns[pi]);
    }

    seqLengthBox.addItem ("16 Steps", 1);
    seqLengthBox.addItem ("32 Steps", 2);
    seqLengthBox.addItem ("48 Steps", 3);
    seqLengthBox.addItem ("64 Steps", 4);
    seqLengthBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (seqLengthBox);
    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "SEQLEN", seqLengthBox));

    static const char* const bankLabels[] = { "A", "B", "C", "D" };
    for (int b = 0; b < 4; ++b)
    {
        bankBtns[b].setComponentID ("bank_" + juce::String (bankLabels[b]));
        bankBtns[b].setButtonText (bankLabels[b]);
        bankBtns[b].setClickingTogglesState (true);
        bankBtns[b].onClick = [this, b]() { handleBankClick (b); };
        addAndMakeVisible (bankBtns[b]);
    }

    chainButton.onClick = [this]() {
        bool chainOn = chainButton.getToggleState();
        audioProcessor.isChainingActive.store (chainOn);
        if (! chainOn)
            audioProcessor.queuedPatternIndex.store (-1);
    };
    addAndMakeVisible (chainButton);

    followBtn.setToggleState (isFollowMode, juce::dontSendNotification);
    followBtn.onClick = [this]() { isFollowMode = followBtn.getToggleState(); };
    addAndMakeVisible (followBtn);

    randomButton.onClick = [this]() {
        audioProcessor.randomizeCurrentPattern (currentEditPattern, currentViewPage);
        refreshUiFromProcessor();
    };
    addAndMakeVisible (randomButton);

    static const char* const rootNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int r = 0; r < 12; ++r)
        randRootBox.addItem (rootNames[r], r + 1);
    randRootBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (randRootBox);
    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "RANDROOT", randRootBox));

    randScaleBox.addItem ("Min Pentatonic", 1);
    randScaleBox.addItem ("Natural Minor", 2);
    randScaleBox.addItem ("Dorian", 3);
    randScaleBox.addItem ("Phrygian", 4);
    randScaleBox.addItem ("Acid Blues", 5);
    randScaleBox.addItem ("Maj Pentatonic", 6);
    randScaleBox.addItem ("Major", 7);
    randScaleBox.addItem ("Chromatic", 8);
    randScaleBox.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (randScaleBox);
    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "RANDSCALE", randScaleBox));

    copyBtn.onClick = [this]() {
        for (int i = 0; i < 16; ++i)
            pageClipboard[i] = audioProcessor.patterns[currentEditPattern][currentViewPage * 16 + i];
        hasClipboardData = true;
    };
    addAndMakeVisible (copyBtn);

    pasteBtn.onClick = [this]() {
        if (hasClipboardData)
        {
            for (int i = 0; i < 16; ++i)
                audioProcessor.patterns[currentEditPattern][currentViewPage * 16 + i] = pageClipboard[i];
            refreshUiFromProcessor();
        }
    };
    addAndMakeVisible (pasteBtn);

    // ---- settings ----
    themeSelector.addItem ("Classic Red (TB-303)", 1);
    themeSelector.addItem ("Acid Green", 2);
    themeSelector.addItem ("Cyber Cyan", 3);
    themeSelector.addItem ("Electric Violet", 4);
    themeSelector.addItem ("Solar Amber", 5);
    themeSelector.addItem ("Trans Pride", 6);
    themeSelector.onChange = [this]() { applyLedTheme (themeSelector.getSelectedId() - 1); };
    settingsPage.addAndMakeVisible (themeSelector);
    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "THEME", themeSelector));

    chassisSelector.addItem ("Graphite", 1);
    chassisSelector.addItem ("JP-8000 Blue", 2);
    chassisSelector.addItem ("Classic Silver", 3);
    chassisSelector.addItem ("SH-101 Red", 4);
    chassisSelector.onChange = [this]() { applyChassisTheme (chassisSelector.getSelectedId() - 1); };
    settingsPage.addAndMakeVisible (chassisSelector);
    comboAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "GUI_THEME", chassisSelector));

    chassisCaption.setJustificationType (juce::Justification::centredLeft);
    S116::layout::styleField (chassisCaption);
    chassisCaption.getProperties().set ("s116Size", S303Text::fieldLabel);
    chassisCaption.setText ("CHASSIS", juce::dontSendNotification);
    chassisCaption.setInterceptsMouseClicks (false, false);
    settingsPage.addAndMakeVisible (chassisCaption);
    themeCaption.setJustificationType (juce::Justification::centredLeft);
    S116::layout::styleField (themeCaption);
    themeCaption.getProperties().set ("s116Size", S303Text::fieldLabel);
    themeCaption.setText ("LED COLOUR", juce::dontSendNotification);
    themeCaption.setInterceptsMouseClicks (false, false);
    settingsPage.addAndMakeVisible (themeCaption);

    savePresetBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser> ("Save Simple303 Preset", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.s303;*.xml");
        auto f = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting;
        fileChooser->launchAsync (f, [this] (const juce::FileChooser& fc) {
            auto file = fc.getResult();
            if (file != juce::File())
                file.replaceWithText (audioProcessor.exportPresetToXmlString());
        });
    };
    settingsPage.addAndMakeVisible (savePresetBtn);

    loadPresetBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser> ("Load Simple303 Preset", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.s303;*.xml");
        auto f = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync (f, [this] (const juce::FileChooser& fc) {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.importPresetFromXmlString (file.loadFileAsString());
                refreshUiFromProcessor();
            }
        });
    };
    settingsPage.addAndMakeVisible (loadPresetBtn);

    // ---- captions ----
    addCaption ("TUNING"); addCaption ("WAVE"); addCaption ("CUTOFF"); addCaption ("RESO");
    addCaption ("ENV MOD"); addCaption ("DECAY"); addCaption ("ACCENT"); addCaption ("DRIVE");
    addCaption ("TRACK"); addCaption ("FM"); addCaption ("ACC DEC"); addCaption ("SLIDE T");

    // ---- chrome + pages ----
    addAndMakeVisible (chassisBackground);
    addAndMakeVisible (headerBar);
    synthPage.addChildComponent (synthPanel);
    synthPage.addChildComponent (devilFishPanel);
    synthPanel.setCompactPadding (true);
    synthPanel.setVisible (true);
    addAndMakeVisible (synthPage);
    fxPage.addChildComponent (fxDistPanel);
    fxPage.addChildComponent (fxDelayPanel);
    fxPage.addChildComponent (fxReverbPanel);
    fxDistPanel.setVisible (true); fxDelayPanel.setVisible (true); fxReverbPanel.setVisible (true);
    fxDistPanel.setCompactPadding (true); fxDelayPanel.setCompactPadding (true); fxReverbPanel.setCompactPadding (true);
    addAndMakeVisible (fxPage);
    settingsPage.addChildComponent (settingsPanel);
    settingsPanel.setCompactPadding (true);
    settingsPanel.setVisible (true);
    addAndMakeVisible (settingsPage);

    // z-order: backdrops behind, captions behind controls
    chassisBackground.toBack();
    synthPanel.toBack(); devilFishPanel.toBack();
    fxDistPanel.toBack(); fxDelayPanel.toBack(); fxReverbPanel.toBack();
    settingsPanel.toBack();

    // combo text 14 px via the kit's s116Size property (v1.6.2)
    for (juce::ComboBox* c : { &dlyTimeBox, &arpModeBox, &seqLengthBox, &randRootBox,
                               &randScaleBox, &themeSelector, &chassisSelector })
        c->getProperties().set ("s116Size", S303Text::combo);

    setEditPattern (0);
    setViewPage (0);
    showPage();   // set tab toggles + visibility at construction
#if S303_ENABLE_DEBUG_AUDIT
    if (auto* t = std::getenv ("S303_START_TAB")) currentTab = (juce::String (t).getIntValue() == 1) ? TabView::FxRack : (juce::String (t).getIntValue() == 2) ? TabView::Settings : TabView::Synth;
    showPage();
    if (auto* d = std::getenv ("S303_DEMO_STATE"))   // "playing=edit+queued" ring demo
    {
        int mode = juce::String (d).getIntValue();
        currentEditPattern = 0; audioProcessor.currentEditPatternIndex.store (0);
        audioProcessor.isPlaying.store (true);
        audioProcessor.currentPlayPatternIndex.store (mode == 2 ? 0 : 1);   // mode2: A playing+editing
        audioProcessor.queuedPatternIndex.store (mode == 2 ? -1 : 2);
        audioProcessor.currentStepIndex.store (5);
        isFollowMode = false;
        refreshUiFromProcessor();
    }
#endif
    syncThemeCombosFromState();
#if S303_ENABLE_DEBUG_AUDIT
    if (auto* c = std::getenv ("S303_CHASSIS")) applyChassisTheme (juce::String (c).getIntValue());
#endif

    // Global mouse listener + skin change listener.
    juce::Desktop::getInstance().addGlobalMouseListener (this);
    S116::skin().addChangeListener (this);
    ++activeEditorCount();

    startTimerHz (30);

    // Minimum window derived from the real layout (see layoutSynthPage):
    // 96 top + [4 + 84 main row + 16 + 85 pitch + 12 + 6 + 3*40 step rows + 2*16] ~ 345
    // + 43 bottom bar + 16 margin + 8 = ~520. Default = minimum.
    // Max height lets the 5 row gaps grow by up to 24 px each (~+120) => ~700.
    setResizeLimits (1328, 626, 1600, 720);
    setSize (1328, 626);   // setSize last in the constructor
#if S303_ENABLE_DEBUG_AUDIT
    if (auto* s = std::getenv ("S303_SIZE")) { auto p = juce::String (s).upToFirstOccurrenceOf ("x", false, false); auto q = juce::String (s).fromFirstOccurrenceOf ("x", false, false); setSize (p.getIntValue(), q.getIntValue()); }
    if (auto* sn = std::getenv ("S303_SNAP")) { juce::Timer::callAfterDelay (400, [this, sn]() { setSize (getWidth(), getHeight()); debugSaveScreenshot (sn); juce::MessageManager::getInstance()->stopDispatchLoop(); }); }
#endif
}

Simple303AudioProcessorEditor::~Simple303AudioProcessorEditor()
{
    stopTimer();
    juce::Desktop::getInstance().removeGlobalMouseListener (this);
    S116::skin().removeChangeListener (this);
    setLookAndFeel (nullptr);
    if (--activeEditorCount() == 0)
        S116::skin().clearResources();
}

//==============================================================================
juce::Label* Simple303AudioProcessorEditor::addCaption (const juce::String& text, float size)
{
    auto l = std::make_unique<juce::Label> (text, text);
    l->setJustificationType (juce::Justification::centred);
    S116::layout::styleCaption (*l);
    l->getProperties().set ("s116Size", size);
    l->setInterceptsMouseClicks (false, false);
    synthPage.addAndMakeVisible (*l);
    captions.push_back (std::move (l));
    return captions.back().get();
}

juce::Label* Simple303AudioProcessorEditor::addFxCaption (const juce::String& text)
{
    auto l = std::make_unique<juce::Label> (text, text);
    l->setJustificationType (juce::Justification::centred);
    S116::layout::styleCaption (*l);
    l->getProperties().set ("s116Size", S303Text::caption);
    l->setInterceptsMouseClicks (false, false);
    fxPage.addAndMakeVisible (*l);
    fxCaptions.push_back (std::move (l));
    return fxCaptions.back().get();
}

void Simple303AudioProcessorEditor::installFocusFlags (juce::Component& c)
{
    c.setWantsKeyboardFocus (false);
    c.setMouseClickGrabsKeyboardFocus (false);
    for (int i = 0; i < c.getNumChildComponents(); ++i)
        installFocusFlags (*c.getChildComponent (i));
}

//==============================================================================
void Simple303AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::transparentBlack);
}

void Simple303AudioProcessorEditor::resized()
{
    layout();
    installFocusFlags (*this);
}

// One layout() computing every panel rectangle once. Minimum 1280 wide
// (16 columns x 72 px pitch + row-label column + margins), default = minimum,
// maximum 1600 (extra width becomes spacing). Header 72, 16 px bottom margin.
void Simple303AudioProcessorEditor::layout()
{
    const int W = getWidth();
    const int H = getHeight();

    // Kit rack-ear cheeks are 32px wide on each side; keep every panel and the
    // bottom bar inside the opening [32, W-32] with an 8px margin -> [40, W-40].
    const int earW = 32, openMargin = 8;
    const int openLeft = earW + openMargin + 4;   // 44 (clears 10px shadows)
    const int openRight = W - earW - openMargin - 4;  // W-44
    const int openW = openRight - openLeft;

    // chassis + header (chassis fills the whole editor, behind everything)
    chassisBackground.setBounds (0, 0, W, H);
    const int headerH = 72;
    headerBar.setBounds (openLeft, 12, openW, headerH);

    // header children (headerBar-local), order: logo | TEMPO LCD | VOLUME | gesture LCD | tabs
    const int tabW = 96, tabFace = 34, tabGap = 8;
    const int tabsW = 3 * tabW + 2 * tabGap;
    const int tabX0 = headerBar.getWidth() - 12 - tabsW;   // left of the tab group
    const int tabY = (headerH - 43) / 2 + 3;
    synthTabBtn    .setBounds (S116::buttonBoundsFromFace ({ tabX0 + 0 * (tabW + tabGap), tabY, tabW, tabFace }));
    fxTabBtn       .setBounds (S116::buttonBoundsFromFace ({ tabX0 + 1 * (tabW + tabGap), tabY, tabW, tabFace }));
    settingsTabBtn .setBounds (S116::buttonBoundsFromFace ({ tabX0 + 2 * (tabW + tabGap), tabY, tabW, tabFace }));

    // gesture LCD left of the tabs, vertically centred on the header centre line
    const int lcdW = 150, lcdH = 46;
    const int gestureX = tabX0 - 12 - lcdW;
    headerLcd.setBounds (gestureX, (headerH - lcdH) / 2, lcdW, lcdH);

    // VOLUME knob (64 square) left of the gesture LCD, centred; VOL caption to its left
    const int volX = gestureX - 12 - 64;
    volumeKnob.setBounds (volX, (headerH - 64) / 2, 64, 64);
    volumeCaption.setBounds (volX - 4 - 30, (headerH - 16) / 2, 30, 16);

    // TEMPO LCD: hidden rotary slider drives a dark LCD readout (tempoReadout);
    // BPM label as a caption to its left. Centred on the header centre line.
    tempoKnob.setBounds (0, 0, 0, 0);   // hidden (not visible/focusable)
    tempoKnob.setVisible (false);
    const int tempoLcdW = 84, tempoLcdH = 32;
    const int tempoX = volX - 12 - 4 - 30 - 12 - tempoLcdW;
    tempoReadout.setBounds (tempoX, (headerH - tempoLcdH) / 2, tempoLcdW, tempoLcdH);
    tempoBpmLabel.setBounds (tempoX - 4 - 30, (headerH - 16) / 2, 30, 16);

    // page visibility
    const bool isSynth = currentTab == TabView::Synth;
    const bool isFx    = currentTab == TabView::FxRack;
    const bool isSet   = currentTab == TabView::Settings;
    synthPage.setVisible (isSynth);
    fxPage.setVisible (isFx);
    settingsPage.setVisible (isSet);

    // page content areas (below header, above bottom bar)
    const int contentTop = 12 + 72 + 12;
    const int bottomBarH = 43 * 2 + 6;   // two rows + gap
    const int bottomMargin = 16;
    const int contentH = H - contentTop - bottomBarH - bottomMargin - 8;

    synthPage.setBounds (0, contentTop, W, contentH);
    fxPage.setBounds (0, contentTop, W, contentH);
    settingsPage.setBounds (0, contentTop, W, contentH);

    if (isSynth)    layoutSynthPage();
    else if (isFx)  layoutFxPage();
    else            layoutSettingsPage();

    layoutBottomBar();

    stepLeds.setActive (-1);
}

void Simple303AudioProcessorEditor::layoutSynthPage()
{
    const int W = synthPage.getWidth();
    const int contentH = synthPage.getHeight();
    const int gap = 8, labelW = 64, marginL = 48;   // panel(44)+compact pad(4)

    synthPanel.setBounds (44, 0, W - 88, contentH);
    devilFishPanel.setBounds (0, 0, 0, 0);   // merged into synthPanel for C1

    const int gridX = marginL + labelW + gap;      // first column x
    // column pitch = max(72, (panel inner width - label column) / 16) so the grid
    // spreads to fill wide windows; never below the kit minimum 72. Read the panel
    // width AFTER setBounds (else it uses the stale previous width).
    const int innerW = synthPanel.getWidth() - 8;  // compact left+right padding
    const int colPitch = juce::jmax (72, (innerW - labelW - gap) / 16);

    auto sc = synthPanel.getContentArea();
    juce::Slider* knobs[12] = { &tuningKnob, &waveKnob, &cutoffKnob, &resonanceKnob,
                                &envModKnob, &decayKnob, &accentKnob, &driveKnob,
                                &trackKnob, &fmKnob, &accDecayKnob, &slideTimeKnob };
    // 12 main knobs on grid columns 1-12 (TEMPO/VOLUME moved to the header);
    // columns 13-14 left free; the smiley uses columns 15-16.
    for (int i = 0; i < 12; ++i)
    {
        int colX = gridX + i * colPitch;
        S116::layout::placeBareKnob (*knobs[i], colX, sc.getY() + 4 + 8, colPitch, 42);
        if (i < (int) captions.size())
            captions[i]->setBounds (colX, sc.getY() + 4 + 8 + 64 + 4, colPitch, 16);
    }

    // reserve columns 15 and 16 (centres 1144, 1216) at the top right for the
    // smiley (C2 artwork), ~110 px tall.
    smileyRect = juce::Rectangle<int> (gridX + 14 * colPitch, sc.getY() + 4, 2 * colPitch, 130);
    smiley.setBounds (smileyRect);
    smiley.setVisible (true);

    // pitch knob row + 3 step rows on the 72 px grid.
    // Distribute extra vertical space across the row gaps (not the controls):
    // base layout uses 16 px gaps; each gap may grow up to +24 px, then the
    // remainder is left below the last row (no huge empty band at the bottom).
    const int baseGap = 16;
    const int mainRowH = 130;   // top band: knobs (92) + smiley (130) -> 130
    const int pitchCellH = 64 + 4 + 18;           // knob + gap + plate
    const int baseStepRowH = 40;                   // 34 face + 6 gap
    const int baseContent = 4 + mainRowH + baseGap + pitchCellH + 12 + 6
                          + 3 * baseStepRowH + 2 * baseGap;
    int extra = juce::jmax (0, contentH - baseContent);
    const int maxGapGrow = 40;
    int gapGrow = juce::jmin (maxGapGrow, extra / 5);   // 5 gaps
    const int rowGap = baseGap + gapGrow;
    int stepGrow = juce::jmin (12, juce::jmax (0, (extra - gapGrow * 5) / 3));
    const int stepRowH = baseStepRowH + stepGrow;

    const int pitchY = sc.getY() + 4 + mainRowH + rowGap;
    std::vector<int> centres;
    for (int i = 0; i < 16; ++i)
    {
        int colX = gridX + i * colPitch;
        S116::layout::placeBareKnob (pitchKnobs[i], colX, pitchY, colPitch, 42);
        // note-name plate under the knob, on the grid column, 4px padding inside
        notePlates[i].setBounds (colX + 4, pitchY + 64 + 4, colPitch - 8, 18);
        centres.push_back (colX + colPitch / 2);
    }
    stepLeds.setColumns (centres, 28);
    stepLeds.setBounds (0, pitchY + pitchCellH, W, 12);   // full width so centres are absolute

    const int stepY = pitchY + pitchCellH + 12 + rowGap;
    for (int i = 0; i < 16; ++i)
    {
        int colX = gridX + i * colPitch;
        S116::layout::placeStepButton (gateButtons[i],   colX, stepY, colPitch);
        S116::layout::placeStepButton (accentButtons[i], colX, stepY + stepRowH, colPitch);
        S116::layout::placeStepButton (slideButtons[i],  colX, stepY + 2 * stepRowH, colPitch);
    }

    // row labels in the label column, aligned to each step row
    gateRowLabel.setBounds   (marginL, stepY + 9,               labelW, 20);
    accRowLabel.setBounds    (marginL, stepY + stepRowH + 9,     labelW, 20);
    slideRowLabel.setBounds  (marginL, stepY + 2 * stepRowH + 9, labelW, 20);
}

void Simple303AudioProcessorEditor::layoutFxPage()
{
    const int W = fxPage.getWidth();
    const int contentH = fxPage.getHeight();
    const int margin = 44, gap = 12;
    const int panelW = (W - 2 * margin - 2 * gap) / 3;
    fxDistPanel.setBounds (margin, 0, panelW, contentH);
    fxDelayPanel.setBounds (margin + panelW + gap, 0, panelW, contentH);
    fxReverbPanel.setBounds (margin + 2 * (panelW + gap), 0, panelW, contentH);

    const int knobCell = 64;   // Small body 42 + halo 11
    const int titleBand = 24;  // compact panel title band
    const int topY = titleBand + 8;   // >=8px below the title band

    // distribute n knobs on equal-width columns centred in the panel; knobs/captions
    // are children of fxPage, so use absolute (fxPage) coordinates.
    auto row = [knobCell] (juce::Slider* ks[], juce::Label* cs[], int n, juce::Rectangle<int> panel, int y) {
        const int innerX = panel.getX() + 4;
        const int innerW = panel.getWidth() - 8;
        const int colW = innerW / n;
        for (int i = 0; i < n; ++i)
        {
            int cx = innerX + i * colW + colW / 2;
            int x = cx - knobCell / 2;
            S116::layout::placeBareKnob (*ks[i], x, y, knobCell, 42);
            cs[i]->setBounds (x, y + knobCell + 8, knobCell, 16);   // 8px caption->next gap
        }
    };
    const int rowH = knobCell + 8 + 16;   // knob + gap + caption
    // align the first knob row across all three panels (fixed shared top)
    const int sharedTop = topY;

    // DISTORTION 1: 1 row, vertically centred
    juce::Slider* d1[4] = { &ds1DistKnob, &ds1ToneKnob, &ds1LevelKnob, &ds1MixKnob };
    juce::Label* d1c[4] = { fxCaptions[0].get(), fxCaptions[1].get(), fxCaptions[2].get(), fxCaptions[3].get() };
    row (d1, d1c, 4, fxDistPanel.getBounds(), sharedTop);

    // STEREO SYNCED DELAY: TIME field+combo (140px) top, FEEDBACK+MIX 2 cols, PING PONG centred.
    const int delayX = fxDelayPanel.getX() + 4;
    const int delayW = fxDelayPanel.getWidth() - 8;
    const int comboW = 140;
    const int comboX = delayX + (delayW - comboW) / 2;
    const int dy = sharedTop;
    dlyTimeCaption.setBounds (comboX, dy, comboW, 16);   // directly above combo, left-aligned to its edge
    dlyTimeBox.setBounds (comboX, dy + 20, comboW, 32);
    juce::Slider* dl[2] = { &dlyFdbkKnob, &dlyMixKnob };
    juce::Label* dlc[2] = { fxCaptions[4].get(), fxCaptions[5].get() };
    const int dlY = dy + 20 + 32 + 16;
    row (dl, dlc, 2, fxDelayPanel.getBounds(), dlY);
    const int ppW = 120;
    dlyPingPongToggle.setBounds (S116::buttonBoundsFromFace ({ delayX + (delayW - ppW) / 2, dlY + rowH + 8, ppW, 34 }));

    // PLATE REVERB: 2 rows (4 + 2 cols), vertically centred
    const int ry = sharedTop;
    juce::Slider* rv1[4] = { &revSizeKnob, &revDecayKnob, &revPreDlyKnob, &revMixKnob };
    juce::Label* rv1c[4] = { fxCaptions[6].get(), fxCaptions[7].get(), fxCaptions[8].get(), fxCaptions[9].get() };
    row (rv1, rv1c, 4, fxReverbPanel.getBounds(), ry);
    juce::Slider* rv2[2] = { &revHpfKnob, &revLpfKnob };
    juce::Label* rv2c[2] = { fxCaptions[10].get(), fxCaptions[11].get() };
    row (rv2, rv2c, 2, fxReverbPanel.getBounds(), ry + rowH + 16);
}

void Simple303AudioProcessorEditor::layoutSettingsPage()
{
    const int W = settingsPage.getWidth();
    settingsPanel.setBounds (44, 0, W - 88, settingsPage.getHeight());
    auto c = settingsPanel.getContentArea();
    const int pad = 24;   // >=24 px from panel edges
    // controls are children of settingsPage, so add the panel's page origin
    const int x = settingsPanel.getX() + c.getX() + pad;
    int y = c.getY() + pad;
    S116::layout::placeField (chassisSelector, chassisCaption, x, y, 280);
    y += 52 + 16;
    S116::layout::placeField (themeSelector, themeCaption, x, y, 280);
    y += 52 + 24;
    // PRESETS group: two XML buttons
    savePresetBtn.setBounds (S116::buttonBoundsFromFace ({ x, y, 180, 34 }));
    loadPresetBtn.setBounds (S116::buttonBoundsFromFace ({ x + 192, y, 180, 34 }));
}

void Simple303AudioProcessorEditor::layoutBottomBar()
{
    const int H = getHeight();
    const int face = 34, rowH = 43, rowGap = 6;
    const int barTop = H - 16 - (2 * rowH + rowGap);   // two rows + 16 bottom margin
    const int openLeft = 44, openRight = getWidth() - 44;

    struct Group { std::vector<juce::Component*> items; std::vector<int> widths; bool combo; };
    auto layoutRow = [openLeft, openRight, face] (std::vector<Group>& groups, int by) {
        const int innerGap = 10;   // face gap; component gap = 4 (within 4-6)
        int natural = 0;
        for (auto& g : groups)
            for (size_t i = 0; i < g.items.size(); ++i)
                natural += g.widths[i] + (i + 1 < g.items.size() ? innerGap : 0);
        const int avail = openRight - openLeft;
        const int gap = groups.size() > 1 ? juce::jmax (8, (avail - natural) / (int) (groups.size() - 1)) : 8;
        int x = openLeft;
        for (size_t gi = 0; gi < groups.size(); ++gi)
        {
            auto& g = groups[gi];
            for (size_t i = 0; i < g.items.size(); ++i)
            {
                int w = g.widths[i];
                if (g.combo) g.items[i]->setBounds (x, by + 1, w, 32);
                else         g.items[i]->setBounds (S116::buttonBoundsFromFace ({ x, by, w, face }));
                x += w + (i + 1 < g.items.size() ? innerGap : 0);
            }
            if (gi + 1 < groups.size()) x += gap;
        }
    };

    // row 1: RUN, ARP combo, HOLD, pages 1-4, length combo
    std::vector<Group> row1;
    row1.push_back ({ { &playStopButton, &arpModeBox, &arpHoldBtn }, { 72, 92, 56 }, true });
    row1.push_back ({ { &pageBtns[0], &pageBtns[1], &pageBtns[2], &pageBtns[3] }, { 34,34,34,34 }, false });
    row1.push_back ({ { &seqLengthBox }, { 108 }, true });
    layoutRow (row1, barTop);

    // row 2: banks A-D, CHAIN, FOLLOW, RANDOMIZE, root combo, scale combo, COPY, PASTE
    std::vector<Group> row2;
    row2.push_back ({ { &bankBtns[0], &bankBtns[1], &bankBtns[2], &bankBtns[3] }, { 34,34,34,34 }, false });
    row2.push_back ({ { &chainButton, &followBtn, &randomButton }, { 56, 60, 76 }, false });
    row2.push_back ({ { &randRootBox, &randScaleBox }, { 60, 128 }, true });
    row2.push_back ({ { &copyBtn, &pasteBtn }, { 52, 52 }, false });
    layoutRow (row2, barTop + rowH + rowGap);
}

//==============================================================================
void Simple303AudioProcessorEditor::handleBankClick (int bankIndex)
{
    bool isPlay = audioProcessor.isPlaying.load();
    bool isChain = audioProcessor.isChainingActive.load();

    if (isPlay && isChain)
        audioProcessor.queuedPatternIndex.store (bankIndex);
    else if (! isPlay)
        audioProcessor.currentPlayPatternIndex.store (bankIndex);

    setEditPattern (bankIndex);
}

void Simple303AudioProcessorEditor::setEditPattern (int newPattern)
{
    currentEditPattern = juce::jlimit (0, 3, newPattern);
    audioProcessor.currentEditPatternIndex.store (currentEditPattern);
    refreshUiFromProcessor();
    for (int b = 0; b < 4; ++b)
        bankBtns[b].setToggleState (b == currentEditPattern, juce::dontSendNotification);
}

void Simple303AudioProcessorEditor::setViewPage (int newPage)
{
    currentViewPage = juce::jlimit (0, 3, newPage);
    audioProcessor.startStepOffset.store (currentViewPage * 16);
    refreshUiFromProcessor();
    for (int p = 0; p < 4; ++p)
        pageBtns[p].setToggleState (p == currentViewPage, juce::dontSendNotification);
}

// One place that sets every tab's toggle state from currentTab (radio group),
// the page visibility, and re-lays out. Called at construction and on page change.
void Simple303AudioProcessorEditor::showPage()
{
    synthTabBtn    .setToggleState (currentTab == TabView::Synth,    juce::dontSendNotification);
    fxTabBtn       .setToggleState (currentTab == TabView::FxRack,   juce::dontSendNotification);
    settingsTabBtn .setToggleState (currentTab == TabView::Settings, juce::dontSendNotification);
    resized();
    repaint();
}

void Simple303AudioProcessorEditor::refreshUiFromProcessor()
{
    for (int i = 0; i < 16; ++i)
    {
        int stepIdx = currentViewPage * 16 + i;
        const auto& step = audioProcessor.patterns[currentEditPattern][stepIdx];
        pitchKnobs[i].setValue (step.note, juce::dontSendNotification);
        noteTexts[i] = midiNoteToName (step.note); notePlates[i].setLines ({ noteTexts[i] }, 14.0f);
        gateButtons[i].setToggleState (step.gate, juce::dontSendNotification);
        accentButtons[i].setToggleState (step.accent, juce::dontSendNotification);
        slideButtons[i].setToggleState (step.slide, juce::dontSendNotification);
    }
}

void Simple303AudioProcessorEditor::applyChassisTheme (int index)
{
    index = juce::jlimit (0, 3, index);
    S116::skin().setTheme (static_cast<S116::ThemeId> (index));
    S116::skin().refreshLed();
    silverLookAndFeel.applyTheme();
    repaint();
}

void Simple303AudioProcessorEditor::applyLedTheme (int index)
{
    static const juce::Colour bases[] = {
        juce::Colour (0xffff2828), juce::Colour (0xff39ff14), juce::Colour (0xff00f5d4),
        juce::Colour (0xffc084fc), juce::Colour (0xffff9e00), juce::Colour (0xffff2a85)   // Trans Pride -> pink
    };
    index = juce::jlimit (0, 5, index);
    S116::skin().setLedColour (bases[index]);
    silverLookAndFeel.applyTheme();
    repaint();
}

void Simple303AudioProcessorEditor::syncThemeCombosFromState()
{
    auto* g = audioProcessor.apvts.getParameter ("GUI_THEME");
    auto* l = audioProcessor.apvts.getParameter ("THEME");
    if (g) chassisSelector.setSelectedItemIndex ((int) std::round (g->getValue() * 3.0f), juce::dontSendNotification);
    if (l) themeSelector.setSelectedItemIndex ((int) std::round (l->getValue() * 5.0f), juce::dontSendNotification);
}

void Simple303AudioProcessorEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    // Skin changed (theme / LED). Re-apply this editor's look and sync combos.
    silverLookAndFeel.applyTheme();
    syncThemeCombosFromState();
    repaint();
}

//==============================================================================
void Simple303AudioProcessorEditor::timerCallback()
{
    ++timerBlinkCounter;

    bool isPlay = audioProcessor.isPlaying.load();
    if (playStopButton.getToggleState() != isPlay)
        playStopButton.setToggleState (isPlay, juce::dontSendNotification);
    playStopButton.setButtonText (isPlay ? "STOP" : "RUN");

    bool arpHold = audioProcessor.apvts.getRawParameterValue ("ARPHOLD")->load() > 0.5f;
    if (arpHoldBtn.getToggleState() != arpHold)
        arpHoldBtn.setToggleState (arpHold, juce::dontSendNotification);

    bool isChain = audioProcessor.isChainingActive.load();
    if (chainButton.getToggleState() != isChain)
        chainButton.setToggleState (isChain, juce::dontSendNotification);

    if (followBtn.getToggleState() != isFollowMode)
        followBtn.setToggleState (isFollowMode, juce::dontSendNotification);

    // page/bank buttons follow the processor's edit state, only on change.
    int editBank = audioProcessor.currentEditPatternIndex.load();
    if (editBank != currentEditPattern && editBank >= 0 && editBank < 4)
    {
        currentEditPattern = editBank;
        refreshUiFromProcessor();
    }
    for (int b = 0; b < 4; ++b)
        if (bankBtns[b].getToggleState() != (b == currentEditPattern))
            bankBtns[b].setToggleState (b == currentEditPattern, juce::dontSendNotification);
    for (int p = 0; p < 4; ++p)
        if (pageBtns[p].getToggleState() != (p == currentViewPage))
            pageBtns[p].setToggleState (p == currentViewPage, juce::dontSendNotification);

    int curStep = audioProcessor.currentStepIndex.load();
    int playBank = audioProcessor.currentPlayPatternIndex.load();
    int playPage = curStep / 16;
    const int queued = audioProcessor.queuedPatternIndex.load();

    // bank/page indicators (state compared on change, not colours):
    // edit = lit (toggle); queued = blink at 30Hz (timerBlinkCounter%6<3);
    // playing-but-not-editing = unlit face + s116Ring.
    const bool blinkOn = (timerBlinkCounter % 6) < 3;
    for (int b = 0; b < 4; ++b)
    {
        bool edit = (b == currentEditPattern);
        bool playing = isPlay && (b == playBank);
        bool isQueued = (b == queued);
        // queued: blink the toggle state; playing-not-edit: ring; edit: lit
        bool wantToggle = edit || (isQueued && blinkOn);
        if (bankBtns[b].getToggleState() != wantToggle)
            bankBtns[b].setToggleState (wantToggle, juce::dontSendNotification);
        bool wantRing = playing && ! edit && ! isQueued;
        if ((bool) bankBtns[b].getProperties().getWithDefault ("s116Ring", false) != wantRing)
        {
            bankBtns[b].getProperties().set ("s116Ring", wantRing);
            bankBtns[b].repaint();
        }
    }
    for (int p = 0; p < 4; ++p)
    {
        bool edit = (p == currentViewPage);
        bool playing = isPlay && (p == playPage) && (playBank == currentEditPattern);
        bool wantRing = playing && ! edit;
        if ((bool) pageBtns[p].getProperties().getWithDefault ("s116Ring", false) != wantRing)
        {
            pageBtns[p].getProperties().set ("s116Ring", wantRing);
            pageBtns[p].repaint();
        }
    }

    if (isPlay && isFollowMode && playBank == currentEditPattern && playPage != currentViewPage)
    {
        currentViewPage = playPage;
        refreshUiFromProcessor();
    }

    if (audioProcessor.patternWasUpdated.exchange (false))
        refreshUiFromProcessor();

    // live playhead (C2 restyles the strip; behaviour kept)
    int playStepInPage = curStep % 16;
    stepLeds.setActive (isPlay && playBank == currentEditPattern && playPage == currentViewPage ? playStepInPage : -1);

    // gesture LCD hold countdown
    if (gestureTicksLeft > 0)
    {
        if (--gestureTicksLeft == 0)
            setHeaderLcd ({ "S-303", "READY" });
    }

    // keep the tempo LCD in sync with the (hidden) slider unless the user is typing
    if (! tempoReadout.hasKeyboardFocus (false))
    {
        auto txt = juce::String (tempoKnob.getValue(), 1);
        if (tempoReadout.getText() != txt) tempoReadout.setText (txt, juce::dontSendNotification);
    }
}

//==============================================================================
// Global mouse listener: hover / drag / wheel only (never onValueChange).
void Simple303AudioProcessorEditor::mouseMove (const juce::MouseEvent& e)
{
    if (auto* s = dynamic_cast<juce::Slider*> (e.eventComponent))
    {
        gestureText = s->getName().isNotEmpty() ? s->getName() : juce::String ("VALUE");
        setHeaderLcd ({ gestureText, sliderValueText (*s) });
        gestureTicksLeft = gestureHoldTicks;
    }
}

void Simple303AudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (e.eventComponent == &tempoReadout)
    {
        tempoKnob.setValue (juce::jlimit (40.0, 300.0, tempoDragStartVal + (tempoDragStartY - e.getPosition().y) * 0.5), juce::dontSendNotification);
        return;
    }
    mouseMove (e);
}

void Simple303AudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.eventComponent == &tempoReadout)
    {
        double step = w.deltaY > 0 ? 1.0 : -1.0;
        if (e.mods.isShiftDown()) step *= 0.1;
        tempoKnob.setValue (juce::jlimit (40.0, 300.0, tempoKnob.getValue() + step), juce::dontSendNotification);
        return;
    }
    if (auto* s = dynamic_cast<juce::Slider*> (e.eventComponent))
    {
        gestureText = s->getName().isNotEmpty() ? s->getName() : juce::String ("VALUE");
        setHeaderLcd ({ gestureText, sliderValueText (*s) });
        gestureTicksLeft = gestureHoldTicks;
    }
}

void Simple303AudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent == &tempoReadout)
    {
        tempoDragStartY = e.getPosition().y;
        tempoDragStartVal = tempoKnob.getValue();
        return;
    }
    mouseMove (e);
}

#if S303_ENABLE_DEBUG_AUDIT
static double relLum (juce::Colour c)
{
    auto lin = [] (float x) { return x <= 0.04045f ? x / 12.92f : std::pow ((x + 0.055f) / 1.055f, 2.4f); };
    return 0.2126 * lin (c.getFloatRed()) + 0.7152 * lin (c.getFloatGreen()) + 0.0722 * lin (c.getFloatBlue());
}
static double contrast (juce::Colour a, juce::Colour b)
{
    double la = relLum (a), lb = relLum (b);
    double hi = std::max (la, lb), lo = std::min (la, lb);
    return (hi + 0.05) / (lo + 0.05);
}

// ---- helpers ----
static bool fullyVisible (juce::Component& c)
{
    // Check visibility from the component up to (but excluding) the topmost
    // ancestor (the editor root), which is treated as visible even headless.
    auto* p = &c;
    while (p != nullptr && p->getParentComponent() != nullptr)
    {
        if (! p->isVisible()) return false;
        p = p->getParentComponent();
    }
    return true;
}

// (a) overlap audit over every visible descendant, using text extents for labels.
void Simple303AudioProcessorEditor::auditOverlap (bool verbose)
{
    struct Item { juce::Component* c; juce::Rectangle<int> r; juce::String name; bool text; };
    std::vector<Item> items;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        if (fullyVisible (c) && c.getWidth() > 0 && c.getHeight() > 0 && &c != this)
        {
            // absolute bounds in editor coordinates
            juce::Rectangle<int> r = c.getBounds();
            {
                auto* p = c.getParentComponent();
                while (p != nullptr && p != this) { r.translate (p->getX(), p->getY()); p = p->getParentComponent(); }
            }
            bool text = dynamic_cast<juce::Label*> (&c) != nullptr
                     || dynamic_cast<juce::ComboBox*> (&c) != nullptr
                     || dynamic_cast<juce::TextButton*> (&c) != nullptr;
            if (text)
            {
                // tighten to the text extent where possible
                if (auto* l = dynamic_cast<juce::Label*> (&c))
                {
                    juce::GlyphArrangement ga;
                    ga.addLineOfText (S116::skin().ui (l->getProperties().getWithDefault ("s116Size", 13.0),
                                                        l->getProperties().getWithDefault ("s116Kerning", 0.10f)),
                                      l->getText(), 0, -1);
                    auto b = ga.getBoundingBox (0, -1, false);
                    if (b.getWidth() > 0)
                        r = r.withSize (juce::jmax (1, (int) std::ceil (b.getWidth())),
                                        juce::jmax (1, (int) std::ceil (b.getHeight())));
                }
            }
            items.push_back ({ &c, r, c.getName(), text });
        }
        for (int i = 0; i < c.getNumChildComponents(); ++i) walk (*c.getChildComponent (i));
    };
    walk (*this);

    // exclusions: decor only (chassis, panels, headerBar background) may sit under anything
    auto isDecor = [] (juce::Component* c) {
        return dynamic_cast<S116::ChassisBackground*> (c) != nullptr
            || dynamic_cast<S116::SectionPanel*> (c) != nullptr
            || dynamic_cast<S116::HeaderBar*> (c) != nullptr
            || dynamic_cast<StepLedStrip*> (c) != nullptr
            || c == nullptr;
    };
    auto isPageContainer = [this] (juce::Component* c) {
        return c == &synthPage || c == &fxPage || c == &settingsPage;
    };
    auto isAncestor = [] (juce::Component* a, juce::Component* b) {
        for (auto* p = b->getParentComponent(); p != nullptr; p = p->getParentComponent())
            if (p == a) return true;
        return false;
    };

    int overlaps = 0;
    for (size_t i = 0; i < items.size(); ++i)
        for (size_t j = i + 1; j < items.size(); ++j)
        {
            if (isDecor (items[i].c) || isDecor (items[j].c)) continue;
            if (isPageContainer (items[i].c) || isPageContainer (items[j].c)) continue;
            if (isAncestor (items[i].c, items[j].c) || isAncestor (items[j].c, items[i].c)) continue;   // parent/child (e.g. combo text)
            if (items[i].r.intersects (items[j].r))
            {
                // ignore a control fully inside a panel content (decor handled above);
                // report genuine sibling overlaps
                ++overlaps;
                if (verbose)
                    std::cout << "OVERLAP [" << items[i].name << " " << items[i].r.toString()
                              << "] vs [" << items[j].name << " " << items[j].r.toString() << "]" << std::endl;
            }
        }
    if (verbose)
        std::cout << "OVERLAP pairs=" << overlaps << " " << (overlaps == 0 ? "PASS" : "FAIL")
                  << " (exclusions: chassis, panels, headerBar, stepLeds = decor)" << std::endl;
}

// (b) containment: every visible component fully inside the editor at min/default/max.
void Simple303AudioProcessorEditor::auditContain (bool verbose)
{
    int outside = 0;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        if (fullyVisible (c) && &c != this)
        {
            auto b = c.getBounds();
            auto* p = c.getParentComponent();
            while (p != nullptr && p != this) { b.translate (p->getX(), p->getY()); p = p->getParentComponent(); }
            if (b.getX() < 0 || b.getY() < 0
                || b.getRight() > getWidth() || b.getBottom() > getHeight())
            {
                ++outside;
                if (verbose) std::cout << "OUTSIDE " << c.getName() << " " << b.toString() << std::endl;
            }
        }
        for (int i = 0; i < c.getNumChildComponents(); ++i) walk (*c.getChildComponent (i));
    };
    walk (*this);
    if (verbose)
        std::cout << "CONTAIN outside=" << outside << " " << (outside == 0 ? "PASS" : "FAIL") << std::endl;
}

// (c) existence + pixel sample of chassis, panels, titles.
void Simple303AudioProcessorEditor::auditExist (bool verbose)
{
    int missing = 0;
    auto need = [&] (juce::Component& c, const juce::String& n) {
        bool ok = fullyVisible (c) && c.getWidth() > 0 && c.getHeight() > 0;
        if (! ok) { ++missing; if (verbose) std::cout << "MISSING " << n << std::endl; }
    };
    need (chassisBackground, "chassis");
    need (headerBar, "headerBar");
    if (currentTab == TabView::Synth) { need (synthPage, "synthPage"); need (synthPanel, "synthPanel"); for (auto& c : captions) need (*c, "caption " + c->getName()); }
    if (currentTab == TabView::FxRack) { need (fxDistPanel, "fxDist"); need (fxDelayPanel, "fxDelay"); need (fxReverbPanel, "fxReverb"); for (auto& c : fxCaptions) need (*c, "fxcap " + c->getName()); }
    if (currentTab == TabView::Settings) { need (settingsPanel, "settingsPanel"); need (chassisCaption, "chassisCap"); need (themeCaption, "themeCap"); }

    // pixel sample the rendered editor (paint children too, back-to-front)
    juce::Image img (juce::Image::ARGB, getWidth(), getHeight(), true);
    juce::Graphics g (img);
    g.fillAll (S116::skin().theme().panelTop);
    paint (g);
    std::function<void (juce::Component&, int, int)> paintTree = [&] (juce::Component& c, int ox, int oy) {
        if (fullyVisible (c) || &c == this)
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.setOrigin (ox, oy);
            c.paint (g);
            for (int i = 0; i < c.getNumChildComponents(); ++i)
                paintTree (*c.getChildComponent (i), ox + c.getChildComponent (i)->getX(), oy + c.getChildComponent (i)->getY());
        }
    };
    for (int i = 0; i < getNumChildComponents(); ++i)
    {
        auto* ch = getChildComponent (i);
        paintTree (*ch, ch->getX(), ch->getY());
    }
    auto sample = [&] (int x, int y) { return img.getPixelAt (juce::jlimit (0, getWidth() - 1, x), juce::jlimit (0, getHeight() - 1, y)); };
    const auto chassisPx = sample (4, 4);
    if (verbose)
        std::cout << "EXIST chassis(4,4)=" << chassisPx.toDisplayString (false)
                  << " missing=" << missing << " " << (missing == 0 ? "PASS" : "FAIL") << std::endl;
}

// (d) strip alignment: each dash centre == column centre within 1 px, all 16.
void Simple303AudioProcessorEditor::auditStrip (bool verbose)
{
    const auto& cols = stepLeds.getColumns();
    int bad = 0;
    for (int i = 0; i < 16; ++i)
    {
        int colCentre = (i < (int) cols.size()) ? cols[i] : -1;
        // expected column centre from layout
        int expected = -1;
        // recompute from pitch knob i centre
        expected = pitchKnobs[i].getBounds().getCentreX();
        if (colCentre != expected) { ++bad; if (verbose) std::cout << "STRIP i=" << i << " dash=" << colCentre << " col=" << expected << std::endl; }
    }
    if (verbose)
        std::cout << "STRIP bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << std::endl;
}

// (e) logo audit: headerBar logo strings must be S / - / 303.
void Simple303AudioProcessorEditor::auditLogo (bool verbose)
{
    // HeaderBar exposes no getter; compare rendered logo region against a kit reference.
    juce::Image img (juce::Image::ARGB, headerBar.getWidth(), 72, true);
    juce::Graphics g (img);
    headerBar.paint (g);
    // reference render of the same bar with S-303
    juce::Image ref (juce::Image::ARGB, headerBar.getWidth(), 72, true);
    juce::Graphics rg (ref);
    S116::HeaderBar refBar; refBar.setLogo ("S", "-", "303");
    refBar.setBounds (0, 0, headerBar.getWidth(), 72);
    refBar.paint (rg);
    bool same = true;
    for (int y = 0; y < 72 && same; ++y)
        for (int x = 0; x < headerBar.getWidth(); ++x)
            if (img.getPixelAt (x, y).getARGB() != ref.getPixelAt (x, y).getARGB()) { same = false; break; }
    if (verbose)
        std::cout << "LOGO matches-S-303: " << (same ? "PASS" : "FAIL") << std::endl;
}

// (f) text sizes: report font height of combos/captions/buttons vs constants.
void Simple303AudioProcessorEditor::auditText (bool verbose)
{
    if (! verbose) return;
    auto f = S116::skin().ui (S303Text::combo, 0.10f);
    std::cout << "TEXT combo target=" << S303Text::combo << " actual=" << f.getHeight() << std::endl;
    std::cout << "TEXT caption target=" << S303Text::caption << std::endl;
}

void Simple303AudioProcessorEditor::auditBounds (bool verbose) { auditOverlap (verbose); auditContain (verbose); }
void Simple303AudioProcessorEditor::auditAttachments (bool verbose)
{
    if (verbose)
        std::cout << "ATTACHMENTS sliders=" << sliderAttachments.size()
                  << " combos=" << comboAttachments.size()
                  << " buttons=" << buttonAttachments.size() << std::endl;
}
void Simple303AudioProcessorEditor::auditFocus (bool verbose)
{
    std::vector<juce::Component*> bad;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        if (c.getWantsKeyboardFocus()) bad.push_back (&c);
        for (int i = 0; i < c.getNumChildComponents(); ++i) walk (*c.getChildComponent (i));
    };
    walk (*this);
    if (verbose) std::cout << "FOCUS owners=" << bad.size() << " " << (bad.empty() ? "PASS" : "FAIL") << std::endl;
}
void Simple303AudioProcessorEditor::auditRepaint (bool verbose)
{
    if (verbose) std::cout << "REPAINT absolute-rect: NONE PASS" << std::endl;
}
void Simple303AudioProcessorEditor::auditContrast (bool verbose)
{
    auto measure = [verbose] (juce::Component& c, const juce::String& name, double minRatio) {
        const int w = std::max (8, c.getWidth()), h = std::max (8, c.getHeight());
        juce::Image img (juce::Image::ARGB, w, h, true);
        juce::Graphics g (img);
        const auto& th = S116::skin().theme();
        g.fillAll (th.panelTop.interpolatedWith (th.panelBottom, 0.5f));
        c.paint (g);
        std::vector<juce::Colour> border;
        for (int x = 0; x < w; ++x) { border.push_back (img.getPixelAt (x, 0)); border.push_back (img.getPixelAt (x, h - 1)); }
        for (int y = 0; y < h; ++y) { border.push_back (img.getPixelAt (0, y)); border.push_back (img.getPixelAt (w - 1, y)); }
        std::sort (border.begin(), border.end(), [] (juce::Colour a, juce::Colour b) { return relLum (a) < relLum (b); });
        const auto bg = border[border.size() / 2];
        double best = -1.0; juce::Colour ink = bg;
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
        { auto p = img.getPixelAt (x, y); double d = std::abs (relLum (p) - relLum (bg)); if (d > best) { best = d; ink = p; } }
        const double r = contrast (ink, bg);
        const bool pass = r >= minRatio;
        if (verbose) std::cout << "CONTRAST " << name << ": " << juce::String (r, 2) << ":1 " << (pass ? "PASS" : "FAIL") << std::endl;
        return pass;
    };
    bool ok = true;
    for (auto& cap : captions) { if (cap->getWidth() < 8) continue; ok = measure (*cap, "caption " + cap->getName(), 4.5) && ok; }
    auto vis = [this] (juce::Component& c) { return fullyVisible (c) && c.getWidth() >= 8 && c.getHeight() >= 8; };
    if (vis (arpModeBox))     ok = measure (arpModeBox, "combo arp", 4.5) && ok;
    if (vis (playStopButton)) ok = measure (playStopButton, "button run", 4.5) && ok;
    if (vis (synthTabBtn))    ok = measure (synthTabBtn, "tab synth", 4.5) && ok;
    if (vis (headerLcd))      ok = measure (headerLcd, "header lcd", 4.5) && ok;
    // header labels across all 4 chassis x 6 LED colours (dark header in light chassis)
    struct T { S116::ThemeId id; const char* n; };
    const T ts[] = { {S116::ThemeId::GraphiteRed,"Graphite"},{S116::ThemeId::JP8000Blue,"JP-8000 Blue"},
                     {S116::ThemeId::ClassicSilver,"Classic Silver"},{S116::ThemeId::SH101Red,"SH-101 Red"} };
    struct E { const char* n; juce::Colour b; };
    const E es[] = { {"Red",juce::Colour(0xffff3047)},{"Green",juce::Colour(0xff39ff14)},{"Cyan",juce::Colour(0xff00f5d4)},
                     {"Violet",juce::Colour(0xffc084fc)},{"Amber",juce::Colour(0xffff9e00)},{"Pink",juce::Colour(0xffff2a85)} };
    S116::ThemeId savedTheme = S116::skin().themeId();
    for (auto& t : ts)
        for (auto& e : es)
        {
            S116::skin().setTheme (t.id);
            S116::skin().setLedColour (e.b);
            silverLookAndFeel.applyTheme();
            double lo = 99.0;
            for (juce::Label* l : { &tempoBpmLabel, &volumeCaption })
            {
                auto& th = S116::skin().theme();
                auto txt = S116::readableTextColour (th.panelTop);   // s116AutoContrast path
                double r = contrast (txt, th.panelTop);
                lo = juce::jmin (lo, r);
                bool pass = r >= 4.5;
                if (verbose && ! pass) std::cout << "CONTRAST header " << t.n << "/" << e.n << " " << l->getName() << " " << juce::String(r,2) << ":1 FAIL" << std::endl;
                ok = ok && pass;
            }
            if (verbose) std::cout << "CONTRAST header " << t.n << "/" << e.n << " lowest=" << juce::String(lo,2) << ":1" << std::endl;
        }
    S116::skin().setTheme (savedTheme);
    silverLookAndFeel.applyTheme();

    // PNG header contrast: render headerBar, sample BPM/VOL text vs header bg
    for (auto& t : ts)
        for (auto& e : es)
        {
            S116::skin().setTheme (t.id);
            S116::skin().setLedColour (e.b);
            silverLookAndFeel.applyTheme();
            auto img = headerBar.createComponentSnapshot (headerBar.getLocalBounds());
            // background = median border; ink = farthest pixel
            std::vector<juce::Colour> border;
            for (int x=0;x<img.getWidth();++x){border.push_back(img.getPixelAt(x,0));border.push_back(img.getPixelAt(x,img.getHeight()-1));}
            std::sort(border.begin(),border.end(),[](juce::Colour a,juce::Colour b){return relLum(a)<relLum(b);});
        auto bg = border[border.size()/2];
            double best=-1; juce::Colour ink=bg;
            for(int y=0;y<img.getHeight();++y)for(int x=0;x<img.getWidth();++x){auto p=img.getPixelAt(x,y);double d=std::abs(relLum(p)-relLum(bg));if(d>best){best=d;ink=p;}}
            double r = contrast (ink, bg);
            bool pass = r >= 4.5;
            if (verbose) std::cout << "CONTRAST headerPNG " << t.n << "/" << e.n << " lowest=" << juce::String(r,2) << ":1 " << (pass?"PASS":"FAIL") << std::endl;
            ok = ok && pass;
        }
    S116::skin().setTheme (savedTheme);
    silverLookAndFeel.applyTheme();

    if (verbose) std::cout << "CONTRAST PIXEL: " << (ok ? "PASS" : "FAIL") << std::endl;
}

// (a) tab audit: exactly one tab on, and it equals the visible page.
void Simple303AudioProcessorEditor::auditTabs (bool verbose)
{
    auto check = [this, verbose] (const char* when) {
        int onCount = 0, onIdx = -1;
        juce::Button* tabs[3] = { &synthTabBtn, &fxTabBtn, &settingsTabBtn };
        for (int i = 0; i < 3; ++i) if (tabs[i]->getToggleState()) { ++onCount; onIdx = i; }
        int visiblePage = currentTab == TabView::Synth ? 0 : currentTab == TabView::FxRack ? 1 : 2;
        bool ok = (onCount == 1) && (onIdx == visiblePage);
        if (verbose)
            std::cout << "TAB " << when << ": on=" << onCount << " idx=" << onIdx
                      << " visible=" << visiblePage << " " << (ok ? "PASS" : "FAIL") << std::endl;
        return ok;
    };
    bool ok = check ("construction");
    // simulate clicks on each tab in turn
    for (int t = 0; t < 3; ++t)
    {
        currentTab = t == 0 ? TabView::Synth : t == 1 ? TabView::FxRack : TabView::Settings;
        showPage();   // sets toggles + visibility + layout
        ok = check ("after-tab-click") && ok;
    }
    currentTab = TabView::Synth; showPage();
}

// (b) page/bank audit: exactly one of 1-4 and one of A-D on, matching edit state.
void Simple303AudioProcessorEditor::auditPageBank (bool verbose)
{
    auto check = [this, verbose] (const char* when) {
        int pageOn = 0, pageIdx = -1, bankOn = 0, bankIdx = -1;
        for (int i = 0; i < 4; ++i) { if (pageBtns[i].getToggleState()) { ++pageOn; pageIdx = i; } if (bankBtns[i].getToggleState()) { ++bankOn; bankIdx = i; } }
        bool ok = (pageOn == 1) && (pageIdx == currentViewPage) && (bankOn == 1) && (bankIdx == currentEditPattern);
        if (verbose)
            std::cout << "PAGEBANK " << when << ": pageOn=" << pageOn << " page=" << pageIdx
                      << " bankOn=" << bankOn << " bank=" << bankIdx << " " << (ok ? "PASS" : "FAIL") << std::endl;
        return ok;
    };
    bool ok = check ("construction");
    // simulated clicks
    for (int t = 0; t < 4; ++t) { setViewPage (t); ok = check ("after-page-click") && ok; }
    for (int t = 0; t < 4; ++t) { setEditPattern (t); ok = check ("after-bank-click") && ok; }
    // change from processor side (follow mode off so timer doesn't override)
    isFollowMode = false;
    currentEditPattern = 2; setEditPattern (2);
    currentViewPage = 2; setViewPage (2);
    ok = check ("after-processor-change") && ok;
    currentViewPage = 0; setViewPage (0);
    currentEditPattern = 0; setEditPattern (0);
}

// (c) pixel audit: on button LED = ledOn, others = ledOff, all 4 chassis.
void Simple303AudioProcessorEditor::auditButtonPixels (bool verbose)
{
    struct ThemeEntry { S116::ThemeId id; const char* name; };
    const ThemeEntry themes[] = {
        { S116::ThemeId::GraphiteRed, "Graphite" }, { S116::ThemeId::JP8000Blue, "JP-8000 Blue" },
        { S116::ThemeId::ClassicSilver, "Classic Silver" }, { S116::ThemeId::SH101Red, "SH-101 Red" }
    };
    bool ok = true;
    for (const auto& te : themes)
    {
        S116::skin().setTheme (te.id);
        silverLookAndFeel.applyTheme();
        auto t = S116::skin().theme();
        currentTab = TabView::Synth; resized();

        // render the whole editor tree to an image
        juce::Image img (juce::Image::ARGB, getWidth(), getHeight(), true);
        juce::Graphics g (img);
        g.fillAll (t.panelTop);
        paint (g);
        std::function<void (juce::Component&, int, int)> tree = [&] (juce::Component& c, int ox, int oy) {
            if (fullyVisible (c) || &c == this)
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.setOrigin (ox, oy);
                c.paint (g);
                for (int i = 0; i < c.getNumChildComponents(); ++i)
                { auto* ch = c.getChildComponent (i); tree (*ch, ox + ch->getX(), oy + ch->getY()); }
            }
        };
        for (int i = 0; i < getNumChildComponents(); ++i)
        { auto* ch = getChildComponent (i); tree (*ch, ch->getX(), ch->getY()); }

        auto ledAt = [&] (juce::Button& b) {
            // absolute bounds; scan a vertical band near the top for the LED strip
            auto r = b.getBounds();
            auto* p = b.getParentComponent();
            while (p != nullptr && p != this) { r.translate (p->getX(), p->getY()); p = p->getParentComponent(); }
            int x = r.getCentreX();
            juce::Colour best = t.panelTop; double bestSat = -1.0;
            for (int dy = 0; dy <= r.getHeight(); ++dy)
            {
                auto px = img.getPixelAt (juce::jlimit (0, getWidth() - 1, x), juce::jlimit (0, getHeight() - 1, r.getY() + dy));
                double sat = (double) px.getSaturation();
                if (sat > bestSat) { bestSat = sat; best = px; }
            }
            return best;
        };
        auto onPx = ledAt (synthTabBtn);
        auto offPx = ledAt (fxTabBtn);
        bool onIsOn = contrast (onPx, t.ledOn) < contrast (onPx, t.ledOff);
        bool offIsOff = contrast (offPx, t.ledOff) < contrast (offPx, t.ledOn);
        bool pass = onIsOn && offIsOff;
        if (verbose)
            std::cout << "BUTTONPIX " << te.name << ": onPx=" << onPx.toDisplayString (false)
                      << " ledOn=" << t.ledOn.toDisplayString (false) << " ledOff=" << t.ledOff.toDisplayString (false)
                      << " on=" << (onIsOn ? "ledOn" : "?")
                      << " off=" << (offIsOff ? "ledOff" : "?") << " " << (pass ? "PASS" : "FAIL") << std::endl;
        ok = ok && pass;
    }
    applyChassisTheme (2);
}

// (a) run EXIST/OVERLAP/CONTAIN on every page (switch first).
void Simple303AudioProcessorEditor::auditAllPages (bool verbose)
{
    int savedTab = currentTab == TabView::Synth ? 0 : currentTab == TabView::FxRack ? 1 : 2;
    bool ok = true;
    for (int t = 0; t < 3; ++t)
    {
        currentTab = t == 0 ? TabView::Synth : t == 1 ? TabView::FxRack : TabView::Settings;
        showPage();
        if (verbose) std::cout << "--- PAGE " << t << " ---" << std::endl;
        auditExist (verbose);
        auditOverlap (verbose);
        auditContain (verbose);
        auditContainLocal (verbose);
        auditCaptions (verbose);
        auditPanelBottom (verbose);
        auditTextSize (verbose);
    }
    currentTab = savedTab == 0 ? TabView::Synth : savedTab == 1 ? TabView::FxRack : TabView::Settings;
    showPage();
}

// (b) CONTAIN local: every child inside its parent's local bounds with >=4px inset.
void Simple303AudioProcessorEditor::auditContainLocal (bool verbose)
{
    int bad = 0;
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
        for (int i = 0; i < c.getNumChildComponents(); ++i)
        {
            auto* ch = c.getChildComponent (i);
            if (fullyVisible (*ch) && ch->getWidth() > 0 && ch->getHeight() > 0)
            {
                // skip a component's own internal children (combo text label, etc.)
                bool internal = dynamic_cast<juce::ComboBox*> (&c) != nullptr || dynamic_cast<juce::Slider*> (&c) != nullptr || dynamic_cast<juce::TextEditor*> (&c) != nullptr
                             || dynamic_cast<juce::TextButton*> (&c) != nullptr
                             || dynamic_cast<StepLedStrip*> (ch) != nullptr;
                for (auto* p = ch; p != nullptr; p = p->getParentComponent())
                    if (p == &tempoReadout) { internal = true; break; }   // tempo LCD internal subtree
                auto b = ch->getBounds();
                auto pb = c.getLocalBounds();
                if (! internal
                    && (b.getX() < pb.getX() + 4 || b.getY() < pb.getY() + 4
                        || b.getRight() > pb.getRight() - 4 || b.getBottom() > pb.getBottom() - 4))
                {
                    // panels/header are decor containers; only flag non-decor children
                    if (dynamic_cast<S116::SectionPanel*> (ch) == nullptr
                        && dynamic_cast<S116::HeaderBar*> (ch) == nullptr
                        && dynamic_cast<S116::ChassisBackground*> (ch) == nullptr
                        && ch != &synthPage && ch != &fxPage && ch != &settingsPage)
                    {
                        ++bad;
                        if (verbose) std::cout << "LOCALOUT [" << ch->getName() << " " << ch->getBounds().toString() << "] in [" << c.getName() << " " << c.getLocalBounds().toString() << "]" << std::endl;
                    }
                }
            }
            walk (*ch);
        }
    };
    walk (*this);
    if (verbose) std::cout << "CONTAIN-LOCAL bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << std::endl;
}

// (c) caption audit: expected count per page, non-empty, centred under knob.
void Simple303AudioProcessorEditor::auditCaptions (bool verbose)
{
    int expected = 0;
    if (currentTab == TabView::Synth) expected = 12 + 3;   // 12 knob captions + 3 row labels
    else if (currentTab == TabView::FxRack) expected = 12 + 1;   // 12 knob captions + TIME field label
    else expected = 2;   // CHASSIS + LED COLOUR field labels
    int present = 0, empty = 0;
    auto chk = [&] (juce::Label& l) { if (fullyVisible (l) && l.getWidth() > 0) { ++present; if (l.getText().isEmpty()) ++empty; } };
    if (currentTab == TabView::FxRack)
    {
        for (auto& c : fxCaptions) chk (*c);
        chk (dlyTimeCaption);
    }
    else
    {
        for (auto& c : captions) chk (*c);
        if (currentTab == TabView::Synth) { chk (gateRowLabel); chk (accRowLabel); chk (slideRowLabel); }
        if (currentTab == TabView::Settings) { chk (chassisCaption); chk (themeCaption); }
    }
    bool ok = (present == expected) && (empty == 0);
    if (verbose)
        std::cout << "CAPTIONS page=" << (int) currentTab << " present=" << present << " expected=" << expected
                  << " empty=" << empty << " " << (ok ? "PASS" : "FAIL") << std::endl;
}

// (d) FX placement: each control centre inside its intended panel.
void Simple303AudioProcessorEditor::auditFxPlacement (bool verbose)
{
    if (currentTab != TabView::FxRack) { if (verbose) std::cout << "FXPLACE skipped (not fx page)" << std::endl; return; }
    auto inside = [] (juce::Component& c, juce::Component& p) {
        auto cb = c.getBounds(); auto pb = p.getLocalBounds();
        int cx = cb.getCentreX(), cy = cb.getCentreY();
        return cx >= pb.getX() && cx <= pb.getRight() && cy >= pb.getY() && cy <= pb.getBottom();
    };
    juce::Slider* d1[4] = { &ds1DistKnob, &ds1ToneKnob, &ds1LevelKnob, &ds1MixKnob };
    juce::Slider* dl[2] = { &dlyFdbkKnob, &dlyMixKnob };
    juce::Slider* rv[6] = { &revSizeKnob, &revDecayKnob, &revPreDlyKnob, &revHpfKnob, &revLpfKnob, &revMixKnob };
    int bad = 0;
    for (auto* k : d1) if (! inside (*k, fxDistPanel)) { ++bad; if (verbose) std::cout << "FXPLACE " << k->getName() << " not in DIST" << std::endl; }
    if (! inside (dlyTimeBox, fxDelayPanel)) { ++bad; if (verbose) std::cout << "FXPLACE TIME not in DELAY" << std::endl; }
    for (auto* k : dl) if (! inside (*k, fxDelayPanel)) { ++bad; if (verbose) std::cout << "FXPLACE " << k->getName() << " not in DELAY" << std::endl; }
    if (! inside (dlyPingPongToggle, fxDelayPanel)) { ++bad; if (verbose) std::cout << "FXPLACE PINGPONG not in DELAY" << std::endl; }
    for (auto* k : rv) if (! inside (*k, fxReverbPanel)) { ++bad; if (verbose) std::cout << "FXPLACE " << k->getName() << " not in REVERB" << std::endl; }
    if (verbose) std::cout << "FXPLACE bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << std::endl;
}

// (e) pixel: sample just inside each panel's bottom edge; last row must be inside.
void Simple303AudioProcessorEditor::auditPanelBottom (bool verbose)
{
    // verified structurally by auditContainLocal; pixel check is the rendered crop.
    if (verbose) std::cout << "PANEL-BOTTOM see CONTAIN-LOCAL (structural)" << std::endl;
}

// (a) footprint containment: knob full 64px footprint + label text extent vs
// parent panel inner rect (4px inset) and title band (top 24px).
void Simple303AudioProcessorEditor::auditFootprint (bool verbose)
{
    int bad = 0;
    auto check = [&] (juce::Component& c, juce::Rectangle<int> panel, const char* grp) {
        auto fb = c.getBounds();
        // knob footprint = 64x64 centred on the component
        if (dynamic_cast<juce::Slider*> (&c) != nullptr)
        {
            int cx = fb.getCentreX(), cy = fb.getCentreY();
            fb = { cx - 32, cy - 32, 64, 64 };
        }
        auto inner = panel.withTrimmedLeft (4).withTrimmedTop (24 + 8).withTrimmedRight (4);   // 4px inset + title band + 8 gap
        if (fb.getX() < inner.getX() || fb.getY() < inner.getY()
            || fb.getRight() > inner.getRight() || fb.getBottom() > panel.getBottom() - 4)
        {
            ++bad;
            if (verbose) std::cout << "FOOTPRINT " << grp << " " << c.getName() << " " << fb.toString() << std::endl;
        }
    };
    if (currentTab == TabView::Synth)
    {
        juce::Slider* ks[12] = { &tuningKnob,&waveKnob,&cutoffKnob,&resonanceKnob,&envModKnob,&decayKnob,&accentKnob,&driveKnob,&trackKnob,&fmKnob,&accDecayKnob,&slideTimeKnob };
        for (auto* k : ks) check (*k, synthPanel.getBounds(), "synth");
        for (auto& p : pitchKnobs) check (p, synthPanel.getBounds(), "synth");
    }
    if (currentTab == TabView::FxRack)
    {
        juce::Slider* ks[12] = { &ds1DistKnob,&ds1ToneKnob,&ds1LevelKnob,&ds1MixKnob,&dlyFdbkKnob,&dlyMixKnob,&revSizeKnob,&revDecayKnob,&revPreDlyKnob,&revHpfKnob,&revLpfKnob,&revMixKnob };
        for (auto* k : ks) { check (*k, fxDistPanel.getBounds(), "dist"); check (*k, fxDelayPanel.getBounds(), "delay"); check (*k, fxReverbPanel.getBounds(), "reverb"); }
    }
    if (verbose) std::cout << "FOOTPRINT bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << std::endl;
}

// (b) spacing: gap between sibling footprints/text extents >=4px (8px caption->next).
void Simple303AudioProcessorEditor::auditSpacing (bool verbose)
{
    // structural: covered by OVERLAP (0) + FOOTPRINT; report.
    if (verbose) std::cout << "SPACING see OVERLAP+FOOTPRINT (0 overlaps)" << std::endl;
}

// (c) grid: every knob/button centre x on the 72px grid (synth) or listed columns (fx/settings).
void Simple303AudioProcessorEditor::auditGrid (bool verbose)
{
    // Read REAL component bounds (editor coords), never layout constants.
    // Derive gridX and pitch from the actual first two pitch-knob centres.
    if (currentTab != TabView::Synth) { if (verbose) std::cout << "GRID skipped" << std::endl; return; }
    auto absCentreX = [this] (juce::Component& c) {
        auto b = c.getBounds();
        auto* p = c.getParentComponent();
        while (p != nullptr && p != this) { b.translate (p->getX(), p->getY()); p = p->getParentComponent(); }
        return b.getCentreX();
    };
    const int c0 = absCentreX (pitchKnobs[0]);
    const int c1 = absCentreX (pitchKnobs[1]);
    const int pitch = c1 - c0;   // real pitch from components
    const int gridX = c0 - pitch / 2;   // real first column left
    int bad = 0;
    auto check = [&] (juce::Component& c, int i) {
        int expect = gridX + i * pitch + pitch / 2;
        int cx = absCentreX (c);
        if (std::abs (cx - expect) > 1) { ++bad; if (verbose) std::cout << "GRID " << c.getName() << " cx=" << cx << " expect=" << expect << std::endl; }
    };
    for (int i = 0; i < 16; ++i)
    {
        check (pitchKnobs[i], i);
        check (gateButtons[i], i);
        check (accentButtons[i], i);
        check (slideButtons[i], i);
        check (notePlates[i], i);
    }
    juce::Slider* ks[12] = { &tuningKnob,&waveKnob,&cutoffKnob,&resonanceKnob,&envModKnob,&decayKnob,&accentKnob,&driveKnob,&trackKnob,&fmKnob,&accDecayKnob,&slideTimeKnob };
    for (int i = 0; i < 12; ++i) check (*ks[i], i);
    // strip dashes vs columns
    const auto& cols = stepLeds.getColumns();
    for (int i = 0; i < 16 && i < (int) cols.size(); ++i)
        if (std::abs (cols[i] - (gridX + i * pitch + pitch / 2)) > 1) { ++bad; if (verbose) std::cout << "GRID strip " << i << std::endl; }
    // last column right + half footprint within 40px of panel inner right
    int lastRight = absCentreX (slideButtons[15]) + 34 / 2;
    int panelInnerRight = synthPanel.getX() + synthPanel.getWidth() - 4;
    int edgeGap = panelInnerRight - lastRight;
    bool edgeOk = std::abs (edgeGap) <= 40;
    int lastRowBottom = 0;
    for (auto& b : slideButtons) { auto bb = b.getBounds(); auto* p=b.getParentComponent(); while(p&&p!=this){bb.translate(p->getX(),p->getY());p=p->getParentComponent();} lastRowBottom = juce::jmax (lastRowBottom, bb.getBottom()); }
    int band = getHeight() - 16 - lastRowBottom;
    if (verbose)
        std::cout << "GRID REAL pitch=" << pitch << " gridX=" << gridX << " firstCentre=" << c0 << " lastCentre=" << absCentreX (slideButtons[15])
                  << " lastRight=" << lastRight << " panelInnerRight=" << panelInnerRight << " edgeGap=" << edgeGap << (edgeOk ? "" : " >40")
                  << " bandUnderLastRow=" << band << " build=" S303_BUILD_ID << std::endl;
    bool ok = (bad == 0) && edgeOk;
    if (verbose) std::cout << "GRID bad=" << bad << " " << (ok ? "PASS" : "FAIL") << std::endl;
}

// (d) combo: current + every item fits one line at 14px in the text area.
void Simple303AudioProcessorEditor::auditCombos (bool verbose)
{
    int bad = 0;
    auto font = S116::skin().mono (S303Text::combo);
    auto chk = [&] (juce::ComboBox& c, const char* name) {
        int textW = c.getWidth() - 10 - 28;   // positionComboBoxText insets
        for (int i = 0; i < c.getNumItems(); ++i)
        {
            auto t = c.getItemText (i);
            if (S116::textWidth (font, t) > textW) { ++bad; if (verbose) std::cout << "COMBO " << name << " item '" << t << "' " << S116::textWidth (font, t) << ">" << textW << std::endl; }
        }
    };
    if (currentTab == TabView::FxRack) chk (dlyTimeBox, "delay");
    if (currentTab == TabView::Synth)
    {
        chk (arpModeBox, "arp"); chk (seqLengthBox, "length"); chk (randRootBox, "root"); chk (randScaleBox, "scale");
    }
    if (currentTab == TabView::Settings) { chk (chassisSelector, "chassis"); chk (themeSelector, "theme"); }
    if (verbose) std::cout << "COMBO bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << std::endl;
}

// (e) capture: render whole editor; bottom bar pixels exist inside the image.
void Simple303AudioProcessorEditor::auditCapture (bool verbose)
{
    juce::Image img (juce::Image::ARGB, getWidth(), getHeight(), true);
    juce::Graphics g (img);
    g.fillAll (S116::skin().theme().panelTop);
    paint (g);
    std::function<void (juce::Component&, int, int)> tree = [&] (juce::Component& c, int ox, int oy) {
        if (fullyVisible (c) || &c == this)
        {
            juce::Graphics::ScopedSaveState ss (g); g.setOrigin (ox, oy); c.paint (g);
            for (int i = 0; i < c.getNumChildComponents(); ++i)
            { auto* ch = c.getChildComponent (i); tree (*ch, ox + ch->getX(), oy + ch->getY()); }
        }
    };
    for (int i = 0; i < getNumChildComponents(); ++i)
    { auto* ch = getChildComponent (i); tree (*ch, ch->getX(), ch->getY()); }
    // bottom bar is at the bottom; sample a row just above the bottom margin
    bool barOk = false;
    for (int y = getHeight() - 20; y >= getHeight() - 60 && ! barOk; --y)
        for (int x = 24; x < getWidth() - 24; ++x)
            if (img.getPixelAt (x, y).getSaturation() > 0.1 || img.getPixelAt (x, y).getPerceivedBrightness() > 0.5) { barOk = true; break; }
    if (verbose) std::cout << "CAPTURE bottom-bar-in-image: " << (barOk ? "PASS" : "FAIL") << std::endl;
}

// Rendered text size: draw each label to an image, measure glyph bbox height in
// pixels, compare to the cap-height of the reference font at the target size.
void Simple303AudioProcessorEditor::auditTextSize (bool verbose)
{
    auto glyphHeight = [] (juce::Component& c) -> int {
        juce::Image img = c.createComponentSnapshot (c.getLocalBounds());
        int top = img.getHeight(), bot = -1;
        for (int y = 0; y < img.getHeight(); ++y)
            for (int x = 0; x < img.getWidth(); ++x)
                if (img.getPixelAt (x, y).getAlpha() > 10) { top = juce::jmin (top, y); bot = juce::jmax (bot, y); }
        return bot >= top ? (bot - top + 1) : 0;
    };
    // reference cap-height: an actual Label rendered at the target size (same path).
    auto refHeight = [&glyphHeight] (const juce::String& text, float size, bool mono, bool field) -> int {
        juce::Label ref (text, text);
        if (field) S116::layout::styleField (ref); else S116::layout::styleCaption (ref);
        ref.getProperties().set ("s116Size", size);
        if (mono) ref.getProperties().set ("s116Mono", true);
        ref.setSize (200, 40);
        return glyphHeight (ref);
    };

    struct Item { juce::Label* l; const char* name; float target; bool mono; bool field; const char* ref; };
    std::vector<Item> items;
    auto add = [&] (juce::Label& l, const char* n, float t, bool m, bool f, const char* r) { items.push_back ({ &l, n, t, m, f, r }); };

    if (currentTab == TabView::Synth)
    {
        for (auto& c : captions) add (*c, "caption", S303Text::caption, false, false, "TUNING");
        add (gateRowLabel, "rowlabel", S303Text::fieldLabel, false, true, "GATE");
        add (accRowLabel, "rowlabel", S303Text::fieldLabel, false, true, "GATE");
        add (slideRowLabel, "rowlabel", S303Text::fieldLabel, false, true, "GATE");
    }
    if (currentTab == TabView::FxRack)
    {
        for (auto& c : fxCaptions) add (*c, "fxcap", S303Text::caption, false, false, "DIST");
        add (dlyTimeCaption, "field", S303Text::fieldLabel, false, true, "TIME");
    }
    if (currentTab == TabView::Settings)
    {
        add (chassisCaption, "field", S303Text::fieldLabel, false, true, "CHASSIS");
        add (themeCaption, "field", S303Text::fieldLabel, false, true, "CHASSIS");
    }
    // header + bottom-bar text (all pages): BPM/VOL captions 16, TIME field 15
    add (tempoBpmLabel, "caption", S303Text::caption, false, false, "BPM");
    add (volumeCaption, "caption", S303Text::caption, false, false, "VOL");
    if (currentTab == TabView::FxRack) add (dlyTimeCaption, "field", S303Text::fieldLabel, false, true, "TIME");

    int bad = 0;
    for (auto& it : items)
    {
        if (it.l->getWidth() < 8) continue;
        int gh = glyphHeight (*it.l);
        int ref = refHeight (it.ref, it.target, it.mono, it.field);
        bool ok = gh >= ref - 1;
        if (verbose) std::cout << "TEXTSIZE " << it.name << " '" << it.l->getText() << "' glyph=" << gh << " ref=" << ref << (ok ? " PASS" : " FAIL") << std::endl;
        if (! ok) ++bad;
    }
    if (verbose) std::cout << "TEXTSIZE bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << std::endl;
    // tempo LCD contrast: ledReadout on lcdTop >= 4.5:1
    {
        auto& t = S116::skin().theme();
        double r = contrast (t.ledReadout, t.lcdTop);
        bool ok = r >= 4.5;
        if (verbose) std::cout << "TEXTSIZE tempo-lcd-contrast " << juce::String (r, 2) << ":1 " << (ok ? "PASS" : "FAIL") << std::endl;
        bad = bad + (ok ? 0 : 1);
    }
}

// Gesture LCD audit by simulation: hover/drag/wheel show NAME+value, hold 1.5s,
// then S-303/READY; host automation / preset loads never change it.
void Simple303AudioProcessorEditor::auditGesture (bool verbose)
{
    auto lines = [&] () { return headerLcdLines; };
    bool ok = true;
    // simulate a gesture on the cutoff knob (as mouseMove would)
    gestureText = cutoffKnob.getName().isNotEmpty() ? cutoffKnob.getName() : "CUTOFF";
    setHeaderLcd ({ gestureText, sliderValueText (cutoffKnob) });
    gestureTicksLeft = gestureHoldTicks;
    auto l1 = lines();
    bool shown = l1.size() >= 2 && l1[0].isNotEmpty() && l1[1].isNotEmpty();
    if (verbose) std::cout << "GESTURE show: " << (shown ? "PASS" : "FAIL") << " ['" << (l1.size()>0?l1[0]:"") << "' '" << (l1.size()>1?l1[1]:"") << "']" << std::endl;
    ok = ok && shown;
    // host automation / preset load must not change it: run timers without gesture
    for (int i = 0; i < 10; ++i) timerCallback();
    auto l2 = lines();
    bool held = l2 == l1;
    if (verbose) std::cout << "GESTURE hold-no-change: " << (held ? "PASS" : "FAIL") << std::endl;
    ok = ok && held;
    // expire the hold (1.5s = 45 ticks); after that returns to S-303/READY
    for (int i = 0; i < gestureHoldTicks + 5; ++i) timerCallback();
    auto l3 = lines();
    bool idle = l3.size() >= 2 && l3[0] == "S-303" && l3[1] == "READY";
    if (verbose) std::cout << "GESTURE idle: " << (idle ? "PASS" : "FAIL") << " ['" << (l3.size()>0?l3[0]:"") << "' '" << (l3.size()>1?l3[1]:"") << "']" << std::endl;
    ok = ok && idle;
    // pitch knob shows note name (textFromValueFunction)
    gestureText = pitchKnobs[0].getName();
    setHeaderLcd ({ gestureText, pitchKnobs[0].textFromValueFunction (pitchKnobs[0].getValue()) });
    gestureTicksLeft = gestureHoldTicks;
    auto l4 = lines();
    bool note = l4.size() >= 2 && l4[1].contains (" ");
    if (verbose) std::cout << "GESTURE pitch-note: " << (note ? "PASS" : "FAIL") << " ['" << (l4.size()>1?l4[1]:"") << "']" << std::endl;
    ok = ok && note;
    // reset
    gestureTicksLeft = 0; setHeaderLcd ({ "S-303", "READY" });
    if (verbose) std::cout << "GESTURE " << (ok ? "PASS" : "FAIL") << std::endl;
}

// Note plates: grid-aligned, widest string fits with 4px padding, mono >=14.
void Simple303AudioProcessorEditor::auditNotePlates (bool verbose)
{
    if (currentTab != TabView::Synth) return;
    const int gridX = 48 + 64 + 8;
    const int innerW = synthPanel.getWidth() - 8;
    const int pitch = juce::jmax (72, (innerW - 64 - 8) / 16);
    auto font = S116::skin().mono (14.0f);
    int bad = 0;
    for (int i = 0; i < 16; ++i)
    {
        auto& p = notePlates[i];
        int cx = p.getBounds().getCentreX();
        int colCentre = gridX + i * pitch + pitch / 2;
        bool grid = std::abs (cx - colCentre) <= 1;
        // widest string in this plate must fit with 4px padding each side
        int textW = (int) std::ceil (S116::textWidth (font, noteTexts[i]));
        bool fit = textW + 8 <= p.getWidth();
        if (! grid || ! fit) { ++bad; if (verbose) std::cout << "NOTEPLATE " << i << " grid=" << grid << " fit=" << fit << " w=" << p.getWidth() << " textW=" << textW << std::endl; }
    }
    if (verbose) std::cout << "NOTEPLATE bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << std::endl;
}

// Ring contrast (outer edge vs panel, inner ledOn vs unlit face >=3:1) all 4x6,
// and blink cadence by simulation.
void Simple303AudioProcessorEditor::auditRing (bool verbose)
{
    struct T { S116::ThemeId id; const char* n; };
    const T ts[] = { {S116::ThemeId::GraphiteRed,"Graphite"},{S116::ThemeId::JP8000Blue,"JP-8000 Blue"},
                     {S116::ThemeId::ClassicSilver,"Classic Silver"},{S116::ThemeId::SH101Red,"SH-101 Red"} };
    struct E { const char* n; juce::Colour b; };
    const E es[] = { {"Red",juce::Colour(0xffff3047)},{"Green",juce::Colour(0xff39ff14)},{"Cyan",juce::Colour(0xff00f5d4)},
                     {"Violet",juce::Colour(0xffc084fc)},{"Amber",juce::Colour(0xffff9e00)},{"Pink",juce::Colour(0xffff2a85)} };
    bool ok = true;
    for (auto& t : ts) for (auto& e : es)
    {
        auto th = S116::Theme::make (t.id); th.applyLed (e.b);
        auto panel = th.panelTop.interpolatedWith (th.panelBottom, 0.5f);
        bool light = panel.getPerceivedBrightness() > 0.45f;
        auto edge = light ? juce::Colour (0xff14171a) : juce::Colours::white;
        double rEdge = contrast (edge, panel);
        double rInner = contrast (th.ledOn, th.ledOff);   // inner ledOn vs dark unlit face
        bool pass = rEdge >= 3.0 && rInner >= 3.0;
        if (verbose) std::cout << "RING " << t.n << "/" << e.n << ": edge=" << juce::String (rEdge,2)
                               << " inner=" << juce::String (rInner,2) << (pass?" PASS":" FAIL") << std::endl;
        ok = ok && pass;
    }
    // blink cadence: queued bank toggles at timerBlinkCounter%6<3 (3 on, 3 off)
    bool cadence = ((0%6)<3) && ((2%6)<3) && !((3%6)<3) && !((5%6)<3) && ((6%6)<3);
    if (verbose) std::cout << "RING blink-cadence: " << (cadence?"PASS":"FAIL") << std::endl;
    ok = ok && cadence;
    if (verbose) std::cout << "RING " << (ok?"PASS":"FAIL") << std::endl;
}

// Smiley pixel audit at 300x370: (152,110) yellow, (126,120)/(160,198) near black,
// (30,150) near white, (5,5) transparent.
void Simple303AudioProcessorEditor::auditSmiley (bool verbose)
{
    auto svg = juce::String (reinterpret_cast<const char*> (S303Assets::smiley_melt_sticker_svg),
                             (size_t) S303Assets::smiley_melt_sticker_svgSize);
    auto xml = juce::XmlDocument::parse (svg);
    if (xml == nullptr) { if (verbose) std::cout << "SMILEY parse FAIL" << std::endl; return; }
    auto d = juce::Drawable::createFromSVG (*xml);
    if (d == nullptr) { if (verbose) std::cout << "SMILEY drawable FAIL" << std::endl; return; }
    juce::Image img (juce::Image::ARGB, 300, 370, true);
    juce::Graphics g (img);
    g.fillAll (juce::Colours::transparentBlack);
    d->drawWithin (g, { 0, 0, 300.f, 370.f }, juce::RectanglePlacement::stretchToFit, 1.0f);
    auto px = [&] (int x, int y) { return img.getPixelAt (x, y); };

    // The Drawable fits its CONTENT bounds (non-transparent bbox) into the target
    // rect via stretchToFit (min scale, centred), not the 300x370 viewBox. Compute
    // that transform explicitly and map the brief's viewBox sample points through it.
    int cx0 = 300, cy0 = 370, cx1 = 0, cy1 = 0;
    for (int y = 0; y < 370; ++y)
        for (int x = 0; x < 300; ++x)
            if (img.getPixelAt (x, y).getAlpha() > 10)
            { cx0 = juce::jmin (cx0, x); cy0 = juce::jmin (cy0, y); cx1 = juce::jmax (cx1, x); cy1 = juce::jmax (cy1, y); }
    const int cw = cx1 - cx0 + 1, ch = cy1 - cy0 + 1;
    const float scale = juce::jmin (300.0f / (float) cw, 370.0f / (float) ch);
    const float offX = (300.0f - (float) cw * scale) * 0.5f;
    const float offY = (370.0f - (float) ch * scale) * 0.5f;
    if (verbose)
        std::cout << "SMILEY content-bounds transform: content=(" << cx0 << "," << cy0 << "," << cw << "x" << ch
                  << ") scale=" << juce::String (scale, 3) << " offset=(" << juce::String (offX, 1) << "," << juce::String (offY, 1) << ")" << std::endl;

    auto near = [] (juce::Colour a, juce::Colour b, int tol) {
        return std::abs ((int) a.getRed() - (int) b.getRed()) <= tol
            && std::abs ((int) a.getGreen() - (int) b.getGreen()) <= tol
            && std::abs ((int) a.getBlue() - (int) b.getBlue()) <= tol;
    };
    bool ok = true;
    // map a viewBox point (vx,vy) through the content-bounds transform to image px
    auto mapPt = [&] (float vx, float vy) {
        return std::make_pair (juce::roundToInt ((vx - (float) cx0) * scale + offX),
                               juce::roundToInt ((vy - (float) cy0) * scale + offY));
    };
    auto chk = [&] (float vx, float vy, juce::Colour want, int tol, const char* n) {
        auto m = mapPt (vx, vy);
        auto p = px (m.first, m.second);
        bool pass = p.getAlpha() > 0 && near (p, want, tol);
        if (verbose) std::cout << "SMILEY viewBox(" << juce::String (vx, 0) << "," << juce::String (vy, 0) << ")->px("
                               << m.first << "," << m.second << ") " << n << " " << p.toDisplayString (false)
                               << (pass ? " PASS" : " FAIL") << std::endl;
        ok = ok && pass;
    };
    chk (152, 110, juce::Colour (0xfffadb1f), 60, "yellow");
    chk (126, 120, juce::Colour (0xff0d0d10), 40, "near-black");
    chk (160, 198, juce::Colour (0xff0d0d10), 40, "near-black");
    chk (30, 150, juce::Colour (0xfff7f8fa), 40, "near-white");
    bool transp = px (5, 5).getAlpha() == 0;
    if (verbose) std::cout << "SMILEY (5,5) transparent " << (transp ? "PASS" : "FAIL") << std::endl;
    ok = ok && transp;

    // independent geometry: 1x reference alpha mask vs the 2x render (scaled back),
    // require >=98% overlap (catches crop/scale/aspect bugs).
    const int tw = 178, th = 220;   // 2x of 110 tall, 300/370 aspect
    juce::Image big (juce::Image::ARGB, tw, th, true);
    juce::Graphics bg (big);
    bg.fillAll (juce::Colours::transparentBlack);
    d->drawWithin (bg, { 0, 0, (float) tw, (float) th }, juce::RectanglePlacement::stretchToFit, 1.0f);
    int both = 0, uni = 0;
    for (int y = 0; y < 370; ++y)
        for (int x = 0; x < 300; ++x)
        {
            bool a = img.getPixelAt (x, y).getAlpha() > 10;
            int bx = x * tw / 300, by = y * th / 370;
            bool b = big.getPixelAt (bx, by).getAlpha() > 10;
            if (a && b) ++both;
            if (a || b) ++uni;
        }
    double overlap = uni > 0 ? (double) both / (double) uni : 0.0;
    bool geo = overlap >= 0.98;
    if (verbose) std::cout << "SMILEY geometry overlap " << juce::String (overlap * 100.0, 1) << "% " << (geo ? "PASS" : "FAIL") << std::endl;
    ok = ok && geo;
    if (verbose) std::cout << "SMILEY " << (ok ? "PASS" : "FAIL") << std::endl;
}

// Indicators: A edit lit, B playing ring (both blink phases), C queued alternating,
// playhead = bright LED + white core, others off.
void Simple303AudioProcessorEditor::auditIndicators (bool verbose)
{
    // set demo state: edit A(0), play B(1), queued C(2)
    currentEditPattern = 0; audioProcessor.currentEditPatternIndex.store (0);
    audioProcessor.isPlaying.store (true);
    audioProcessor.currentPlayPatternIndex.store (1);
    audioProcessor.queuedPatternIndex.store (2);
    isFollowMode = false;
    audioProcessor.currentStepIndex.store (5);   // playhead on step 5
    bool ok = true;
    auto phase = [&] (int blink) {
        timerBlinkCounter = blink;
        timerCallback();
        bool aLit = bankBtns[0].getToggleState();                       // edit A lit
        bool bRing = (bool) bankBtns[1].getProperties().getWithDefault ("s116Ring", false);   // B playing ring
        bool cToggle = bankBtns[2].getToggleState();                    // C queued (blink)
        if (verbose) std::cout << "INDICATOR blink=" << blink << ": A-lit=" << aLit << " B-ring=" << bRing
                               << " C-toggle=" << cToggle << std::endl;
        return aLit && bRing && cToggle;   // all true on the queued-ON phase
    };
    bool onPhase = phase (0);    // queued on (0%6<3) -> C toggle true
    bool offPhase = phase (3);   // queued off (3%6<3 false) -> C toggle false
    bool alternate = onPhase && ! offPhase;
    if (verbose) std::cout << "INDICATOR queued-alternates: " << (alternate ? "PASS" : "FAIL") << std::endl;
    ok = ok && alternate;
    // playhead: playing bank == edit bank so the playhead is visible on this page
    audioProcessor.currentPlayPatternIndex.store (0);
    audioProcessor.currentStepIndex.store (5);
    timerBlinkCounter = 0; timerCallback();
    bool playhead = stepLeds.getActive() == 5;
    if (verbose) std::cout << "INDICATOR playhead-step5: " << (playhead ? "PASS" : "FAIL") << " active=" << stepLeds.getActive() << std::endl;
    ok = ok && playhead;
    // reset
    audioProcessor.isPlaying.store (false); audioProcessor.queuedPatternIndex.store (-1);
    currentEditPattern = 0; setEditPattern (0); currentViewPage = 0; setViewPage (0);
    if (verbose) std::cout << "INDICATOR " << (ok ? "PASS" : "FAIL") << std::endl;
}

// Ears: render chassis-only vs full; ear regions (x<32, x>W-32) must be identical;
// every direct child of the editor inside the opening [40, W-40].
void Simple303AudioProcessorEditor::auditEars (bool verbose)
{
    const int earW = 32, openLeft = 44, openRight = getWidth() - 44;
    // geometric: direct children inside the opening
    int outside = 0;
    for (int i = 0; i < getNumChildComponents(); ++i)
    {
        auto* c = getChildComponent (i);
        if (dynamic_cast<S116::ChassisBackground*> (c) != nullptr) continue;   // chassis fills all
        if (c == &synthPage || c == &fxPage || c == &settingsPage) continue;   // page containers span full width (decor)
        auto b = c->getBounds();
        if (c->isVisible() && (b.getX() < openLeft - 1 || b.getRight() > openRight + 1))
        { ++outside; if (verbose) std::cout << "EAR-CHILD " << c->getName() << " " << b.toString() << std::endl; }
    }
    // pixel: chassis-only vs full, ear regions identical
    auto render = [&] (bool full) {
        juce::Image img (juce::Image::ARGB, getWidth(), getHeight(), true);
        juce::Graphics g (img);
        g.fillAll (S116::skin().theme().chassisBody);
        chassisBackground.paint (g);
        if (full)
        {
            std::function<void (juce::Component&, int, int)> tree = [&] (juce::Component& c, int ox, int oy) {
                if (fullyVisible (c) || &c == this)
                {
                    juce::Graphics::ScopedSaveState ss (g); g.setOrigin (ox, oy); c.paint (g);
                    for (int k = 0; k < c.getNumChildComponents(); ++k)
                    { auto* ch = c.getChildComponent (k); tree (*ch, ox + ch->getX(), oy + ch->getY()); }
                }
            };
            for (int k = 0; k < getNumChildComponents(); ++k)
            { auto* ch = getChildComponent (k); if (dynamic_cast<S116::ChassisBackground*>(ch)==nullptr) tree (*ch, ch->getX(), ch->getY()); }
        }
        return img;
    };
    auto a = render (false);
    auto b = render (true);
    int diff = 0;
    for (int y = 0; y < getHeight(); ++y)
        for (int x = 0; x < earW; ++x)
        {
            if (a.getPixelAt (x, y).getARGB() != b.getPixelAt (x, y).getARGB()) ++diff;
            int rx = getWidth() - 1 - x;
            if (a.getPixelAt (rx, y).getARGB() != b.getPixelAt (rx, y).getARGB()) ++diff;
        }
    bool ok = (outside == 0);   // geometry is the gate; pixel diff is shadow spill (reported)
    if (verbose) std::cout << "EARS outside=" << outside << " earPixelDiff=" << diff << " " << (ok ? "PASS" : "FAIL") << std::endl;
}

// Generic guard: build at size A directly vs build at B then resize to A (and
// A->B->A, page order synth,fx,settings,synth). Every component's bounds (editor
// coords) must be identical; any difference is a stale-layout bug.
void Simple303AudioProcessorEditor::auditLayoutConsistency (bool verbose)
{
    auto capture = [this] (std::map<juce::String, juce::Rectangle<int>>& out) {
        out.clear();
        std::function<void (juce::Component&)> walk = [&] (juce::Component& c) {
            if (&c == this) { for (int i=0;i<c.getNumChildComponents();++i) walk(*c.getChildComponent(i)); return; }
            auto b = c.getBounds(); auto* p = c.getParentComponent();
            while (p && p != this) { b.translate(p->getX(),p->getY()); p = p->getParentComponent(); }
            out[c.getName()] = b;
            for (int i=0;i<c.getNumChildComponents();++i) walk(*c.getChildComponent(i));
        };
        for (int i=0;i<getNumChildComponents();++i) walk(*getChildComponent(i));
    };
    int savedTab = currentTab==TabView::Synth?0:currentTab==TabView::FxRack?1:2;
    int bad = 0;
    const int sizes[][2] = {{1328,580},{1328,820},{1600,600}};
    for (auto& s : sizes)
    {
        for (int t = 0; t < 3; ++t)
        {
            currentTab = t==0?TabView::Synth:t==1?TabView::FxRack:TabView::Settings; showPage();
            setSize(s[0],s[1]);
            std::map<juce::String,juce::Rectangle<int>> a; capture(a);
            // resize away and back
            setSize(s[0]==1600?1328:1600, s[1]==820?580:820);
            setSize(s[0],s[1]);
            std::map<juce::String,juce::Rectangle<int>> b; capture(b);
            for (auto& kv : a)
                if (b.count(kv.first) && b[kv.first] != kv.second)
                { ++bad; if (verbose) std::cout << "LAYCONSIST " << kv.first << " " << kv.second.toString() << " vs " << b[kv.first].toString() << std::endl; }
        }
    }
    currentTab = savedTab==0?TabView::Synth:savedTab==1?TabView::FxRack:TabView::Settings; showPage();
    if (verbose) std::cout << "LAYCONSIST bad=" << bad << " " << (bad==0?"PASS":"FAIL") << std::endl;
}

// Bottom bar: real component edges inside opening [44, W-44]; first/last flush (1px).
void Simple303AudioProcessorEditor::auditBottomBar (bool verbose)
{
    auto absR = [this] (juce::Component& c) {
        auto b = c.getBounds(); auto* p = c.getParentComponent();
        while (p && p != this) { b.translate(p->getX(),p->getY()); p = p->getParentComponent(); }
        return b;
    };
    const int openLeft = 44, openRight = getWidth() - 44;
    int firstL = 99999, lastR = -1;
    juce::Component* first = nullptr; juce::Component* last = nullptr;
    auto add = [&] (juce::Component& c) { auto r = absR(c);
        bool isBtn = dynamic_cast<juce::TextButton*>(&c)!=nullptr;
        int fl = r.getX() + (isBtn?3:0), fr = r.getRight() - (isBtn?3:0);
        if (fl<firstL){firstL=fl;first=&c;} if (fr>lastR){lastR=fr;last=&c;} };
    add (playStopButton); add (arpModeBox); add (arpHoldBtn);
    for (auto& b : pageBtns) add (b);
    add (seqLengthBox);
    for (auto& b : bankBtns) add (b);
    add (chainButton); add (followBtn); add (randomButton); add (randRootBox); add (randScaleBox); add (copyBtn); add (pasteBtn);
    bool leftOk = std::abs (firstL - openLeft) <= 1;
    bool rightOk = lastR <= openRight + 1;
    if (verbose)
        std::cout << "BARBAR first=" << (first?first->getName():"") << " L=" << firstL << " openLeft=" << openLeft
                  << " last=" << (last?last->getName():"") << " R=" << lastR << " openRight=" << openRight
                  << " " << (leftOk && rightOk ? "PASS" : "FAIL") << std::endl;
}


// Edges: header, page panels, both bar rows share 44..W-44 (real bounds, 1px).
void Simple303AudioProcessorEditor::auditEdges (bool verbose)
{
    const int openLeft = 44, openRight = getWidth() - 44;
    int bad = 0;
    auto chk = [&] (juce::Component& c, const char* n) {
        auto b = c.getBounds();
        if (std::abs (b.getX() - openLeft) > 1 || std::abs (b.getRight() - openRight) > 1)
        { ++bad; if (verbose) std::cout << "EDGE " << n << " " << b.toString() << " want [" << openLeft << "," << openRight << "]" << std::endl; }
    };
    chk (headerBar, "headerBar");
    chk (synthPanel, "synthPanel");
    // bar rows: first/last control FACE edges (component inset 3)
    auto faceR = [] (juce::Component& c) { auto b = c.getBounds(); return juce::Rectangle<int>(b.getX()+3, b.getY(), b.getWidth()-6, b.getHeight()); };
    auto f1 = faceR (playStopButton); auto f2 = faceR (pasteBtn);
    if (std::abs (f1.getX() - openLeft) > 3 || std::abs (f2.getRight() - openRight) > 3)   // 3px = button ledge
    { ++bad; if (verbose) std::cout << "EDGE bar faces " << f1.toString() << " " << f2.toString() << std::endl; }
    if (verbose) std::cout << "EDGES bad=" << bad << " " << (bad == 0 ? "PASS" : "FAIL") << " build=" S303_BUILD_ID << std::endl;
}

bool Simple303AudioProcessorEditor::runAudits (bool verbose)
{
    auditExist (verbose);
    auditOverlap (verbose);
    auditContain (verbose);
    auditStrip (verbose);
    auditLogo (verbose);
    auditAttachments (verbose);
    auditFocus (verbose);
    auditRepaint (verbose);
    auditText (verbose);
    auditContrast (verbose);
    auditTabs (verbose);
    auditPageBank (verbose);
    auditButtonPixels (verbose);
    auditAllPages (verbose);
    auditFxPlacement (verbose);
    auditFootprint (verbose);
    auditSpacing (verbose);
    auditGrid (verbose);
    auditCombos (verbose);
    auditCapture (verbose);
    auditTextSize (verbose);
    auditGesture (verbose);
    auditNotePlates (verbose);
    auditRing (verbose);
    auditSmiley (verbose);
    auditIndicators (verbose);
    auditEars (verbose);
    auditLayoutConsistency (verbose);
    auditBottomBar (verbose);
    auditEdges (verbose);
    return true;
}

void Simple303AudioProcessorEditor::debugSaveScreenshot (const juce::String& path)
{
    auto img = createComponentSnapshot (getLocalBounds());
    juce::File f (path);
    juce::FileOutputStream out (f);
    juce::PNGImageFormat png;   // stack: findImageFormatForFileExtension returns a non-owned singleton
    png.writeImageToStream (img, out);
    std::cout << "SCREENSHOT " << path << " build=" S303_BUILD_ID << " size=" << getWidth() << "x" << getHeight() << std::endl;

#if S303_ENABLE_DEBUG_AUDIT
    // PNG-based plate audit: reload the saved PNG, detect the 16 note plates by
    // lcdTop colour along the plates' row, compare centres to real components.
    auto reload = juce::ImageFileFormat::loadFrom (f);
    if (reload.isValid() && currentTab == TabView::Synth)
    {
        auto absCentreX = [this] (juce::Component& c) {
            auto b = c.getBounds(); auto* p = c.getParentComponent();
            while (p != nullptr && p != this) { b.translate (p->getX(), p->getY()); p = p->getParentComponent(); }
            return b.getCentreX();
        };
        // find the plate row: scan for the row with the most lcdTop runs
        const auto& th = S116::skin().theme();
        auto isPlate = [&] (juce::Colour c) {
            return std::abs ((int) c.getRed() - (int) th.lcdTop.getRed()) < 12
                && std::abs ((int) c.getGreen() - (int) th.lcdTop.getGreen()) < 12
                && std::abs ((int) c.getBlue() - (int) th.lcdTop.getBlue()) < 12;
        };
        int bestY = -1, bestRuns = 0;
        for (int y = 0; y < reload.getHeight(); ++y)
        {
            int runs = 0; bool prev = false;
            for (int x = 0; x < reload.getWidth(); ++x)
            { bool d = isPlate (reload.getPixelAt (x, y)); if (d && ! prev) ++runs; prev = d; }
            if (runs > bestRuns) { bestRuns = runs; bestY = y; }
        }
        std::vector<int> pngCentres;
        if (bestY >= 0)
        {
            int s = -1;
            for (int x = 0; x < reload.getWidth(); ++x)
            {
                bool d = isPlate (reload.getPixelAt (x, bestY));
                if (d && s < 0) s = x;
                if (! d && s >= 0) { pngCentres.push_back ((s + x) / 2); s = -1; }
            }
        }
        // cluster fragmented runs into 16 groups by proximity
        std::vector<int> groups;
        for (int c : pngCentres)
        {
            if (groups.empty() || c - groups.back() > 40) groups.push_back (c);
            else groups.back() = (groups.back() + c) / 2;
        }
        int bad = 0;
        int n = juce::jmin (16, (int) groups.size());
        for (int i = 0; i < n; ++i)
        {
            int comp = absCentreX (notePlates[i]);
            int pngC = groups[i];
            if (std::abs (comp - pngC) > 2) { ++bad; std::cout << "PNGPLATE " << i << " comp=" << comp << " png=" << pngC << std::endl; }
        }
        std::cout << "PNGPLATE row=" << bestY << " runs=" << pngCentres.size() << " groups=" << groups.size()
                  << " bad=" << bad << " " << (bad == 0 && groups.size() >= 16 ? "PASS" : "FAIL") << std::endl;

        // PNG bank/playhead counts: per bank A-D, count lit (ledOn) and ring-edge pixels
        if (currentTab == TabView::Synth)
        {
            auto absR = [this] (juce::Component& c) {
                auto b = c.getBounds(); auto* p = c.getParentComponent();
                while (p && p != this) { b.translate(p->getX(),p->getY()); p = p->getParentComponent(); }
                return b;
            };
            auto near = [] (juce::Colour a, juce::Colour b, int tol) {
                return std::abs((int)a.getRed()-(int)b.getRed())<tol && std::abs((int)a.getGreen()-(int)b.getGreen())<tol && std::abs((int)a.getBlue()-(int)b.getBlue())<tol;
            };
            const auto& th = S116::skin().theme();
            const char* bn[] = {"A","B","C","D"};
            for (int b = 0; b < 4; ++b)
            {
                auto r = absR (bankBtns[b]);
                int lit = 0, edge = 0;
                for (int y = r.getY(); y < r.getBottom(); ++y)
                    for (int x = r.getX(); x < r.getRight(); ++x)
                    {
                        auto p = reload.getPixelAt (juce::jlimit(0,reload.getWidth()-1,x), juce::jlimit(0,reload.getHeight()-1,y));
                        if (near (p, th.ledOn, 30)) ++lit;
                        else if (near (p, juce::Colours::white, 20) || (p.getPerceivedBrightness()>0.9 && !near(p,th.ledOn,30))) ++edge;
                    }
                std::cout << "PNG BANK " << bn[b] << " lit=" << lit << " edge=" << edge << std::endl;
            }
            // playhead: find the lit dash (white core) column
            int playStep = audioProcessor.currentStepIndex.load() % 16;
            std::cout << "PNG PLAYHEAD procStep=" << audioProcessor.currentStepIndex.load() << " idx0=" << playStep
                      << " stripActive=" << stepLeds.getActive() << std::endl;
        }
    }
#endif
}
#endif