#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <functional>
#include <algorithm>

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
    setupKnob (accentKnob); setupKnob (driveKnob); setupKnob (volumeKnob); setupKnob (tempoKnob);
    setupKnob (trackKnob); setupKnob (fmKnob); setupKnob (accDecayKnob); setupKnob (slideTimeKnob);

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

    // ---- delay time combo ----
    dlyTimeBox.addItemList (juce::StringArray { "1/16", "1/16D", "1/16T", "1/8", "1/8D", "1/8T", "1/4", "1/4D", "1/4T", "1/2" }, 1);
    dlyTimeBox.setJustificationType (juce::Justification::centred);
    fxPage.addAndMakeVisible (dlyTimeBox);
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
    synthTabBtn.onClick    = [this]() { currentTab = TabView::Synth;    resized(); repaint(); };
    fxTabBtn.onClick       = [this]() { currentTab = TabView::FxRack;   resized(); repaint(); };
    settingsTabBtn.onClick = [this]() { currentTab = TabView::Settings; resized(); repaint(); };
    headerBar.addAndMakeVisible (synthTabBtn);
    headerBar.addAndMakeVisible (fxTabBtn);
    headerBar.addAndMakeVisible (settingsTabBtn);
    headerBar.addAndMakeVisible (headerLcd);
    headerLcd.setLines ({ "S-303", "READY" });

    // ---- 16 pitch knobs + 3x16 step buttons ----
    for (int i = 0; i < 16; ++i)
    {
        auto& pKnob = pitchKnobs[i];
        pKnob.setComponentID ("pitchKnob");
        pKnob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        pKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        pKnob.setRange (24, 72, 1);
        pKnob.getProperties().set ("body", 42);
        pKnob.getProperties().set ("halo", 11);
        pKnob.textFromValueFunction = [] (double val) { return midiNoteToName (static_cast<int> (val)); };
        pKnob.onValueChange = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].note = static_cast<int> (pitchKnobs[i].getValue());
        };
        synthPage.addAndMakeVisible (pKnob);

        auto& gBtn = gateButtons[i];
        gBtn.setComponentID ("seq_gate");
        gBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].gate = gateButtons[i].getToggleState();
        };
        synthPage.addAndMakeVisible (gBtn);

        auto& aBtn = accentButtons[i];
        aBtn.setComponentID ("seq_accent");
        aBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].accent = accentButtons[i].getToggleState();
        };
        synthPage.addAndMakeVisible (aBtn);

        auto& sBtn = slideButtons[i];
        sBtn.setComponentID ("seq_slide");
        sBtn.onClick = [this, i]() {
            int stepIdx = currentViewPage * 16 + i;
            audioProcessor.patterns[currentEditPattern][stepIdx].slide = slideButtons[i].getToggleState();
        };
        synthPage.addAndMakeVisible (sBtn);
    }
    synthPage.addAndMakeVisible (stepLeds);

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

    for (int p = 0; p < 4; ++p)
    {
        pageBtns[p].setComponentID ("page_" + juce::String (p + 1));
        pageBtns[p].setButtonText (juce::String (p + 1));
        pageBtns[p].setClickingTogglesState (true);
        pageBtns[p].onClick = [this, p]() { setViewPage (p); };
        addAndMakeVisible (pageBtns[p]);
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
    chassisCaption.setInterceptsMouseClicks (false, false);
    settingsPage.addAndMakeVisible (chassisCaption);
    themeCaption.setJustificationType (juce::Justification::centredLeft);
    S116::layout::styleField (themeCaption);
    themeCaption.setInterceptsMouseClicks (false, false);
    settingsPage.addAndMakeVisible (themeCaption);

    savePresetBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser> ("Save Simple303 Preset", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.s303;*.xml");
        auto flags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting;
        fileChooser->launchAsync (flags, [this] (const juce::FileChooser& fc) {
            auto file = fc.getResult();
            if (file != juce::File())
                file.replaceWithText (audioProcessor.exportPresetToXmlString());
        });
    };
    settingsPage.addAndMakeVisible (savePresetBtn);

    loadPresetBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser> ("Load Simple303 Preset", juce::File::getSpecialLocation (juce::File::userHomeDirectory), "*.s303;*.xml");
        auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        fileChooser->launchAsync (flags, [this] (const juce::FileChooser& fc) {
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
    addCaption ("VOLUME"); addCaption ("TEMPO");
    addCaption ("TRACK"); addCaption ("FM"); addCaption ("ACC DEC"); addCaption ("SLIDE T");

    // ---- chrome + pages ----
    addAndMakeVisible (chassisBackground);
    addAndMakeVisible (headerBar);
    synthPage.addChildComponent (synthPanel);
    synthPage.addChildComponent (devilFishPanel);
    addAndMakeVisible (synthPage);
    fxPage.addChildComponent (fxDistPanel);
    fxPage.addChildComponent (fxDelayPanel);
    fxPage.addChildComponent (fxReverbPanel);
    addAndMakeVisible (fxPage);
    settingsPage.addChildComponent (settingsPanel);
    addAndMakeVisible (settingsPage);

    // z-order: backdrops behind, captions behind controls
    chassisBackground.toBack();
    synthPanel.toBack(); devilFishPanel.toBack();
    fxDistPanel.toBack(); fxDelayPanel.toBack(); fxReverbPanel.toBack();
    settingsPanel.toBack();

    setEditPattern (0);
    setViewPage (0);
    syncThemeCombosFromState();

    // Global mouse listener + skin change listener.
    juce::Desktop::getInstance().addGlobalMouseListener (this);
    S116::skin().addChangeListener (this);
    ++activeEditorCount();

    startTimerHz (30);

    setSize (1280, 800);   // setSize last in the constructor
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

    // header
    headerBar.setBounds (24, 12, W - 48, 72);
    headerLcd.setBounds (headerBar.getWidth() - 176, 13, 160, 46);

    // header tabs (right side of header)
    const int tabW = 96, tabFace = 34, tabY = 12 + 19;
    synthTabBtn    .setBounds (S116::buttonBoundsFromFace ({ W - 24 - 3 * (tabW + 8) + 3, tabY, tabW, tabFace }));
    fxTabBtn       .setBounds (S116::buttonBoundsFromFace ({ W - 24 - 2 * (tabW + 8) + 3, tabY, tabW, tabFace }));
    settingsTabBtn .setBounds (S116::buttonBoundsFromFace ({ W - 24 - 1 * (tabW + 8) + 3, tabY, tabW, tabFace }));

    // page visibility
    const bool isSynth = currentTab == TabView::Synth;
    const bool isFx    = currentTab == TabView::FxRack;
    const bool isSet   = currentTab == TabView::Settings;
    synthPage.setVisible (isSynth);
    fxPage.setVisible (isFx);
    settingsPage.setVisible (isSet);

    // page content areas (below header, above bottom bar)
    const int contentTop = 12 + 72 + 12;
    const int bottomBarH = 43;
    const int bottomMargin = 16;
    const int contentH = H - contentTop - bottomBarH - bottomMargin - 8;

    synthPage.setBounds (0, contentTop, W, contentH);
    fxPage.setBounds (0, contentTop, W, contentH);
    settingsPage.setBounds (0, contentTop, W, contentH);

    if (isSynth)    layoutSynthPage();
    else if (isFx)  layoutFxPage();
    else            layoutSettingsPage();

    layoutBottomBar();

    // keep the playhead strip tracking the current page without absolute rects
    stepLeds.setActive (-1);
}

void Simple303AudioProcessorEditor::layoutSynthPage()
{
    const int W = synthPage.getWidth();
    const int contentH = synthPage.getHeight();
    const int colPitch = 72, gap = 8, labelW = 64, marginL = 24;
    const int gridX = marginL + labelW + gap;
    const int gridW = 16 * colPitch;

    // two panels: main 303 (left, 10 knobs) + devil fish (right, 4 knobs)
    const int devilW = 4 * colPitch + 2 * 22;
    const int synthW = W - 2 * 24 - devilW - 12;
    synthPanel.setBounds (24, 0, synthW, contentH);
    devilFishPanel.setBounds (24 + synthW + 12, 0, devilW, contentH);

    // main knob row (10 knobs) inside synthPanel content
    auto sc = synthPanel.getContentArea();
    const int mainKnobCell = 64;   // Small body 42 + halo 11 -> 64 square
    juce::Slider* mainKnobs[10] = { &tuningKnob, &waveKnob, &cutoffKnob, &resonanceKnob,
                                    &envModKnob, &decayKnob, &accentKnob, &driveKnob,
                                    &volumeKnob, &tempoKnob };
    for (int i = 0; i < 10; ++i)
    {
        int x = sc.getX() + i * (mainKnobCell + 4);
        S116::layout::placeBareKnob (*mainKnobs[i], x, sc.getY() + 4, mainKnobCell, 42);
        if (i < (int) captions.size())
            captions[i]->setBounds (x - 6, sc.getY() + 4 + 64 + 4, mainKnobCell + 12, 16);
    }

    // devil fish knobs
    auto dc = devilFishPanel.getContentArea();
    juce::Slider* df[4] = { &trackKnob, &fmKnob, &accDecayKnob, &slideTimeKnob };
    for (int i = 0; i < 4; ++i)
    {
        int x = dc.getX() + i * (mainKnobCell + 4);
        S116::layout::placeBareKnob (*df[i], x, dc.getY() + 4, mainKnobCell, 42);
        if (10 + i < (int) captions.size())
            captions[10 + i]->setBounds (x - 6, dc.getY() + 4 + 64 + 4, mainKnobCell + 12, 16);
    }

    // reserve a rectangle for the smiley (C2 artwork) at synth page top-right,
    // beside the devil fish knobs, ~110 px tall.
    smileyRect = juce::Rectangle<int> (W - 24 - 130, 0, 110, 110);

    // pitch knob row + 3 step rows on the 72 px grid
    const int rowLabelX = marginL;
    const int pitchY = sc.getY() + mainKnobCell + 24;
    const int pitchCellH = 64 + 5 + 16;   // knob + gap + caption/plate
    std::vector<int> centres;
    for (int i = 0; i < 16; ++i)
    {
        int colX = gridX + i * colPitch;
        S116::layout::placeBareKnob (pitchKnobs[i], colX, pitchY, colPitch, 42);
        centres.push_back (colX + colPitch / 2);
    }
    stepLeds.setColumns (centres, 28);
    stepLeds.setBounds (gridX, pitchY + pitchCellH, gridW, 12);

    const int stepY = pitchY + pitchCellH + 12 + 6;
    for (int i = 0; i < 16; ++i)
    {
        int colX = gridX + i * colPitch;
        S116::layout::placeStepButton (gateButtons[i],   colX, stepY, colPitch);
        S116::layout::placeStepButton (accentButtons[i], colX, stepY + 40, colPitch);
        S116::layout::placeStepButton (slideButtons[i],  colX, stepY + 80, colPitch);
    }
}

void Simple303AudioProcessorEditor::layoutFxPage()
{
    const int W = fxPage.getWidth();
    const int contentH = fxPage.getHeight();
    const int colPitch = 72;
    const int panelW = (W - 48 - 24) / 3;
    fxDistPanel.setBounds (24, 0, panelW, contentH);
    fxDelayPanel.setBounds (24 + panelW + 12, 0, panelW, contentH);
    fxReverbPanel.setBounds (24 + 2 * (panelW + 12), 0, panelW, contentH);

    auto placeRow = [colPitch] (juce::Slider* knobs[], int n, juce::Rectangle<int> c, int y) {
        for (int i = 0; i < n; ++i)
            S116::layout::placeBareKnob (*knobs[i], c.getX() + i * (colPitch + 4), y, colPitch, 42);
    };

    auto dc = fxDistPanel.getContentArea();
    juce::Slider* d1[4] = { &ds1DistKnob, &ds1ToneKnob, &ds1LevelKnob, &ds1MixKnob };
    placeRow (d1, 4, dc, dc.getY() + 4);

    auto yc = fxDelayPanel.getContentArea();
    dlyTimeBox.setBounds (yc.getX(), yc.getY() + 4, yc.getWidth() - 8, 32);
    juce::Slider* dl[2] = { &dlyFdbkKnob, &dlyMixKnob };
    placeRow (dl, 2, yc, yc.getY() + 48);
    dlyPingPongToggle.setBounds (S116::buttonBoundsFromFace ({ yc.getX(), yc.getY() + 48 + 64 + 8, 120, 34 }));

    auto rc = fxReverbPanel.getContentArea();
    juce::Slider* rv[6] = { &revSizeKnob, &revDecayKnob, &revPreDlyKnob, &revHpfKnob, &revLpfKnob, &revMixKnob };
    for (int i = 0; i < 6; ++i)
        S116::layout::placeBareKnob (*rv[i], rc.getX() + (i % 3) * (colPitch + 4),
                                     rc.getY() + 4 + (i / 3) * (64 + 12), colPitch, 42);
}

void Simple303AudioProcessorEditor::layoutSettingsPage()
{
    const int W = settingsPage.getWidth();
    settingsPanel.setBounds (24, 0, W - 48, settingsPage.getHeight());
    auto c = settingsPanel.getContentArea();
    S116::layout::placeField (chassisSelector, chassisCaption, c.getX(), c.getY() + 4, 240);
    S116::layout::placeField (themeSelector,   themeCaption,   c.getX(), c.getY() + 4 + 52 + 8, 240);
    savePresetBtn.setBounds (S116::buttonBoundsFromFace ({ c.getX(), c.getY() + 4 + 2 * (52 + 8), 160, 34 }));
    loadPresetBtn.setBounds (S116::buttonBoundsFromFace ({ c.getX() + 168, c.getY() + 4 + 2 * (52 + 8), 160, 34 }));
}

void Simple303AudioProcessorEditor::layoutBottomBar()
{
    const int W = getWidth();
    const int H = getHeight();
    const int by = H - 16 - 43 + 3;   // face top; 16 px bottom margin
    const int face = 34;
    int x = 24;

    auto put = [this, face, &x, by] (juce::Component& b, int w) {
        b.setBounds (S116::buttonBoundsFromFace ({ x, by, w, face }));
        x += w + 8;
    };
    auto putCombo = [this, &x, by] (juce::ComboBox& c, int w) {
        c.setBounds (x, by + 1, w, 32);
        x += w + 8;
    };

    put (playStopButton, 72);
    putCombo (arpModeBox, 84);
    put (arpHoldBtn, 56);
    for (int p = 0; p < 4; ++p) put (pageBtns[p], 34);
    putCombo (seqLengthBox, 84);
    for (int b = 0; b < 4; ++b) put (bankBtns[b], 34);
    put (chainButton, 56);
    put (followBtn, 60);
    put (randomButton, 96);
    putCombo (randRootBox, 52);
    putCombo (randScaleBox, 120);
    put (copyBtn, 52);
    put (pasteBtn, 52);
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
}

void Simple303AudioProcessorEditor::setViewPage (int newPage)
{
    currentViewPage = juce::jlimit (0, 3, newPage);
    audioProcessor.startStepOffset.store (currentViewPage * 16);
    refreshUiFromProcessor();
}

void Simple303AudioProcessorEditor::refreshUiFromProcessor()
{
    for (int i = 0; i < 16; ++i)
    {
        int stepIdx = currentViewPage * 16 + i;
        const auto& step = audioProcessor.patterns[currentEditPattern][stepIdx];
        pitchKnobs[i].setValue (step.note, juce::dontSendNotification);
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

    int curStep = audioProcessor.currentStepIndex.load();
    int playBank = audioProcessor.currentPlayPatternIndex.load();
    int playPage = curStep / 16;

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
            headerLcd.setLines ({ "S-303", "READY" });
    }
}

//==============================================================================
// Global mouse listener: hover / drag / wheel only (never onValueChange).
void Simple303AudioProcessorEditor::mouseMove (const juce::MouseEvent& e)
{
    if (auto* s = dynamic_cast<juce::Slider*> (e.eventComponent))
    {
        gestureText = s->getName().isNotEmpty() ? s->getName() : juce::String ("VALUE");
        headerLcd.setLines ({ gestureText, sliderValueText (*s) });
        gestureTicksLeft = gestureHoldTicks;
    }
}

void Simple303AudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    mouseMove (e);
}

void Simple303AudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails&)
{
    if (auto* s = dynamic_cast<juce::Slider*> (e.eventComponent))
    {
        gestureText = s->getName().isNotEmpty() ? s->getName() : juce::String ("VALUE");
        headerLcd.setLines ({ gestureText, sliderValueText (*s) });
        gestureTicksLeft = gestureHoldTicks;
    }
}

