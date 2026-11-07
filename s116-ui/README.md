# S-116 UI Kit v1.1

Reusable JUCE UI kit extracted from Simple116. Skeuomorphic hardware-rack look: dark matte chassis, machined knobs, ledge buttons with LED strips, dropdowns, LED readouts and LCD displays. Four chassis themes (Graphite, JP-8000 Blue, Classic Silver, SH-101 Red), a user-selectable LED colour and an independent scope colour.

Read `docs/S116_DESIGN_SYSTEM.md` first (design tokens, component specs, and the playbook for applying the kit to a plugin). `examples/S116EditorLayout.example.inc` is a complete worked layout of a full synth.

## Files

- `include/S116Theme.h`: `S116::Theme` struct, `ThemeId` enum, four presets, `Theme::applyLed()`, shared metric constants (`kDesignW`, `kDesignH`, `kTickMargin`, `kGlyphMargin`, `kButtonFaceH`, `kBtnIns*`, `kSelectH`, `kReadoutH`, `buttonBoundsFromFace`).
- `include/SkinManager.h`: `S116::SkinManager` singleton (`get()`, `skin()`): chassis theme (`setTheme`, `cycleTheme`, `theme`, `themeId`), LED colour (`setLedColour`, `refreshLed`, `getLedBaseColour`), typefaces (`setTypefaces`, `ui`, `mono`), cached knob art (`getKnobBase`), `ChangeBroadcaster`. Also `S116::textWidth`.
- `include/SilverLookAndFeel.h`: `SilverLookAndFeel`: `applyTheme`, `drawRotarySlider`, `getSliderLayout`, `drawButtonBackground`, `drawButtonText`, `drawComboBox`, `getComboBoxFont`, `positionComboBoxText`, `createSliderTextBox`, `getPopupMenuFont`, `getIdealPopupMenuItemSize`, `drawLabel`.
- `include/S116Widgets.h`: `S116::SkinnedComponent`, `ChassisBackground`, `HeaderBar`, `SectionPanel`, `StyledText`, `LcdPlate`, `LcdText`, `EnvelopeLcd`, `StepBarsLcd`, `CrtScopeFrame`, `KnobCell`, `LabelledCombo`, `LedButton`, helpers `drawScrew`, `glowText`.
- `include/S116Layout.h`: `S116::layout` helpers: `placeKnob`, `placeButton`, `placeField`, `placeCaptionedCombo`, `distribute`, `DecorSet`, `knobSliderHeight`, `knobCellHeight`, `styleCaption`, `styleField`, `styleSub`.
- `fonts/`: `BarlowCondensed-Bold.ttf`, `ShareTechMono-Regular.ttf`, OFL license texts.
- `docs/S116_DESIGN_SYSTEM.md`: full design system and playbook.
- `examples/S116EditorLayout.example.inc`: the Simple116 layout (one function per panel) as a reference.

## Two ways to build a control (pick per plugin)

1. **Existing sliders (recommended when re-skinning a plugin):** keep your own `juce::Slider` with `TextBoxBelow` and a caption `juce::Label`, and position them with `S116::layout::placeKnob(...)`. The look-and-feel turns the slider text box into the LED readout plate.
2. **New code:** `S116::KnobCell` creates the slider, readout and caption itself and binds an APVTS parameter (`KnobCell`, `LabelledCombo`, `LedButton`).

## Property conventions

| Component | Property | Meaning |
|---|---|---|
| Slider | `body` (int) | knob body diameter (42/52/60/76) |
| Slider | `halo` (int) | 11 normal, 34 for glyph rows |
| Slider | `morph` (bool) | 5-stop waveform glyph ring |
| Slider | `readoutW`, `readoutH`, `bigReadout` | readout plate size (Aux 68x28) |
| Slider | `readoutRight` (bool) | readout to right of knob |
| Label | `style` ("caption"/"field"/"sub") | text style |
| Label | `captionSize` (float) | caption font height override (Aux 16) |
| Label | `readout` (bool), `big` (bool) | LED plate (auto on slider text boxes) |

Rotary sliders use `TextBoxBelow`.

## Options

- `S116_LCD_COMBO=1` (compile definition): draw dropdowns as the design's LCD plate with a red arrow. Default 0 draws the `juce::LookAndFeel_V4` combo box using the theme colours (the look shipped in Simple116).
- `S116_HAS_FONTS=1` is defined by the kit's CMake when the font files exist.

## Adding to a new plugin

CMake:
```cmake
add_subdirectory(path/to/s116-ui ${CMAKE_BINARY_DIR}/s116_ui)
target_link_libraries(MyPlugin PRIVATE s116_ui)
```
Re-run CMake configure after adding or moving the font files (they are detected at configure time).

Editor:
```cpp
#include "S116Theme.h"
#include "SkinManager.h"
#include "SilverLookAndFeel.h"
#include "S116Widgets.h"
#include "S116Layout.h"

SilverLookAndFeel laf;
// in constructor:
setLookAndFeel(&laf);
S116::skin().setTypefaces(
    juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize),
    juce::Typeface::createSystemTypefaceFor(BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize));
// destructor:
setLookAndFeel(nullptr);
```
(The BinaryData symbol names come from the file names with the hyphen removed.)

Wire three user settings to your plugin state: chassis theme (`skin().setTheme`), LED colour (`skin().setLedColour`), and your own scope colour if you have a scope. After any change call `laf.applyTheme(); editor.sendLookAndFeelChange();`.

## Changelog

- 1.1: documentation matched to the real code; opt-in LCD dropdown (`S116_LCD_COMBO`); `KnobCell::bindToChoice` uses the parameter's real choice count; removed stray `;` and stale header comments; added `examples/`.
- 1.0.1: cleanup (Simple116-specific alias and ORIG references removed).
- 1.0: initial extraction.

## Version

1.1
