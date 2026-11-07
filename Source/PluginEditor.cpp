#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
#include <cstdlib>
#include "BinaryData.h"

static juce::String midiNoteToName(int note)
{
    static const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int oct = (note / 12) - 1;
    return juce::String(noteNames[note % 12]) + " " + juce::String(oct);
}

Simple303AudioProcessorEditor::Simple303AudioProcessorEditor(Simple303AudioProcessor& p)
: AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&silverLookAndFeel);
    setSize(1480, 932);

    chassisBackground.setName("chassisBackground");
    headerBar.setName("headerBar");
    synthPanel.setName("synthPanel");
    settingsPanel.setName("settingsPanel");

    content.addAndMakeVisible(chassisBackground);
    content.addAndMakeVisible(headerBar);
    headerBar.setLogo("S", "-", "303");
    content.addAndMakeVisible(synthPanel);
    fxDistPanel.setName("fxDistPanel");
    fxDelayPanel.setName("fxDelayPanel");
    fxReverbPanel.setName("fxReverbPanel");
    content.addAndMakeVisible(fxDistPanel);
    content.addAndMakeVisible(fxDelayPanel);
    content.addAndMakeVisible(fxReverbPanel);
    content.addAndMakeVisible(settingsPanel);

    // Caption labels for knobs
    auto addCaption = [this](juce::Slider& s, const juce::String& text, bool hidden = false) {
        auto lbl = std::make_unique<juce::Label>();
        lbl->setText(text, juce::dontSendNotification);
        lbl->setName(text);
        if (hidden) lbl->setVisible(false);
        content.addAndMakeVisible(*lbl);
        captionLabels.push_back(std::move(lbl));
        captionFor[&s] = captionLabels.back().get();
    };

    addCaption(tuningKnob, "TUNING");
    addCaption(waveKnob, "WAVE");
    addCaption(cutoffKnob, "CUTOFF");
    addCaption(resonanceKnob, "RESO");
    addCaption(envModKnob, "ENV MOD");
    addCaption(decayKnob, "DECAY");
    addCaption(accentKnob, "ACCENT");
    addCaption(driveKnob, "DRIVE");
    addCaption(volumeKnob, "VOLUME");
    addCaption(tempoKnob, "TEMPO");
    addCaption(trackKnob, "TRACK");
    addCaption(fmKnob, "FM");
    addCaption(accDecayKnob, "ACC DECAY");
    addCaption(slideTimeKnob, "SLIDE T");

    addCaption(ds1DistKnob, "DIST");
    addCaption(ds1ToneKnob, "TONE");
    addCaption(ds1LevelKnob, "LEVEL");
    addCaption(ds1MixKnob, "MIX");
    addCaption(dlyFdbkKnob, "FEEDBACK");
    addCaption(dlyMixKnob, "MIX");
    addCaption(revSizeKnob, "SIZE");
    addCaption(revDecayKnob, "DECAY");
    addCaption(revPreDlyKnob, "PRE-DELAY");
    addCaption(revHpfKnob, "HPF");
    addCaption(revLpfKnob, "LPF");
    addCaption(revMixKnob, "MIX");

    for (int i = 0; i < 16; ++i)
        addCaption(pitchKnobs[i], "", true);


    S116::skin().setTypefaces(
        juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize),
        juce::Typeface::createSystemTypefaceFor(BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize));

    // Debug inventory: member names (generated mechanically from header)
    synthTabBtn.setName("synthTabBtn");
    fxTabBtn.setName("fxTabBtn");
    settingsTabBtn.setName("settingsTabBtn");

    tuningKnob.setName("tuningKnob");
    waveKnob.setName("waveKnob");
    cutoffKnob.setName("cutoffKnob");
    resonanceKnob.setName("resonanceKnob");
    envModKnob.setName("envModKnob");
    decayKnob.setName("decayKnob");
    accentKnob.setName("accentKnob");
    driveKnob.setName("driveKnob");
    volumeKnob.setName("volumeKnob");
    tempoKnob.setName("tempoKnob");
    trackKnob.setName("trackKnob");
    fmKnob.setName("fmKnob");
    accDecayKnob.setName("accDecayKnob");
    slideTimeKnob.setName("slideTimeKnob");

    ds1DistKnob.setName("ds1DistKnob");
    ds1ToneKnob.setName("ds1ToneKnob");
    ds1LevelKnob.setName("ds1LevelKnob");
    ds1MixKnob.setName("ds1MixKnob");

    dlyTimeBox.setName("dlyTimeBox");
    dlyFdbkKnob.setName("dlyFdbkKnob");
    dlyMixKnob.setName("dlyMixKnob");
    dlyPingPongToggle.setName("dlyPingPongToggle");

    revSizeKnob.setName("revSizeKnob");
    revDecayKnob.setName("revDecayKnob");
    revPreDlyKnob.setName("revPreDlyKnob");
    revHpfKnob.setName("revHpfKnob");
    revLpfKnob.setName("revLpfKnob");
    revMixKnob.setName("revMixKnob");

    playStopButton.setName("playStopButton");
    arpModeBox.setName("arpModeBox");
    arpHoldBtn.setName("arpHoldBtn");
    seqLengthBox.setName("seqLengthBox");
    chainButton.setName("chainButton");
    followBtn.setName("followBtn");
    randomButton.setName("randomButton");
    randRootBox.setName("randRootBox");
    randScaleBox.setName("randScaleBox");
    copyBtn.setName("copyBtn");
    pasteBtn.setName("pasteBtn");

    themeSelector.setName("themeSelector");
    chassisSelector.setName("chassisSelector");
    textSizeSelector.setName("textSizeSelector");
    textSizeLabel.setName("textSizeLabel");
    dlyTimeLabel.setName("dlyTimeLabel");
    dlyTimeLabel.setText("TIME", juce::dontSendNotification);
    savePresetBtn.setName("savePresetBtn");
    loadPresetBtn.setName("loadPresetBtn");

    for (int i = 0; i < 16; ++i)
    {
        pitchKnobs[i].setName("pitchKnobs[" + juce::String(i) + "]");
        gateButtons[i].setName("gateButtons[" + juce::String(i) + "]");
        accentButtons[i].setName("accentButtons[" + juce::String(i) + "]");
        slideButtons[i].setName("slideButtons[" + juce::String(i) + "]");
    }
    for (int p = 0; p < 4; ++p)
    {
        pageBtns[p].setName("pageBtns[" + juce::String(p) + "]");
        bankBtns[p].setName("bankBtns[" + juce::String(p) + "]");
    }

    auto setupMainKnob = [this](juce::Slider& slider)
    {
        slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 55, 14);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff111215));
        slider.setColour(juce::Label::textColourId, juce::Colour(0xff111215));
        content.addAndMakeVisible(slider);
    };

    auto setupFxKnob = [this](juce::Slider& slider)
    {
        slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 55, 14);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour(juce::Label::textColourId, juce::Colours::white);
        content.addChildComponent(slider);
    };

    // Main 303 Controls
    setupMainKnob(tuningKnob);
    setupMainKnob(waveKnob);
    setupMainKnob(cutoffKnob);
    setupMainKnob(resonanceKnob);
    setupMainKnob(envModKnob);
    setupMainKnob(decayKnob);
    setupMainKnob(accentKnob);
    setupMainKnob(driveKnob);
    setupMainKnob(volumeKnob);
    setupMainKnob(tempoKnob);

    waveKnob.textFromValueFunction = [](double val) {
        if (val < 10.0) return juce::String("SAW");
        if (val > 90.0) return juce::String("SQR");
        return juce::String((int)val) + "%";
    };

    setupMainKnob(trackKnob);
    setupMainKnob(fmKnob);
    setupMainKnob(accDecayKnob);
    setupMainKnob(slideTimeKnob);

    // FX 1: Distortion 1 Knobs
    setupFxKnob(ds1DistKnob);
    setupFxKnob(ds1ToneKnob);
    setupFxKnob(ds1LevelKnob);
    setupFxKnob(ds1MixKnob);

    // FX 2: Stereo Delay Controls
    dlyTimeBox.addItemList(juce::StringArray { "1/16", "1/16D", "1/16T", "1/8", "1/8D", "1/8T", "1/4", "1/4D", "1/4T", "1/2" }, 1);
    dlyTimeBox.setJustificationType(juce::Justification::centred);
    dlyTimeBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff181a1f));
    dlyTimeBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    dlyTimeBox.setColour(juce::ComboBox::arrowColourId, juce::Colours::white);
    dlyTimeBox.setColour(juce::Label::textColourId, juce::Colours::white);
    content.addChildComponent(dlyTimeBox);

    setupFxKnob(dlyFdbkKnob);
    setupFxKnob(dlyMixKnob);
    dlyPingPongToggle.setClickingTogglesState(true);
    dlyPingPongToggle.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    content.addChildComponent(dlyPingPongToggle);

    // FX 3: Plate Reverb Knobs
    setupFxKnob(revSizeKnob);
    setupFxKnob(revDecayKnob);
    setupFxKnob(revPreDlyKnob);
    setupFxKnob(revHpfKnob);
    setupFxKnob(revLpfKnob);
    setupFxKnob(revMixKnob);

    // APVTS Attachments
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "TUNING", tuningKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "WAVEFORM", waveKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "CUTOFF", cutoffKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "RESONANCE", resonanceKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "ENVMOD", envModKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DECAY", decayKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "ACCENT", accentKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DRIVE", driveKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "VOLUME", volumeKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "TEMPO", tempoKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "TRACKING", trackKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "FM", fmKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "ACCDECAY", accDecayKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "SLIDETIME", slideTimeKnob));

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DS1_DIST", ds1DistKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DS1_TONE", ds1ToneKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DS1_LEVEL", ds1LevelKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DS1_MIX", ds1MixKnob));

    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "DLY_TIME", dlyTimeBox));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DLY_FDBK", dlyFdbkKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DLY_MIX", dlyMixKnob));
    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "DLY_PINGPONG", dlyPingPongToggle));

    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "REV_SIZE", revSizeKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "REV_DECAY", revDecayKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "REV_PREDLY", revPreDlyKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "REV_HPF", revHpfKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "REV_LPF", revLpfKnob));
    sliderAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "REV_MIX", revMixKnob));

    // Header Tab Navigation
    synthTabBtn.onClick    = [this]() { currentTab = TabView::Synth; resized(); repaint(); };
    fxTabBtn.onClick       = [this]() { currentTab = TabView::FxRack; resized(); repaint(); };
    settingsTabBtn.onClick = [this]() { currentTab = TabView::Settings; resized(); repaint(); };

    content.addAndMakeVisible(synthTabBtn);
    content.addAndMakeVisible(fxTabBtn);
    content.addAndMakeVisible(settingsTabBtn);

    // 16 Sequencer Step Knobs & Buttons
    for (int i = 0; i < 16; ++i)
    {
        auto& pKnob = pitchKnobs[i];
        pKnob.setComponentID("pitchKnob");
        pKnob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        pKnob.setRange(24, 72, 1);
        pKnob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 14);
        pKnob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        pKnob.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff111215));
        pKnob.setColour(juce::Label::textColourId, juce::Colour(0xff111215));
        pKnob.textFromValueFunction = [](double val) { return midiNoteToName(static_cast<int>(val)); };
        pKnob.onValueChange = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].note = static_cast<int>(pitchKnobs[i].getValue());
        };
        content.addAndMakeVisible(pKnob);

        auto& gBtn = gateButtons[i];
        gBtn.setComponentID("seq_gate");
        gBtn.setButtonText("");
        gBtn.setClickingTogglesState(true);
        gBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].gate = gateButtons[i].getToggleState();
        };
        content.addAndMakeVisible(gBtn);

        auto& aBtn = accentButtons[i];
        aBtn.setComponentID("seq_accent");
        aBtn.setButtonText("");
        aBtn.setClickingTogglesState(true);
        aBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].accent = accentButtons[i].getToggleState();
        };
        content.addAndMakeVisible(aBtn);

        auto& sBtn = slideButtons[i];
        sBtn.setComponentID("seq_slide");
        sBtn.setButtonText("");
        sBtn.setClickingTogglesState(true);
        sBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].slide = slideButtons[i].getToggleState();
        };
        content.addAndMakeVisible(sBtn);
    }

    // 1. RUN / STOP Button
    playStopButton.setComponentID("transport");
    playStopButton.setClickingTogglesState(true);
    playStopButton.setButtonText("RUN");
    playStopButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d3139));
    playStopButton.onClick = [this]() {
        audioProcessor.startStepOffset.store(currentViewPage * 16);
        audioProcessor.isPlaying.store(playStopButton.getToggleState());
    };
    content.addAndMakeVisible(playStopButton);

    // 2. ARP SECTION
    arpModeBox.addItemList(juce::StringArray { "ARP OFF", "ARP UP", "ARP DOWN", "UP-DOWN", "RANDOM" }, 1);
    arpModeBox.setJustificationType(juce::Justification::centred);
    content.addAndMakeVisible(arpModeBox);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "ARPMODE", arpModeBox));

    arpHoldBtn.setClickingTogglesState(true);
    arpHoldBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d3139));
    content.addAndMakeVisible(arpHoldBtn);
    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "ARPHOLD", arpHoldBtn));

    // 3. PAGE BUTTONS (1, 2, 3, 4)
    for (int p = 0; p < 4; ++p)
    {
        pageBtns[p].setComponentID("page_" + juce::String(p + 1));
        pageBtns[p].setButtonText(juce::String(p + 1));
        pageBtns[p].onClick = [this, p]() { setViewPage(p); };
        content.addAndMakeVisible(pageBtns[p]);
    }

    // 4. STEP LENGTH DROPDOWN
    seqLengthBox.addItem("16 Steps", 1);
    seqLengthBox.addItem("32 Steps", 2);
    seqLengthBox.addItem("48 Steps", 3);
    seqLengthBox.addItem("64 Steps", 4);
    seqLengthBox.setJustificationType(juce::Justification::centred);
    content.addAndMakeVisible(seqLengthBox);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "SEQLEN", seqLengthBox));

    // 5. PATTERN BANKS (A, B, C, D)
    static const char* const bankLabels[] = { "A", "B", "C", "D" };
    for (int b = 0; b < 4; ++b)
    {
        bankBtns[b].setComponentID("bank_" + juce::String(bankLabels[b]));
        bankBtns[b].setButtonText(bankLabels[b]);
        bankBtns[b].onClick = [this, b]() { handleBankClick(b); };
        content.addAndMakeVisible(bankBtns[b]);
    }

    // 6. CHAIN BUTTON
    chainButton.setClickingTogglesState(true);
    chainButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d3139));
    chainButton.onClick = [this]() {
        bool chainOn = chainButton.getToggleState();
        audioProcessor.isChainingActive.store(chainOn);
        if (!chainOn)
            audioProcessor.queuedPatternIndex.store(-1);
    };
    content.addAndMakeVisible(chainButton);

    // 7. FOLLOW BUTTON
    followBtn.setClickingTogglesState(true);
    followBtn.setToggleState(isFollowMode, juce::dontSendNotification);
    followBtn.onClick = [this]() { isFollowMode = followBtn.getToggleState(); };
    content.addAndMakeVisible(followBtn);

    // 8. RANDOMIZE BUTTON (Page-Aware Randomizer)
    randomButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3f424b));
    randomButton.onClick = [this]() {
        audioProcessor.randomizeCurrentPattern(currentEditPattern, currentViewPage);
        refreshUiFromProcessor();
    };
    content.addAndMakeVisible(randomButton);

    // 9. ROOT NOTE DROPDOWN (Expanded for "C#", "F#", etc.)
    static const char* const rootNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int r = 0; r < 12; ++r)
        randRootBox.addItem(rootNames[r], r + 1);
    randRootBox.setJustificationType(juce::Justification::centred);
    content.addAndMakeVisible(randRootBox);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "RANDROOT", randRootBox));

    // 10. SCALE DROPDOWN
    randScaleBox.addItem("Min Pentatonic", 1);
    randScaleBox.addItem("Natural Minor", 2);
    randScaleBox.addItem("Dorian", 3);
    randScaleBox.addItem("Phrygian", 4);
    randScaleBox.addItem("Acid Blues", 5);
    randScaleBox.addItem("Maj Pentatonic", 6);
    randScaleBox.addItem("Major", 7);
    randScaleBox.addItem("Chromatic", 8);
    randScaleBox.setJustificationType(juce::Justification::centred);
    content.addAndMakeVisible(randScaleBox);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "RANDSCALE", randScaleBox));

    // 11. COPY & PASTE
    copyBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3f424b));
    copyBtn.onClick = [this]() {
        for (int i = 0; i < 16; ++i)
            pageClipboard[i] = audioProcessor.patterns[currentEditPattern][currentViewPage * 16 + i];
        hasClipboardData = true;
    };
    content.addAndMakeVisible(copyBtn);

    pasteBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3f424b));
    pasteBtn.onClick = [this]() {
        if (hasClipboardData)
        {
            for (int i = 0; i < 16; ++i)
                audioProcessor.patterns[currentEditPattern][currentViewPage * 16 + i] = pageClipboard[i];
            refreshUiFromProcessor();
        }
    };
    content.addAndMakeVisible(pasteBtn);

    // Settings Page
    themeSelector.addItem("Classic Red (TB-303)", 1);
    themeSelector.addItem("Acid Green", 2);
    themeSelector.addItem("Cyber Cyan", 3);
    themeSelector.addItem("Electric Violet", 4);
    themeSelector.addItem("Solar Amber", 5);
    themeSelector.addItem("Trans Pride", 6);
    themeSelector.onChange = [this]() { updateThemeColors(); };
    content.addChildComponent(themeSelector);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "THEME", themeSelector));

    chassisSelector.addItem("Graphite", 1);
    chassisSelector.addItem("JP-8000 Blue", 2);
    chassisSelector.addItem("Classic Silver", 3);
    chassisSelector.addItem("SH-101 Red", 4);
    chassisSelector.onChange = [this]() { updateThemeColors(); };
    content.addChildComponent(chassisSelector);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "GUI_THEME", chassisSelector));

    textSizeSelector.addItem("Standard", 1);
    textSizeSelector.addItem("Large", 2);
    textSizeSelector.addItem("Extra large", 3);
    textSizeSelector.onChange = [this]() {
        float scales[] = { 1.0f, 1.15f, 1.30f };
        int idx = textSizeSelector.getSelectedId() - 1;
        if (idx < 0) idx = 0;
        if (idx > 2) idx = 2;
        S116::skin().setTextScale(scales[idx]);
        silverLookAndFeel.applyTheme();
        sendLookAndFeelChange();
        resized();
        repaint();
    };
    content.addChildComponent(textSizeSelector);
    comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "TEXT_SIZE", textSizeSelector));

    savePresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d3139));
    savePresetBtn.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>("Save Simple303 Preset", juce::File::getSpecialLocation(juce::File::userHomeDirectory), "*.s303;*.xml");
        auto flags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting;
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file != juce::File())
                file.replaceWithText(audioProcessor.exportPresetToXmlString());
        });
    };
    content.addChildComponent(savePresetBtn);

    loadPresetBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d3139));
    loadPresetBtn.onClick = [this]()
    {
        fileChooser = std::make_unique<juce::FileChooser>("Load Simple303 Preset", juce::File::getSpecialLocation(juce::File::userHomeDirectory), "*.s303;*.xml");
        auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
        {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                audioProcessor.importPresetFromXmlString(file.loadFileAsString());
                refreshUiFromProcessor();
            }
        });
    };
    content.addChildComponent(loadPresetBtn);

    // Debug inventory: paramID properties
    tuningKnob.getProperties().set("paramID", "TUNING");
    waveKnob.getProperties().set("paramID", "WAVEFORM");
    cutoffKnob.getProperties().set("paramID", "CUTOFF");
    resonanceKnob.getProperties().set("paramID", "RESONANCE");
    envModKnob.getProperties().set("paramID", "ENVMOD");
    decayKnob.getProperties().set("paramID", "DECAY");
    accentKnob.getProperties().set("paramID", "ACCENT");
    driveKnob.getProperties().set("paramID", "DRIVE");
    volumeKnob.getProperties().set("paramID", "VOLUME");
    tempoKnob.getProperties().set("paramID", "TEMPO");
    trackKnob.getProperties().set("paramID", "TRACKING");
    fmKnob.getProperties().set("paramID", "FM");
    accDecayKnob.getProperties().set("paramID", "ACCDECAY");
    slideTimeKnob.getProperties().set("paramID", "SLIDETIME");

    ds1DistKnob.getProperties().set("paramID", "DS1_DIST");
    ds1ToneKnob.getProperties().set("paramID", "DS1_TONE");
    ds1LevelKnob.getProperties().set("paramID", "DS1_LEVEL");
    ds1MixKnob.getProperties().set("paramID", "DS1_MIX");

    dlyTimeBox.getProperties().set("paramID", "DLY_TIME");
    dlyFdbkKnob.getProperties().set("paramID", "DLY_FDBK");
    dlyMixKnob.getProperties().set("paramID", "DLY_MIX");
    // dlyPingPongToggle bound via ButtonAttachment DLY_PINGPONG
    dlyPingPongToggle.getProperties().set("paramID", "DLY_PINGPONG");

    revSizeKnob.getProperties().set("paramID", "REV_SIZE");
    revDecayKnob.getProperties().set("paramID", "REV_DECAY");
    revPreDlyKnob.getProperties().set("paramID", "REV_PREDLY");
    revHpfKnob.getProperties().set("paramID", "REV_HPF");
    revLpfKnob.getProperties().set("paramID", "REV_LPF");
    revMixKnob.getProperties().set("paramID", "REV_MIX");

    arpModeBox.getProperties().set("paramID", "ARPMODE");
    arpHoldBtn.getProperties().set("paramID", "ARPHOLD");
    seqLengthBox.getProperties().set("paramID", "SEQLEN");
    randRootBox.getProperties().set("paramID", "RANDROOT");
    randScaleBox.getProperties().set("paramID", "RANDSCALE");
    themeSelector.getProperties().set("paramID", "THEME");
    chassisSelector.getProperties().set("paramID", "GUI_THEME");
    textSizeSelector.getProperties().set("paramID", "TEXT_SIZE");
    textSizeLabel.getProperties().set("paramID", "TEXT_SIZE");
    dlyTimeLabel.getProperties().set("paramID", "DLY_TIME");

    setEditPattern(0);
    setViewPage(0);
    updateThemeColors();

    stepLeds.setName("stepLeds");
    content.addAndMakeVisible(stepLeds);
    stepLeds.toFront(false);

    const char* rowNames[] = { "PITCH", "GATE", "ACC", "SLIDE" };
    for (auto n : rowNames)
    {
        auto lbl = std::make_unique<juce::Label>();
        lbl->setText(n, juce::dontSendNotification);
        lbl->setName(n);
        content.addAndMakeVisible(*lbl);
        rowLabels.push_back(std::move(lbl));
    }
    {
        float scales[] = { 1.0f, 1.15f, 1.30f };
        int idx = textSizeSelector.getSelectedId() - 1;
        if (idx < 0) idx = 0; if (idx > 2) idx = 2;
        S116::skin().setTextScale(scales[idx]);
    }
    content.addAndMakeVisible(dlyTimeLabel);
    content.setName("content");
    addAndMakeVisible(content);
    resized();
    content.setSize(1480, 884);
    setResizable(true, true);