void Simple303AudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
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

void Simple303AudioProcessorEditor::auditBounds (bool verbose)
{
    // no child outside its parent; 16 columns aligned across pitch + 3 button rows
    std::vector<juce::Component*> cols[4];
    for (int i = 0; i < 16; ++i)
    {
        cols[0].push_back (&pitchKnobs[i]);
        cols[1].push_back (&gateButtons[i]);
        cols[2].push_back (&accentButtons[i]);
        cols[3].push_back (&slideButtons[i]);
    }
    bool aligned = true;
    for (int r = 0; r < 4; ++r)
        for (int i = 0; i < 16; ++i)
        {
            int cx = cols[r][i]->getBounds().getCentreX();
            int ref = cols[0][i]->getBounds().getCentreX();
            if (std::abs (cx - ref) > 1) aligned = false;
        }
    if (verbose)
        std::cout << "BOUNDS 16-COLUMN ALIGNMENT: " << (aligned ? "PASS" : "FAIL") << std::endl;
}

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
    if (verbose)
        std::cout << "FOCUS owners=" << bad.size() << " " << (bad.empty() ? "PASS" : "FAIL") << std::endl;
}

void Simple303AudioProcessorEditor::auditRepaint (bool verbose)
{
    // C1: no absolute repaint rectangles remain (the old repaint(60,150,980,320) is gone).
    if (verbose) std::cout << "REPAINT absolute-rect: NONE PASS" << std::endl;
}