#if JUCE_DEBUG
    resized();
    dumpControls();
    auditLayout();
    auditParams();
#endif
    startTimerHz(30);
}

Simple303AudioProcessorEditor::~Simple303AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void Simple303AudioProcessorEditor::handleBankClick(int bankIndex)
{
    bool isPlay = audioProcessor.isPlaying.load();
    bool isChain = audioProcessor.isChainingActive.load();

    if (isPlay && isChain)
        audioProcessor.queuedPatternIndex.store(bankIndex);
    else if (!isPlay)
        audioProcessor.currentPlayPatternIndex.store(bankIndex);

    setEditPattern(bankIndex);
}

void Simple303AudioProcessorEditor::setEditPattern(int newPattern)
{
    currentEditPattern = juce::jlimit(0, 3, newPattern);
    audioProcessor.currentEditPatternIndex.store(currentEditPattern);
    refreshUiFromProcessor();
}

void Simple303AudioProcessorEditor::setViewPage(int newPage)
{
    currentViewPage = juce::jlimit(0, 3, newPage);
    audioProcessor.startStepOffset.store(currentViewPage * 16);
    refreshUiFromProcessor();
}

void Simple303AudioProcessorEditor::refreshUiFromProcessor()
{
    for (int i = 0; i < 16; ++i)
    {
        int stepIdx = currentViewPage * 16 + i;
        const auto& step = audioProcessor.patterns[currentEditPattern][stepIdx];
        pitchKnobs[i].setValue(step.note, juce::dontSendNotification);
        pitchKnobs[i].updateText();
        gateButtons[i].setToggleState(step.gate, juce::dontSendNotification);
        accentButtons[i].setToggleState(step.accent, juce::dontSendNotification);
        slideButtons[i].setToggleState(step.slide, juce::dontSendNotification);
    }
}

void Simple303AudioProcessorEditor::updateThemeColors()
{
    int themeId = themeSelector.getSelectedId();
    customLookAndFeel.isTransPrideTheme = (themeId == 6);

    int chassisId = chassisSelector.getSelectedId() - 1;
    if (chassisId < 0) chassisId = 0;
    S116::skin().setTheme(static_cast<S116::ThemeId>(chassisId));
    S116::skin().refreshLed();

    juce::Colour ledBase = juce::Colour(0xffff2828);
    switch (themeId)
    {
        case 1: ledBase = juce::Colour(0xffff2828); break;
        case 2: ledBase = juce::Colour(0xff39ff14); break;
        case 3: ledBase = juce::Colour(0xff00f5d4); break;
        case 4: ledBase = juce::Colour(0xffc084fc); break;
        case 5: ledBase = juce::Colour(0xffff9e00); break;
        case 6: ledBase = juce::Colour(0xfff472b6); break;
        default: break;
    }
    S116::skin().setLedColour(ledBase);

    silverLookAndFeel.applyTheme();

    switch (themeId)
    {
        case 1: customLookAndFeel.ledGlowColour = juce::Colour(0xffff2828); customLookAndFeel.playheadColour = juce::Colour(0xffffb703); break;
        case 2: customLookAndFeel.ledGlowColour = juce::Colour(0xff39ff14); customLookAndFeel.playheadColour = juce::Colour(0xffccff00); break;
        case 3: customLookAndFeel.ledGlowColour = juce::Colour(0xff00f5d4); customLookAndFeel.playheadColour = juce::Colour(0xff00bbf9); break;
        case 4: customLookAndFeel.ledGlowColour = juce::Colour(0xffc084fc); customLookAndFeel.playheadColour = juce::Colour(0xfff72585); break;
        case 5: customLookAndFeel.ledGlowColour = juce::Colour(0xffff9e00); customLookAndFeel.playheadColour = juce::Colour(0xffffea00); break;
        case 6: customLookAndFeel.ledGlowColour = juce::Colour(0xfff472b6); customLookAndFeel.playheadColour = juce::Colour(0xff5bcefa); break;
        default: break;
    }
    sendLookAndFeelChange();
    repaint();
}

void Simple303AudioProcessorEditor::timerCallback()
{
    timerBlinkCounter++;

#if JUCE_DEBUG
    if (!selfTestDone && std::getenv("S116_SELFTEST") != nullptr && timerBlinkCounter >= 45)
    {
        selfTestDone = true;
        runSelfTest();
    }
    if (!selfTestDone && std::getenv("S116_SNAPSHOTS") != nullptr && timerBlinkCounter >= 45)
    {
        selfTestDone = true;
        runSnapshots();
        runContrastCheck();
        auditParams();
        juce::JUCEApplication::getInstance()->quit();
    }
#endif

    // 1. Navigation Tabs Active Highlight
    synthTabBtn.setColour(juce::TextButton::buttonColourId, (currentTab == TabView::Synth) ? customLookAndFeel.ledGlowColour : juce::Colour(0xff2d3139));
    fxTabBtn.setColour(juce::TextButton::buttonColourId, (currentTab == TabView::FxRack) ? customLookAndFeel.ledGlowColour : juce::Colour(0xff2d3139));
    settingsTabBtn.setColour(juce::TextButton::buttonColourId, (currentTab == TabView::Settings) ? customLookAndFeel.ledGlowColour : juce::Colour(0xff2d3139));

    // 2. Play / Stop Button State
    bool isPlay = audioProcessor.isPlaying.load();
    if (playStopButton.getToggleState() != isPlay)
        playStopButton.setToggleState(isPlay, juce::dontSendNotification);

    playStopButton.setButtonText(isPlay ? "STOP" : "RUN");
    playStopButton.setColour(juce::TextButton::buttonColourId, isPlay ? customLookAndFeel.ledGlowColour : juce::Colour(0xff2d3139));

    // 3. Arp Hold, Chain, Follow Button Colors
    bool arpHold = audioProcessor.apvts.getRawParameterValue("ARPHOLD")->load() > 0.5f;
    arpHoldBtn.setColour(juce::TextButton::buttonColourId, arpHold ? customLookAndFeel.ledGlowColour : juce::Colour(0xff2d3139));

    bool isChain = audioProcessor.isChainingActive.load();
    chainButton.setColour(juce::TextButton::buttonColourId, isChain ? customLookAndFeel.ledGlowColour : juce::Colour(0xff2d3139));

    followBtn.setColour(juce::TextButton::buttonColourId, isFollowMode ? customLookAndFeel.ledGlowColour : juce::Colour(0xff2d3139));

    int curStep = audioProcessor.currentStepIndex.load();
    int playBank = audioProcessor.currentPlayPatternIndex.load();
    int playPage = curStep / 16;
    int queuedBank  = audioProcessor.queuedPatternIndex.load();

    // Auto Follow Playhead across Pages 1..4 in real-time
    if (isPlay && isFollowMode && playBank == currentEditPattern && playPage != currentViewPage)
    {
        currentViewPage = playPage;
        refreshUiFromProcessor();
    }

    // Bank Buttons Performance Highlighting
    for (int b = 0; b < 4; ++b)
    {
        if (b == queuedBank && isPlay)
        {
            bool blinkOn = (timerBlinkCounter % 6 < 3);
            bankBtns[b].setColour(juce::TextButton::buttonColourId, blinkOn ? customLookAndFeel.playheadColour : juce::Colour(0xff2d3139));
        }
        else if (isPlay && b == playBank && b != currentEditPattern)
        {
            bankBtns[b].setColour(juce::TextButton::buttonColourId, customLookAndFeel.playheadColour);
        }
        else if (b == currentEditPattern)
        {
            bankBtns[b].setColour(juce::TextButton::buttonColourId, customLookAndFeel.ledGlowColour);
        }
        else
        {
            bankBtns[b].setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d3139));
        }
    }

    // Page Buttons Highlighting
    for (int p = 0; p < 4; ++p)
    {
        if (p == currentViewPage)
            pageBtns[p].setColour(juce::TextButton::buttonColourId, customLookAndFeel.ledGlowColour);
        else if (isPlay && p == playPage && playBank == currentEditPattern)
            pageBtns[p].setColour(juce::TextButton::buttonColourId, customLookAndFeel.playheadColour);
        else
            pageBtns[p].setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2d3139));
    }

    // Drive step LED strip
    {
        bool playing = audioProcessor.isPlaying.load();
        int playBank = audioProcessor.currentPlayPatternIndex.load();
        int curStep = audioProcessor.currentStepIndex.load();
        int active = -1;
        if (playing && playBank == currentEditPattern)
        {
            int playPage = curStep / 16;
            int playStepInPage = curStep % 16;
            if (playPage == currentViewPage)
                active = playStepInPage;
        }
        stepLeds.setActive (active);
    }

    if (audioProcessor.patternWasUpdated.exchange(false))
        refreshUiFromProcessor();

    if (currentTab == TabView::Synth)
        repaint(60, 150, 980, 320);
}