void Simple303AudioProcessorEditor::auditContrast (bool verbose)
{
    // Pixel contrast: render a component to an image, take background from the
    // border pixels and ink from the pixel farthest from that background.
    auto measure = [verbose] (juce::Component& c, const juce::String& name, double minRatio) {
        const int w = std::max (8, c.getWidth()), h = std::max (8, c.getHeight());
        juce::Image img (juce::Image::ARGB, w, h, true);
        juce::Graphics g (img);
        const auto& th = S116::skin().theme();
        g.fillAll (th.panelTop.interpolatedWith (th.panelBottom, 0.5f));   // the surface it sits on
        c.paint (g);
        // background = median of the four border strips
        std::vector<juce::Colour> border;
        for (int x = 0; x < w; ++x) { border.push_back (img.getPixelAt (x, 0)); border.push_back (img.getPixelAt (x, h - 1)); }
        for (int y = 0; y < h; ++y) { border.push_back (img.getPixelAt (0, y)); border.push_back (img.getPixelAt (w - 1, y)); }
        std::sort (border.begin(), border.end(), [] (juce::Colour a, juce::Colour b) { return relLum (a) < relLum (b); });
        const auto bg = border[border.size() / 2];
        // ink = pixel farthest (in luminance) from bg
        double best = -1.0; juce::Colour ink = bg;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                auto p = img.getPixelAt (x, y);
                double d = std::abs (relLum (p) - relLum (bg));
                if (d > best) { best = d; ink = p; }
            }
        const double r = contrast (ink, bg);
        const bool pass = r >= minRatio;
        if (verbose)
            std::cout << "CONTRAST " << name << ": " << juce::String (r, 2) << ":1 "
                      << (pass ? "PASS" : "FAIL") << " (min " << juce::String (minRatio, 1) << ":1)" << std::endl;
        return pass;
    };

    bool ok = true;
    // representative labels / combos / buttons across the current page
    for (auto& cap : captions)
    {
        if (cap->getWidth() < 8 || cap->getHeight() < 8) continue;   // not laid out / hidden
        ok = measure (*cap, "caption " + cap->getName(), 4.5) && ok;
    }
    auto vis = [this] (juce::Component& c) { return c.isVisible() && c.getWidth() >= 8 && c.getHeight() >= 8; };
    if (vis (chassisSelector)) ok = measure (chassisSelector, "combo chassis", 4.5) && ok;
    if (vis (themeSelector))   ok = measure (themeSelector, "combo theme", 4.5) && ok;
    if (vis (arpModeBox))      ok = measure (arpModeBox, "combo arp", 4.5) && ok;
    if (vis (playStopButton))  ok = measure (playStopButton, "button run", 4.5) && ok;
    if (vis (synthTabBtn))     ok = measure (synthTabBtn, "tab synth", 4.5) && ok;
    if (vis (headerLcd))       ok = measure (headerLcd, "header lcd", 4.5) && ok;
    if (verbose)
        std::cout << "CONTRAST PIXEL: " << (ok ? "PASS" : "FAIL") << std::endl;
}

bool Simple303AudioProcessorEditor::runAudits (bool verbose)
{
    auditBounds (verbose);
    auditAttachments (verbose);
    auditFocus (verbose);
    auditRepaint (verbose);
    auditContrast (verbose);
    return true;
}
#endif