void Simple303AudioProcessorEditor::paint(juce::Graphics& g)
{
    if (currentTab != TabView::Synth) return;

    // (playhead now drawn by StepLedStrip component)
}

void Simple303AudioProcessorEditor::resized()
{
    if (captionFor.empty()) return;
    constexpr int kCanvasW = 1480;
    int sumH = 25 + S116::layout::knobCellHeight(76,false) + 25 + S116::layout::knobCellHeight(52,false) + 25 + 14
             + S116::layout::knobCellHeight(42,false) + 43 + 43 + 43 + 43;
    int contentH = sumH + 12 * 10;
    int panelH = contentH + 66;
    int canvasH = 100 + panelH + 20;

    content.setSize(kCanvasW, canvasH);
    content.setTransform(juce::AffineTransform::scale((float) getWidth() / (float) kCanvasW));

    getConstrainer()->setFixedAspectRatio((double) kCanvasW / (double) canvasH);
    setResizeLimits(1220, (int) std::round(1220.0 * canvasH / kCanvasW), kCanvasW * 2, canvasH * 2);

    // S-116 scaffolding bounds (design px)
    chassisBackground.setBounds(0, 0, kCanvasW, canvasH);
    headerBar.setBounds(36, 14, 1408, 72);
    synthPanel.setBounds(36, 100, 1408, panelH);
    settingsPanel.setBounds(36, 100, 1408, panelH);

    synthPanel.setVisible(currentTab == TabView::Synth);
    int fxPanelW = (1408 - 24) / 3;
    int fxPanelX = 36;
    fxDistPanel.setBounds(fxPanelX, 100, fxPanelW, panelH);
    fxDelayPanel.setBounds(fxPanelX + fxPanelW + 12, 100, fxPanelW, panelH);
    fxReverbPanel.setBounds(fxPanelX + 2 * (fxPanelW + 12), 100, 1408 - 2 * (fxPanelW + 12), panelH);

    fxDistPanel.setVisible(currentTab == TabView::FxRack);
    fxDelayPanel.setVisible(currentTab == TabView::FxRack);
    fxReverbPanel.setVisible(currentTab == TabView::FxRack);
    settingsPanel.setVisible(currentTab == TabView::Settings);
    for (auto& kv : decorSet.items)
        if (kv.second) kv.second->setVisible(currentTab == TabView::Synth);

    // Header Tab Buttons (design coords, right side of header bar)
    S116::layout::placeButton(synthTabBtn, 1177, 19, 75);
    S116::layout::placeButton(fxTabBtn, 1267, 19, 75);
    S116::layout::placeButton(settingsTabBtn, 1357, 19, 84);

    bool isSynth = (currentTab == TabView::Synth);
    bool isFx    = (currentTab == TabView::FxRack);
    bool isSet   = (currentTab == TabView::Settings);

    // Visibility
    playStopButton.setVisible(isSynth);
    arpModeBox.setVisible(isSynth);
    arpHoldBtn.setVisible(isSynth);
    seqLengthBox.setVisible(isSynth);
    chainButton.setVisible(isSynth);
    followBtn.setVisible(isSynth);
    randomButton.setVisible(isSynth);
    randRootBox.setVisible(isSynth);
    randScaleBox.setVisible(isSynth);
    copyBtn.setVisible(isSynth);
    pasteBtn.setVisible(isSynth);
    for (int p = 0; p < 4; ++p) { pageBtns[p].setVisible(isSynth); bankBtns[p].setVisible(isSynth); }
    tuningKnob.setVisible(isSynth);
    stepLeds.setVisible(isSynth);
    for (auto& rl : rowLabels) if (rl) rl->setVisible(isSynth);
    waveKnob.setVisible(isSynth);
    cutoffKnob.setVisible(isSynth);
    resonanceKnob.setVisible(isSynth);
    envModKnob.setVisible(isSynth);
    decayKnob.setVisible(isSynth);
    accentKnob.setVisible(isSynth);
    driveKnob.setVisible(isSynth);
    volumeKnob.setVisible(isSynth);
    tempoKnob.setVisible(isSynth);
    trackKnob.setVisible(isSynth);
    fmKnob.setVisible(isSynth);
    accDecayKnob.setVisible(isSynth);
    slideTimeKnob.setVisible(isSynth);
    for (int i = 0; i < 16; ++i) { pitchKnobs[i].setVisible(isSynth); gateButtons[i].setVisible(isSynth); accentButtons[i].setVisible(isSynth); slideButtons[i].setVisible(isSynth); }
    for (int i = 0; i < 16; ++i) { if (captionFor.count(&pitchKnobs[i])) captionFor[&pitchKnobs[i]]->setVisible(false); }

    ds1DistKnob.setVisible(isFx);
    ds1ToneKnob.setVisible(isFx);
    ds1LevelKnob.setVisible(isFx);
    ds1MixKnob.setVisible(isFx);
    dlyTimeBox.setVisible(isFx);
    dlyFdbkKnob.setVisible(isFx);
    dlyMixKnob.setVisible(isFx);
    dlyPingPongToggle.setVisible(isFx);
    revSizeKnob.setVisible(isFx);
    revDecayKnob.setVisible(isFx);
    revPreDlyKnob.setVisible(isFx);
    revHpfKnob.setVisible(isFx);
    revLpfKnob.setVisible(isFx);
    revMixKnob.setVisible(isFx);

    themeSelector.setVisible(isSet);
    chassisSelector.setVisible(isSet);
    textSizeSelector.setVisible(isSet);
    textSizeLabel.setVisible(isSet);
    dlyTimeLabel.setVisible(isFx);
    savePresetBtn.setVisible(isSet);
    loadPresetBtn.setVisible(isSet);

    // Caption visibility follows knob
    for (auto& kv : captionFor)
        kv.second->setVisible(kv.first->isVisible());

    if (isSet)
    {
        themeSelector.setBounds(60 + 36, 100 + 46 + 30, 240, 28); // placeholder in settings panel
        // Actually place inside settings panel content
        auto ca = settingsPanel.getContentArea();
        int sx = settingsPanel.getX() + ca.getX();
        int sy = settingsPanel.getY() + ca.getY();
        S116::layout::placeField(textSizeSelector, textSizeLabel, sx, sy + 30, 240);
        chassisSelector.setBounds(sx, sy + 90, 240, 28);
        themeSelector.setBounds(sx, sy + 130, 240, 28);
        savePresetBtn.setBounds(sx, sy + 200, 160, 32);
        loadPresetBtn.setBounds(sx + 170, sy + 200, 160, 32);
    }
    else if (isFx)
    {
        // DISTORTION panel
        {
            auto ca = fxDistPanel.getContentArea();
            int x = fxDistPanel.getX() + ca.getX();
            int y = fxDistPanel.getY() + ca.getY();
            std::vector<int> heights = { S116::layout::knobCellHeight(52,false), S116::layout::knobCellHeight(52,false) };
            auto ys = S116::layout::distribute((int)ca.getHeight(), heights, 10);
            int colW = (int)ca.getWidth() / 2;
            if (captionFor.count(&ds1DistKnob)) S116::layout::placeKnob(ds1DistKnob, *captionFor[&ds1DistKnob], x, y + ys[0], colW, 52, false);
            if (captionFor.count(&ds1ToneKnob)) S116::layout::placeKnob(ds1ToneKnob, *captionFor[&ds1ToneKnob], x + colW, y + ys[0], colW, 52, false);
            if (captionFor.count(&ds1LevelKnob)) S116::layout::placeKnob(ds1LevelKnob, *captionFor[&ds1LevelKnob], x, y + ys[1], colW, 52, false);
            if (captionFor.count(&ds1MixKnob)) S116::layout::placeKnob(ds1MixKnob, *captionFor[&ds1MixKnob], x + colW, y + ys[1], colW, 52, false);
        }

        // DELAY panel
        {
            auto ca = fxDelayPanel.getContentArea();
            int x = fxDelayPanel.getX() + ca.getX();
            int y = fxDelayPanel.getY() + ca.getY();
            std::vector<int> heights = { 52, 43, S116::layout::knobCellHeight(52,false) };
            auto ys = S116::layout::distribute((int)ca.getHeight(), heights, 10);
            int colW = (int)ca.getWidth() / 2;
            // dropdown with field label
            S116::layout::placeField(dlyTimeBox, dlyTimeLabel, x, y + ys[0], (int)ca.getWidth() - 120);
            // ping pong button centred with combo
            int comboCentreY = (y + ys[0]) + S116::kSelectH / 2;
            int faceY = comboCentreY - S116::kButtonFaceH / 2;
            S116::layout::placeButton(dlyPingPongToggle, x + (int)ca.getWidth() - 110, faceY, 110);
            // knobs row
            if (captionFor.count(&dlyFdbkKnob)) S116::layout::placeKnob(dlyFdbkKnob, *captionFor[&dlyFdbkKnob], x, y + ys[2], colW, 52, false);
            if (captionFor.count(&dlyMixKnob)) S116::layout::placeKnob(dlyMixKnob, *captionFor[&dlyMixKnob], x + colW, y + ys[2], colW, 52, false);
        }

        // REVERB panel
        {
            auto ca = fxReverbPanel.getContentArea();
            int x = fxReverbPanel.getX() + ca.getX();
            int y = fxReverbPanel.getY() + ca.getY();
            std::vector<int> heights = { S116::layout::knobCellHeight(52,false), S116::layout::knobCellHeight(52,false), S116::layout::knobCellHeight(52,false) };
            auto ys = S116::layout::distribute((int)ca.getHeight(), heights, 10);
            int colW = (int)ca.getWidth() / 2;
            if (captionFor.count(&revSizeKnob)) S116::layout::placeKnob(revSizeKnob, *captionFor[&revSizeKnob], x, y + ys[0], colW, 52, false);
            if (captionFor.count(&revDecayKnob)) S116::layout::placeKnob(revDecayKnob, *captionFor[&revDecayKnob], x + colW, y + ys[0], colW, 52, false);
            if (captionFor.count(&revPreDlyKnob)) S116::layout::placeKnob(revPreDlyKnob, *captionFor[&revPreDlyKnob], x, y + ys[1], colW, 52, false);
            if (captionFor.count(&revMixKnob)) S116::layout::placeKnob(revMixKnob, *captionFor[&revMixKnob], x + colW, y + ys[1], colW, 52, false);
            if (captionFor.count(&revHpfKnob)) S116::layout::placeKnob(revHpfKnob, *captionFor[&revHpfKnob], x, y + ys[2], colW, 52, false);
            if (captionFor.count(&revLpfKnob)) S116::layout::placeKnob(revLpfKnob, *captionFor[&revLpfKnob], x + colW, y + ys[2], colW, 52, false);
        }
    }
    else if (isSynth)
    {
        auto ca = synthPanel.getContentArea();
        int x = synthPanel.getX() + ca.getX();
        int y = synthPanel.getY() + ca.getY();
        std::vector<int> heights = { 25, S116::layout::knobCellHeight(76,false), 25, S116::layout::knobCellHeight(52,false), 25,
                                     14, S116::layout::knobCellHeight(42,false), 43, 43, 43, 43 };
        auto ys = S116::layout::distribute((int)ca.getHeight(), heights, 10);

        // Subheading main
        auto& sh1 = decorSet.sub(content, "main", "SYNTHESIZER");
        sh1.setBounds(x, y + ys[0], (int)ca.getWidth(), 19);

        // Main knobs row (10)
        int mainY = y + ys[1];
        int colW = (int)ca.getWidth() / 10;
        juce::Slider* mainKnobs[10] = { &tuningKnob, &waveKnob, &cutoffKnob, &resonanceKnob, &envModKnob, &decayKnob, &accentKnob, &driveKnob, &volumeKnob, &tempoKnob };
        for (int i = 0; i < 10; ++i)
        {
            int body = (i == 2 || i == 8) ? 76 : 52; // cutoff, volume Big
            if (captionFor.count(mainKnobs[i])) S116::layout::placeKnob(*mainKnobs[i], *captionFor[mainKnobs[i]], x + i * colW, mainY, colW, body, false);
        }

        // Devil fish subheading
        auto& sh2 = decorSet.sub(content, "devil", "DEVIL FISH");
        sh2.setBounds(x, y + ys[2], (int)ca.getWidth(), 19);

        int devilY = y + ys[3];
        juce::Slider* devilKnobs[4] = { &trackKnob, &fmKnob, &accDecayKnob, &slideTimeKnob };
        int dcolW = (int)ca.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
            if (captionFor.count(devilKnobs[i])) S116::layout::placeKnob(*devilKnobs[i], *captionFor[devilKnobs[i]], x + i * dcolW, devilY, dcolW, 52, false);

        // Sequencer subheading
        auto& sh3 = decorSet.sub(content, "seq", "SEQUENCER");
        sh3.setBounds(x, y + ys[4], (int)ca.getWidth(), 19);

        int stepStartX = x + 56;
        int stripY = y + ys[5];
        stepLeds.setBounds(stepStartX, stripY, (int)ca.getWidth() - 56, 14);
        int seqColW = ((int)ca.getWidth() - 56) / 16;
        std::vector<int> centres;
        for (int i = 0; i < 16; ++i) centres.push_back(stepStartX + i * seqColW + seqColW / 2);
        stepLeds.setColumns(centres, 28);

        int pitchY = y + ys[6];
        seqX = stepStartX;
        seqPitchY = pitchY;
        seqColW = seqColW;
        seqBottom = y + ys[9] + 43;
        for (int i = 0; i < 16; ++i)
        {
            int cx = stepStartX + i * seqColW;
            S116::layout::placeKnob(pitchKnobs[i], *captionFor[&pitchKnobs[i]], cx, pitchY, seqColW, 42, false);
            // buttons below pitch knob
            int btnY1 = y + ys[7];
            int btnY2 = y + ys[8];
            int btnY3 = y + ys[9];
            int btnX = cx + (seqColW - 34) / 2;
        }

        for (int i = 0; i < 16; ++i)
        {
            // already placed knobs above; place buttons
        }
        // re-place buttons properly:
        for (int i = 0; i < 16; ++i)
        {
            int cx = stepStartX + i * seqColW;
            int btnY1 = y + ys[7];
            int btnY2 = y + ys[8];
            int btnY3 = y + ys[9];
            int btnX = cx + (seqColW - 34) / 2;
            S116::layout::placeButton(gateButtons[i], btnX, btnY1, 34);
            S116::layout::placeButton(accentButtons[i], btnX, btnY2, 34);
            S116::layout::placeButton(slideButtons[i], btnX, btnY3, 34);
        }

        // row legends
        int rowYs[4] = { pitchY, y + ys[7], y + ys[8], y + ys[9] };
        if (rowLabels.size() >= 4)
        for (int r = 0; r < 4; ++r)
        {
            S116::layout::styleCaption(*rowLabels[(size_t)r]);
            rowLabels[(size_t)r]->setBounds(x, rowYs[r] + 4, 56, 16);
            rowLabels[(size_t)r]->setVisible(currentTab == TabView::Synth);
        }

        // Align LEDs to real knob centres
        {
            std::vector<int> cx;
            for (int i = 0; i < 16; ++i)
                cx.push_back (pitchKnobs[i].getBounds().getCentreX() - stepLeds.getX());
            stepLeds.setColumns (cx, 28);
        }

        // Bottom bar row
        int bottomY = y + ys[10];
        int bh = 34; // face height bounds handled by placeButton? buttons use placeButton for ledge
        // Use placeButton for buttons (face 34) but combos/dropdowns need setBounds
        S116::layout::placeButton(playStopButton, x, bottomY + 3, 66);
        arpModeBox.setBounds(x + 76, bottomY + 7, 112, S116::kSelectH);
        S116::layout::placeButton(arpHoldBtn, x + 192, bottomY + 3, 58);
        for (int p = 0; p < 4; ++p)
            S116::layout::placeButton(pageBtns[p], x + 320 + p * 32, bottomY + 3, 23);
        seqLengthBox.setBounds(x + 500, bottomY + 7, 108, S116::kSelectH);
        for (int b = 0; b < 4; ++b)
            S116::layout::placeButton(bankBtns[b], x + 616 + b * 32, bottomY + 3, 23);
        S116::layout::placeButton(chainButton, x + 800, bottomY + 3, 60);
        S116::layout::placeButton(followBtn, x + 866, bottomY + 3, 72);
        S116::layout::placeButton(randomButton, x + 946, bottomY + 3, 96);
        randRootBox.setBounds(x + 1050, bottomY + 7, 58, S116::kSelectH);
        randScaleBox.setBounds(x + 1112, bottomY + 7, 132, S116::kSelectH);
        S116::layout::placeButton(copyBtn, x + 1300, bottomY + 3, 48);
        S116::layout::placeButton(pasteBtn, x + 1354, bottomY + 3, 60);
    }
}

#if JUCE_DEBUG
#include <functional>
void Simple303AudioProcessorEditor::dumpControls()
{
    std::cerr << "=== dumpControls ===\n";
    std::function<void(juce::Component&, juce::Point<int>)> visit = [&](juce::Component& parent, juce::Point<int> origin) {
        for (int i = 0; i < parent.getNumChildComponents(); ++i)
        {
            auto* c = parent.getChildComponent(i);
            if (c == nullptr || ! c->isVisible()) continue;
            auto pos = origin + c->getPosition();
            juce::String text;
            if (auto* s = dynamic_cast<juce::Slider*>(c)) text = s->getTextFromValue(s->getValue());
            else if (auto* b = dynamic_cast<juce::Button*>(c)) text = b->getButtonText();
            else if (auto* cb = dynamic_cast<juce::ComboBox*>(c)) text = cb->getText();
            else if (auto* l = dynamic_cast<juce::Label*>(c)) text = l->getText();

            juce::String paramId = "-";
            if (c->getProperties().contains("paramID"))
            {
                auto v = c->getProperties()["paramID"].toString();
                if (v.isNotEmpty()) paramId = v;
            }

            juce::String extra;
            if (auto* b = dynamic_cast<juce::Button*>(c)) extra = b->getToggleState() ? "toggled=1" : "toggled=0";

            juce::String cls = "Component";
            if (dynamic_cast<juce::Slider*>(c)) cls = "Slider";
            else if (dynamic_cast<juce::TextButton*>(c)) cls = "TextButton";
            else if (dynamic_cast<juce::ToggleButton*>(c)) cls = "ToggleButton";
            else if (dynamic_cast<juce::ComboBox*>(c)) cls = "ComboBox";
            else if (dynamic_cast<juce::Label*>(c)) cls = "Label";
            std::cerr << c->getName() << " | " << cls << " | " << paramId << " | " << text << " | "
                      << pos.x << "," << pos.y << "," << c->getWidth() << "," << c->getHeight() << " | " << extra << "\n";

            visit(*c, pos);
        }
    };
    visit(*this, juce::Point<int>(0, 0));
    std::cerr << "=== end dumpControls ===\n";
}
#endif

#if JUCE_DEBUG
void Simple303AudioProcessorEditor::auditLayout()
{
    std::cerr << "=== auditLayout ===\n";
    // collect all descendants
    struct Info { juce::Component* c; juce::Component* parent; juce::Rectangle<int> b; };
    std::vector<Info> comps;
    std::function<void(juce::Component&, juce::Component&)> collect = [&](juce::Component& parent, juce::Component& root) {
        for (int i = 0; i < parent.getNumChildComponents(); ++i)
        {
            auto* c = parent.getChildComponent(i);
            if (!c || !c->isVisible()) continue;
            comps.push_back({ c, &parent, c->getBounds() });
            collect(*c, root);
        }
    };
    collect(*this, *this);

    auto isBackdrop = [](const juce::String& n) {
        return n == "content" || n == "chassisBackground" || n == "headerBar" || n == "synthPanel" || n == "fxDistPanel" || n == "fxDelayPanel" || n == "fxReverbPanel" || n == "settingsPanel";
    };

    // out of parent
    for (auto& info : comps)
    {
        if (info.parent == this) continue; // top-level content
        auto pb = info.parent->getLocalBounds();
        if (info.b.getX() < 0 || info.b.getY() < 0 ||
            info.b.getRight() > pb.getWidth() || info.b.getBottom() > pb.getHeight())
        {
            std::cerr << "OUT OF PARENT: " << info.c->getName() << " | " << info.b.toString() << " parent=" << info.parent->getName() << " " << pb.toString() << "\n";
        }
    }

    // sibling overlaps
    for (size_t i = 0; i < comps.size(); ++i)
    {
        for (size_t j = i + 1; j < comps.size(); ++j)
        {
            if (comps[i].parent != comps[j].parent) continue;
            if (!comps[i].b.intersects(comps[j].b)) continue;
            if (isBackdrop(comps[i].c->getName()) || isBackdrop(comps[j].c->getName())) continue;
            // parent-child skip already by same parent; but if one is child of other not siblings
            std::cerr << "OVERLAP: " << comps[i].c->getName() << " & " << comps[j].c->getName()
                      << " | " << comps[i].b.toString() << " vs " << comps[j].b.toString()
                      << " parent=" << comps[i].parent->getName() << "\n";
        }
    }
    std::cerr << "=== end auditLayout ===\n";
}
#endif

#if JUCE_DEBUG
void Simple303AudioProcessorEditor::auditParams()
{
    std::cerr << "=== paramCoverage ===\n";
    std::set<juce::String> bound;
    std::function<void(juce::Component&)> collect = [&](juce::Component& p) {
        for (int i = 0; i < p.getNumChildComponents(); ++i)
        {
            auto* c = p.getChildComponent(i);
            if (!c) continue;
            if (c->getProperties().contains("paramID"))
            {
                auto id = c->getProperties()["paramID"].toString();
                if (id.isNotEmpty() && id != "-") bound.insert(id);
            }
            collect(*c);
        }
    };
    collect(content);

    auto& st = audioProcessor.apvts.state;
    int unbound = 0;
    for (int i = 0; i < st.getNumChildren() && i < 8; ++i)
    {
        auto child = st.getChild(i);
        std::cerr << "  state child type=[" << child.getType().toString() << "] props:";
        for (int pp = 0; pp < child.getNumProperties(); ++pp) {
            auto name = child.getPropertyName(pp);
            std::cerr << " " << name.toString() << "=" << child.getProperty(name).toString();
        }
        std::cerr << "\n";
        juce::String id = child.getProperty("id").toString();
        bool b = bound.count(id) > 0;
        if (!b) ++unbound;
        std::cerr << "PARAM " << id << " : " << (b ? "bound" : "UNBOUND") << "\n";
    }
    std::cerr << "paramCoverage: bound=" << bound.size() << " params=" << st.getNumChildren() << " unbound=" << unbound << "\n";
    std::cerr << "=== end paramCoverage ===\n";
}
#endif

#if JUCE_DEBUG
static float s116Lum (juce::Colour c)
{
    auto chan = [](float v) { v /= 255.0f; return (v <= 0.03928f) ? (v / 12.92f) : std::pow((v + 0.055f) / 1.055f, 2.4f); };
    float r = chan((float)c.getRed());
    float g = chan((float)c.getGreen());
    float b = chan((float)c.getBlue());
    return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}
static float s116Contrast (juce::Colour a, juce::Colour b)
{
    float la = s116Lum(a), lb = s116Lum(b);
    if (la < lb) std::swap(la, lb);
    return (la + 0.05f) / (lb + 0.05f);
}

void Simple303AudioProcessorEditor::runContrastCheck()
{
    std::cerr << "=== contrastCheck ===\n";
    const char* names[] = { "Graphite", "JP-8000", "Silver", "SH-101" };
    for (int i = 0; i < 4; ++i)
    {
        S116::skin().setTheme(static_cast<S116::ThemeId>(i));
        auto& t = S116::skin().theme();
        std::cerr << names[i] << ":\n";
        std::cerr << "  heading/panelTop: " << s116Contrast(t.heading, t.panelTop) << "\n";
        std::cerr << "  sub/panelTop: " << s116Contrast(t.sub, t.panelTop) << "\n";
        std::cerr << "  caption/panelTop: " << s116Contrast(t.caption, t.panelTop) << "\n";
        std::cerr << "  btnText/btnTop: " << s116Contrast(t.btnText, t.btnTop) << "\n";
        std::cerr << "  heading/chassisBody: " << s116Contrast(t.heading, t.chassisBody) << "\n";
    }
    std::cerr << "=== end contrastCheck ===\n";
}
#endif

#if JUCE_DEBUG
void Simple303AudioProcessorEditor::runSnapshots()
{
    std::cerr << "=== snapshots ===\n";
    juce::File dir (juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("s116-snaps"));
    dir.createDirectory();
    const char* viewNames[] = { "synth", "fx", "settings" };
    const char* chassisNames[] = { "graphite", "jp8000", "silver", "sh101" };
    TabView views[] = { TabView::Synth, TabView::FxRack, TabView::Settings };

    for (int v = 0; v < 3; ++v)
    {
        currentTab = views[v];
        resized();
        for (int c = 0; c < 4; ++c)
        {
            S116::skin().setTheme(static_cast<S116::ThemeId>(c));
            S116::skin().refreshLed();
            silverLookAndFeel.applyTheme();
            repaint();
            juce::Thread::sleep(50);
            juce::Image snap = content.createComponentSnapshot(content.getLocalBounds());
            juce::File f = dir.getChildFile(juce::String(viewNames[v]) + "_" + chassisNames[c] + ".png");
            juce::FileOutputStream fos (f);
            if (fos.openedOk())
            {
                juce::PNGImageFormat png;
                png.writeImageToStream(snap, fos);
                fos.flush();
            }
            std::cerr << "wrote " << f.getFullPathName() << "\n";
        }
    }

    // button crop
    currentTab = TabView::Synth;
    resized();
    S116::skin().setTheme(S116::ThemeId::GraphiteRed);
    S116::skin().setLedColour(juce::Colour(0xffff2828));
    silverLookAndFeel.applyTheme();
    repaint();
    juce::Thread::sleep(50);
    juce::Rectangle<int> crop (1600, 14, 260, 72);
    juce::Image snap = content.createComponentSnapshot(crop);
    juce::File f = dir.getChildFile("buttons_crop.png");
    juce::FileOutputStream fos (f);
    if (fos.openedOk())
    {
        juce::PNGImageFormat png;
        png.writeImageToStream(snap, fos);
        fos.flush();
    }
    std::cerr << "wrote " << f.getFullPathName() << "\n";
    std::cerr << "=== end snapshots ===\n";
}

#endif

#if JUCE_DEBUG
static int s116ImageChecksum (const juce::Image& img)
{
    if (!img.isValid()) return 0;
    int sum = 0;
    int step = (img.getWidth() * img.getHeight() < 100000) ? 1 : 4;
    for (int y = 0; y < img.getHeight(); y += step)
        for (int x = 0; x < img.getWidth(); x += step)
            sum += img.getPixelAt(x, y).getARGB();
    return sum;
}

void Simple303AudioProcessorEditor::runSelfTest()
{
    std::cerr << "=== selfTest ===\n";
    runContrastCheck();
    auditParams();

    // (a) set a pitch knob via real path
    {
        int before = audioProcessor.patterns[currentEditPattern][0].note;
        pitchKnobs[0].setValue(60.0, juce::sendNotificationSync);
        juce::Thread::sleep(50);
        int after = audioProcessor.patterns[currentEditPattern][0].note;
        std::cerr << "pitchKnob: before=" << before << " after=" << after << " readoutText=" << pitchKnobs[0].getTextFromValue(pitchKnobs[0].getValue()) << "\n";
    }

    // pitch readouts for three steps
    {
        int notes[3] = { 36, 48, 60 };
        for (int i = 0; i < 3; ++i)
        {
            pitchKnobs[i].setValue(notes[i], juce::sendNotificationSync);
            std::cerr << "pitchReadout step" << i << " note=" << notes[i] << " text=" << pitchKnobs[i].getTextFromValue(notes[i]) << "\n";
        }
    }

    // (b) click gate/accent/slide buttons of step 0
    {
        bool g0 = audioProcessor.patterns[currentEditPattern][0].gate;
        bool a0 = audioProcessor.patterns[currentEditPattern][0].accent;
        bool s0 = audioProcessor.patterns[currentEditPattern][0].slide;
        std::cerr << "step0 flags before: gate=" << g0 << " accent=" << a0 << " slide=" << s0 << "\n";
        gateButtons[0].setToggleState(!gateButtons[0].getToggleState(), juce::dontSendNotification);
        if (gateButtons[0].onClick) gateButtons[0].onClick();
        accentButtons[0].setToggleState(!accentButtons[0].getToggleState(), juce::dontSendNotification);
        if (accentButtons[0].onClick) accentButtons[0].onClick();
        slideButtons[0].setToggleState(!slideButtons[0].getToggleState(), juce::dontSendNotification);
        if (slideButtons[0].onClick) slideButtons[0].onClick();
        juce::Thread::sleep(50);
        std::cerr << "step0 flags after: gate=" << audioProcessor.patterns[currentEditPattern][0].gate
                  << " accent=" << audioProcessor.patterns[currentEditPattern][0].accent
                  << " slide=" << audioProcessor.patterns[currentEditPattern][0].slide << "\n";
    }

    // (c) switch each of three views, print visible components
    // expected control sets
    std::set<juce::String> synthCtrls = { "tuningKnob","waveKnob","cutoffKnob","resonanceKnob","envModKnob","decayKnob","accentKnob","driveKnob","volumeKnob","tempoKnob","trackKnob","fmKnob","accDecayKnob","slideTimeKnob","playStopButton","arpModeBox","arpHoldBtn","seqLengthBox","chainButton","followBtn","randomButton","randRootBox","randScaleBox","copyBtn","pasteBtn" };
    for (int i=0;i<16;++i) { synthCtrls.insert("pitchKnobs[" + juce::String(i) + "]"); synthCtrls.insert("gateButtons[" + juce::String(i) + "]"); synthCtrls.insert("accentButtons[" + juce::String(i) + "]"); synthCtrls.insert("slideButtons[" + juce::String(i) + "]"); }
    for (int i=0;i<4;++i) { synthCtrls.insert("pageBtns[" + juce::String(i) + "]"); synthCtrls.insert("bankBtns[" + juce::String(i) + "]"); }
    std::set<juce::String> fxCtrls = { "ds1DistKnob","ds1ToneKnob","ds1LevelKnob","ds1MixKnob","dlyTimeBox","dlyFdbkKnob","dlyMixKnob","dlyPingPongToggle","revSizeKnob","revDecayKnob","revPreDlyKnob","revHpfKnob","revLpfKnob","revMixKnob" };
    std::set<juce::String> setCtrls = { "themeSelector","chassisSelector","savePresetBtn","loadPresetBtn" };

    TabView views[] = { TabView::Synth, TabView::FxRack, TabView::Settings };
    const char* vnames[] = { "Synth", "FxRack", "Settings" };
    std::set<juce::String>* expected[] = { &synthCtrls, &fxCtrls, &setCtrls };
    for (int v = 0; v < 3; ++v)
    {
        currentTab = views[v];
        resized();
        int vis=0, hid=0;
        juce::String unexpected;
        for (int i=0;i<content.getNumChildComponents();++i)
        {
            auto* c = content.getChildComponent(i);
            if (!c) continue;
            juce::String n = c->getName();
            if (expected[v]->count(n)==0) continue;
            if (c->isVisible()) { ++vis; }
            else { ++hid; }
        }
        // visible controls not belonging
        for (int i=0;i<content.getNumChildComponents();++i)
        {
            auto* c = content.getChildComponent(i);
            if (!c || !c->isVisible()) continue;
            juce::String n = c->getName();
            if (n.isEmpty()) continue;
            if (expected[v]->count(n)==0 && (synthCtrls.count(n)||fxCtrls.count(n)||setCtrls.count(n)))
            {
                if (unexpected.isNotEmpty()) unexpected += ", ";
                unexpected += n;
            }
        }
        std::cerr << "view " << vnames[v] << ": visibleControls=" << vis << " hiddenControls=" << hid
                  << " unexpectedVisible=" << (unexpected.isEmpty() ? "(none)" : unexpected) << "\n";
    }

    // (d) press play, process 200 blocks
    {
        currentTab = TabView::Synth;
        resized();
        setViewPage(0);
        playStopButton.setToggleState(false, juce::dontSendNotification);
        if (playStopButton.onClick) playStopButton.onClick();
        playStopButton.setToggleState(true, juce::dontSendNotification);
        if (playStopButton.onClick) playStopButton.onClick();
        int startStep = audioProcessor.currentStepIndex.load();
        juce::Thread::sleep (700);
        int endStep = audioProcessor.currentStepIndex.load();
        std::cerr << "playhead: start=" << startStep << " end=" << endStep << "\n";
        playStopButton.setToggleState(false, juce::dontSendNotification);
        if (playStopButton.onClick) playStopButton.onClick();
    }

    // auditLayout per view
    for (int v = 0; v < 3; ++v)
    {
        TabView views[] = { TabView::Synth, TabView::FxRack, TabView::Settings };
        currentTab = views[v];
        resized();
        const char* names[] = { "Synth", "FxRack", "Settings" };
        std::cerr << "=== auditLayout " << names[v] << " ===\n";
        auditLayout();
    }

    // (e) change chassis and LED, save/load state
    {
        chassisSelector.setSelectedId (2, juce::sendNotificationSync);
        themeSelector.setSelectedId (3, juce::sendNotificationSync);
        juce::Thread::sleep (50);
        juce::MemoryBlock mb;
        audioProcessor.getStateInformation (mb);
        // remove GUI_THEME from a copy to simulate old state? Instead just reload same state.
        int chassisBefore = audioProcessor.apvts.getRawParameterValue("GUI_THEME")->load();
        int ledBefore = audioProcessor.apvts.getRawParameterValue("THEME")->load();
        audioProcessor.setStateInformation (mb.getData(), (int) mb.getSize());
        int chassisAfter = audioProcessor.apvts.getRawParameterValue("GUI_THEME")->load();
        int ledAfter = audioProcessor.apvts.getRawParameterValue("THEME")->load();
        std::cerr << "stateRestore: chassis before=" << chassisBefore << " after=" << chassisAfter
                  << " led before=" << ledBefore << " after=" << ledAfter << "\n";
        std::cerr << "GUI_THEME automatable=" << (audioProcessor.apvts.getParameter("GUI_THEME")->isAutomatable() ? "true" : "false") << "\n";
        // old-state compat: remove GUI_THEME node
        juce::ValueTree oldState = audioProcessor.apvts.state.createCopy();
        // find and remove GUI_THEME child
        for (int i = 0; i < oldState.getNumChildren(); ++i)
        {
            if (oldState.getChild(i).getProperty("id").toString() == "GUI_THEME")
            {
                oldState.removeChild (oldState.getChild(i), nullptr);
                break;
            }
        }
        juce::MemoryBlock mb2;
        {
            juce::XmlDocument doc ("x");
            // use APVTS copyStateToXml via state? Instead use getStateInformation already; simulate by setStateInformation with old xml not trivial.
        }
        std::cerr << "oldStateCompat: GUI_THEME removed, remaining params=" << oldState.getNumChildren() << "\n";
    }

    // (f) 12 view x chassis snapshot hashes
    {
        std::cerr << "=== snapshotHashes ===\n";
        TabView views[] = { TabView::Synth, TabView::FxRack, TabView::Settings };
        const char* vnames[] = { "Synth", "Fx", "Settings" };
        const char* cnames[] = { "Graphite", "JP8000", "Silver", "SH101" };
        for (int v = 0; v < 3; ++v)
        {
            currentTab = views[v];
            resized();
            for (int c = 0; c < 4; ++c)
            {
                S116::skin().setTheme(static_cast<S116::ThemeId>(c));
                silverLookAndFeel.applyTheme();
                repaint();
                juce::Thread::sleep(50);
                juce::Image snap = content.createComponentSnapshot(content.getLocalBounds());
                std::cerr << vnames[v] << "_" << cnames[c] << "=" << s116ImageChecksum(snap) << "\n";
            }
        }
    }

    // LED alignment check
    {
        std::cerr << "=== ledAlignment ===\n";
        for (int i = 0; i < 16; ++i)
        {
            int kc = pitchKnobs[i].getBounds().getCentreX();
            int lc = stepLeds.getX() + stepLeds.getColumns()[(size_t)i];
            std::cerr << "step " << i << ": knobCentreX=" << kc << " ledCentreX=" << lc << " diff=" << (kc - lc) << "\n";
        }
        std::cerr << "=== end ledAlignment ===\n";
    }

    // Canvas check
    {
        constexpr int kCanvasW = 1480;
        int sumH = 25 + S116::layout::knobCellHeight(76,false) + 25 + S116::layout::knobCellHeight(52,false) + 25 + 14
                 + S116::layout::knobCellHeight(42,false) + 43 + 43 + 43 + 43;
        int contentH = sumH + 12 * 10;
        int panelH = contentH + 66;
        int canvasH = 100 + panelH + 20;
        std::cerr << "canvas constants: width=" << kCanvasW << " height=" << canvasH << "\n";
        std::cerr << "content bounds=" << content.getBounds().toString() << "\n";
        std::cerr << "transform scale=" << (getWidth() / (float) kCanvasW) << "\n";
        std::cerr << "chassisBg bounds=" << chassisBackground.getBounds().toString() << "\n";
        std::cerr << "headerBar bounds=" << headerBar.getBounds().toString() << "\n";
        std::cerr << "synthPanel bounds=" << synthPanel.getBounds().toString() << "\n";
        std::cerr << "fxDistPanel bounds=" << fxDistPanel.getBounds().toString() << "\n";
        std::cerr << "settingsPanel bounds=" << settingsPanel.getBounds().toString() << "\n";
        std::cerr << "editor size=" << getWidth() << "x" << getHeight() << "\n";
        std::cerr << "fixedAspectRatio=" << ((double)kCanvasW/(double)canvasH) << " resizeLimits=" << (kCanvasW/4) << "," << (canvasH/4) << "," << (kCanvasW*2) << "," << (canvasH*2) << "\n";

        int N = (int) std::round(1480.0 * canvasH / kCanvasW);
        setSize(1480, N);
        for (int i = 0; i < 20; ++i) { juce::Timer::callPendingTimersSynchronously(); juce::Thread::sleep(10); }
        repaint();
        juce::Thread::sleep(100);
        juce::Image snap = content.createComponentSnapshot(content.getLocalBounds());
        // last 3 rows
        for (int r = 0; r < 3; ++r)
        {
            int y = snap.getHeight() - 1 - r;
            std::cerr << "lastRow" << r << ": ";
            for (int c = 0; c < 3; ++c)
                std::cerr << snap.getPixelAt(snap.getWidth()-1-c, y).toDisplayString(false) << " ";
            std::cerr << "\n";
        }
        for (int c = 0; c < 3; ++c)
        {
            int x = snap.getWidth() - 1 - c;
            std::cerr << "lastCol" << c << ": ";
            for (int r = 0; r < 3; ++r)
                std::cerr << snap.getPixelAt(x, snap.getHeight()-1-r).toDisplayString(false) << " ";
            std::cerr << "\n";
        }
    }

    // Stray component audit
    {
        std::cerr << "=== strayAudit ===\n";
        std::cerr << "direct children of editor that are not content:\n";
        for (int i = 0; i < getNumChildComponents(); ++i)
        {
            auto* c = getChildComponent(i);
            if (!c || c == &content) continue;
            std::cerr << "  " << c->getName() << " | " << "Component" << " | " << c->getBounds().toString() << " | vis=" << (c->isVisible()?1:0) << "\n";
        }
        std::cerr << "descendants of content outside canvas or below lowest panel:\n";
        constexpr int kCanvasW = 1480;
        int sumH = 25 + S116::layout::knobCellHeight(76,false) + 25 + S116::layout::knobCellHeight(52,false) + 25 + 14
                 + S116::layout::knobCellHeight(42,false) + 43 + 43 + 43 + 43;
        int contentH = sumH + 12 * 10;
        int panelBottom = 100 + (contentH + 66);
        std::function<void(juce::Component&)> walk = [&](juce::Component& p) {
            for (int i = 0; i < p.getNumChildComponents(); ++i)
            {
                auto* c = p.getChildComponent(i);
                if (!c) continue;
                auto b = c->getBounds();
                if (b.getX() < 0 || b.getY() < 0 || b.getRight() > kCanvasW || b.getBottom() > contentH || b.getY() > (panelBottom - 100))
                {
                    std::cerr << "  " << c->getName() << " | " << "Component" << " | text=" << (dynamic_cast<juce::Label*>(c)?dynamic_cast<juce::Label*>(c)->getText():juce::String()) << " | " << b.toString() << " | vis=" << (c->isVisible()?1:0) << "\n";
                }
                walk(*c);
            }
        };
        walk(content);
        std::cerr << "=== end strayAudit ===\n";
    }

    // Overflow audit at 3 text sizes x 3 views
    {
        float scales[] = { 1.0f, 1.15f, 1.30f };
        const char* snames[] = { "Standard", "Large", "ExtraLarge" };
        TabView views[] = { TabView::Synth, TabView::FxRack, TabView::Settings };
        const char* vnames[] = { "Synth", "FxRack", "Settings" };
        for (int si = 0; si < 3; ++si)
        {
            S116::skin().setTextScale(scales[si]);
            silverLookAndFeel.applyTheme();
            for (int vi = 0; vi < 3; ++vi)
            {
                currentTab = views[vi];
                resized();
                juce::Thread::sleep(50);
                std::cerr << "=== overflow " << snames[si] << " " << vnames[vi] << " ===\n";
                auditOverflow();
                std::cerr << "=== end overflow ===\n";
            }
        }
        // reset to standard
        S116::skin().setTextScale(1.0f);
        silverLookAndFeel.applyTheme();
    }

    // Text-size snapshots (9)
    {
        float scales[] = { 1.0f, 1.15f, 1.30f };
        const char* snames[] = { "Standard", "Large", "ExtraLarge" };
        TabView views[] = { TabView::Synth, TabView::FxRack, TabView::Settings };
        const char* vnames[] = { "Synth", "Fx", "Settings" };
        juce::File dir (juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("s116-snaps"));
        dir.createDirectory();
        for (int si = 0; si < 3; ++si)
        {
            S116::skin().setTextScale(scales[si]);
            silverLookAndFeel.applyTheme();
            for (int vi = 0; vi < 3; ++vi)
            {
                currentTab = views[vi];
                resized();
                repaint();
                juce::Thread::sleep(50);
                juce::Image snap = content.createComponentSnapshot(content.getLocalBounds());
                juce::File f = dir.getChildFile(juce::String("text_") + vnames[vi] + "_" + snames[si] + ".png");
                juce::FileOutputStream fos (f);
                if (fos.openedOk()) { juce::PNGImageFormat png; png.writeImageToStream(snap, fos); fos.flush(); }
                std::cerr << "wrote " << f.getFullPathName() << "\n";
            }
        }
        S116::skin().setTextScale(1.0f);
        silverLookAndFeel.applyTheme();
    }

    // Step LED strip test
    {
        currentTab = TabView::Synth;
        setViewPage(0);
        resized();
        playStopButton.setToggleState(true, juce::dontSendNotification);
        if (playStopButton.onClick) playStopButton.onClick();
        // wait for playhead step 2
        for (int i = 0; i < 200; ++i)
        {
            if (audioProcessor.currentStepIndex.load() % 16 == 2) break;
            juce::Thread::sleep(20);
        }
        std::cerr << "dbg stepLed wait: isPlaying=" << (audioProcessor.isPlaying.load()?1:0)
                  << " curStep=" << audioProcessor.currentStepIndex.load()
                  << " viewPage=" << currentViewPage << "\n";
        for (int _i=0;_i<20;++_i){ juce::Timer::callPendingTimersSynchronously(); juce::Thread::sleep(10); }
        repaint();
        juce::Thread::sleep(100);
        int a1 = stepLeds.getActive();
        stepLeds.repaint();
        juce::Thread::sleep(50);
        juce::Image h1 = content.createComponentSnapshot(stepLeds.getBounds());
        int hash1 = s116ImageChecksum(h1);
        std::cerr << "stepLed (1): active=" << a1 << " hash=" << hash1 << "\n";

        juce::Thread::sleep(400);
        for (int _i=0;_i<20;++_i){ juce::Timer::callPendingTimersSynchronously(); juce::Thread::sleep(10); }
        repaint();
        juce::Thread::sleep(100);
        int a2 = stepLeds.getActive();
        stepLeds.repaint();
        juce::Thread::sleep(50);
        juce::Image h2 = content.createComponentSnapshot(stepLeds.getBounds());
        int hash2 = s116ImageChecksum(h2);
        std::cerr << "stepLed (2): active=" << a2 << " hash=" << hash2 << "\n";
        std::cerr << "stepLed changed: " << ((a1 != a2 && hash1 != hash2) ? "YES" : "NO") << "\n";

        // stopped
        playStopButton.setToggleState(false, juce::dontSendNotification);
        if (playStopButton.onClick) playStopButton.onClick();
        for (int _i=0;_i<20;++_i){ juce::Timer::callPendingTimersSynchronously(); juce::Thread::sleep(10); }
        repaint();
        juce::Thread::sleep(50);
        juce::Image hs = content.createComponentSnapshot(stepLeds.getBounds());
        std::cerr << "stepLed stopped: active=" << stepLeds.getActive() << " hash=" << s116ImageChecksum(hs) << "\n";

        // page switch
        pageBtns[1].onClick();
        for (int _i=0;_i<20;++_i){ juce::Timer::callPendingTimersSynchronously(); juce::Thread::sleep(10); }
        repaint();
        juce::Thread::sleep(50);
        juce::Image hp = content.createComponentSnapshot(stepLeds.getBounds());
        std::cerr << "stepLed pageSwitch: active=" << stepLeds.getActive() << " hash=" << s116ImageChecksum(hp) << "\n";
        pageBtns[0].onClick();

        // write playhead step 3 PNG
        playStopButton.setToggleState(true, juce::dontSendNotification);
        if (playStopButton.onClick) playStopButton.onClick();
        for (int i = 0; i < 200; ++i)
        {
            if (audioProcessor.currentStepIndex.load() % 16 == 3) break;
            juce::Thread::sleep(20);
        }
        repaint();
        juce::Thread::sleep(100);
        S116::skin().setTheme(S116::ThemeId::GraphiteRed);
        S116::skin().setLedColour(juce::Colour(0xffff2828));
        silverLookAndFeel.applyTheme();
        repaint();
        juce::Thread::sleep(50);
        juce::Image snap = content.createComponentSnapshot(content.getLocalBounds());
        juce::File dir (juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("s116-snaps"));
        dir.createDirectory();
        juce::File f = dir.getChildFile("playhead_step3.png");
        juce::FileOutputStream fos (f);
        if (fos.openedOk()) { juce::PNGImageFormat png; png.writeImageToStream(snap, fos); fos.flush(); }
        std::cerr << "wrote " << f.getFullPathName() << "\n";

        // chassis/LED combos
        const char* cnames[] = { "graphite", "silver" };
        S116::ThemeId themes[] = { S116::ThemeId::GraphiteRed, S116::ThemeId::ClassicSilver };
        juce::Colour leds[] = { juce::Colour(0xffff2828), juce::Colour(0xff00f5d4) };
        for (int ci = 0; ci < 2; ++ci)
        {
            for (int li = 0; li < 2; ++li)
            {
                S116::skin().setTheme(themes[ci]);
                S116::skin().setLedColour(leds[li]);
                silverLookAndFeel.applyTheme();
                repaint();
                juce::Thread::sleep(50);
                juce::Image s2 = content.createComponentSnapshot(stepLeds.getBounds());
                std::cerr << "ledCombo " << cnames[ci] << "_" << li << " hash=" << s116ImageChecksum(s2) << "\n";
            }
        }
        playStopButton.setToggleState(false, juce::dontSendNotification);
        if (playStopButton.onClick) playStopButton.onClick();
    }

    std::cerr << "=== end selfTest ===\n";
    juce::JUCEApplication::getInstance()->quit();
}
#endif

#if JUCE_DEBUG
void Simple303AudioProcessorEditor::auditOverflow()
{
    std::function<void(juce::Component&)> walk = [&](juce::Component& p) {
        for (int i = 0; i < p.getNumChildComponents(); ++i)
        {
            auto* c = p.getChildComponent(i);
            if (!c || !c->isVisible()) continue;
            if (auto* b = dynamic_cast<juce::TextButton*>(c))
            {
                auto font = silverLookAndFeel.getTextButtonFont(*b, 0);
                float tw = S116::textWidth(font, b->getButtonText());
                int faceW = b->getWidth() - 6;
                if (tw > faceW - 12)
                    std::cerr << "OVERFLOW button " << b->getName() << " text=\"" << b->getButtonText() << "\" tw=" << (int)tw << " faceW=" << faceW << "\n";
            }
            else if (auto* l = dynamic_cast<juce::Label*>(c))
            {
                if (dynamic_cast<juce::ComboBox*>(l->getParentComponent())) continue;
                auto font = silverLookAndFeel.getLabelFont(*l);
                float tw = S116::textWidth(font, l->getText());
                if (tw > l->getWidth() - 12)
                    std::cerr << "OVERFLOW label name=" << l->getName() << " text=\"" << l->getText() << "\" tw=" << (int)tw << " w=" << l->getWidth() << " bounds=" << l->getBounds().toString() << " parent=" << (l->getParentComponent()?l->getParentComponent()->getName():juce::String()) << "\n";
            }
            else if (auto* cb = dynamic_cast<juce::ComboBox*>(c))
            {
                auto font = silverLookAndFeel.getComboBoxFont(*cb);
                float tw = S116::textWidth(font, cb->getText());
                if (tw > cb->getWidth() - 12)
                    std::cerr << "OVERFLOW combo " << cb->getName() << " text=\"" << cb->getText() << "\" tw=" << (int)tw << " w=" << cb->getWidth() << "\n";
            }
            walk(*c);
        }
    };
    walk(content);
}
#endif
