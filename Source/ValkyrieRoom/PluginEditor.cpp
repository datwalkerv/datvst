#include "PluginEditor.h"
#include "Wordmark.h"

using namespace ui;

static const juce::Rectangle<int> knobPanel { 360, 98, 332, 246 }, modePlate { 66, 360, 226, 52 }, presetPlate { 398, 360, 256, 52 };

void RoomLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                 juce::Slider::SliderStyle, juce::Slider& s)
{
    const auto track = juce::Rectangle<int> (x, y, w, h).toFloat().expanded (0.0f, 2.0f).withSizeKeepingCentre (38.0f, (float) h + 4.0f);
    juce::Path shape;
    shape.addRoundedRectangle (track, 6.0f);
    g.setColour (raised);
    g.fillPath (shape);
    {
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (shape);
        g.setColour (accent.withMultipliedBrightness (0.8f));
        g.fillRect (track.withTop (pos));
        g.setColour (ink);
        g.fillRect (track.withTop (pos - 1.5f).withHeight (3.0f));
    }
    if (s.hasKeyboardFocus (false))
    {
        g.setColour (ink);
        g.drawRoundedRectangle (track.expanded (3.0f, 0.0f).reduced (0.6f), 7.0f, 1.2f);
    }
}

void RoomLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                 float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto centre = area.getCentre();
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.5f;
    const auto circle = [centre] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre); };
    const auto angle = startAngle + pos * (endAngle - startAngle);
    const juce::PathStrokeType stroke (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (raised.brighter (0.1f));
    g.strokePath (track, stroke);
    if (pos > 0.0f)
    {
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (value, stroke);
    }

    const auto body = radius - 5.0f;
    g.setGradientFill ({ juce::Colour (0xff45454b), centre.x, centre.y - body, juce::Colour (0xff1d1d20), centre.x, centre.y + body, false });
    g.fillEllipse (circle (body));
    g.setColour (ink);
    g.drawLine ({ centre.getPointOnCircumference (body - 9.0f, angle), centre.getPointOnCircumference (body - 3.0f, angle) }, 2.2f);
    if (s.hasKeyboardFocus (false)) g.drawEllipse (circle (body), 1.2f);
}

juce::Label* RoomLook::createSliderTextBox (juce::Slider& s)
{
    auto* box = LookAndFeel_V4::createSliderTextBox (s);
    box->setFont (font (13.0f));
    box->setColour (juce::Label::textColourId, ink);
    box->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    box->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    box->setColour (juce::TextEditor::highlightColourId, accent);
    return box;
}

void TabButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat();
    const auto on = getToggleState();
    g.setColour (on ? accent : over || down ? raised : panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (on || over ? ink : grey);
    g.setFont (font (13.0f, "Medium"));
    g.drawText (getButtonText().toUpperCase(), r, juce::Justification::centred);
    if (hasKeyboardFocus (false)) g.drawRoundedRectangle (r.reduced (1.5f), 7.0f, 1.2f);
}

ValkyrieRoomEditor::ValkyrieRoomEditor (ValkyrieRoomProcessor& p)
    : AudioProcessorEditor (p), params (p.params),
      modeAttachment (*p.params.getParameter ("mode"), [this] (float v)
      {
          currentMode = juce::roundToInt (v);
          modeName.setText (room::modes[(size_t) currentMode].name, juce::dontSendNotification);
      })
{
    logo.restoreFromString (wordmark);
    logo.scaleToFit (28.0f, 24.0f, 330.0f, 16.0f, true);
    logo.applyTransform (juce::AffineTransform::translation (28.0f - logo.getBounds().getX(), 0.0f));

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto& info = room::knobs[i];
        auto& k = knobs[i];
        k.setSliderStyle (i < room::earlySize ? juce::Slider::LinearVertical : juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 18);
        k.setLookAndFeel (&look);
        k.setTitle (info.name);
        k.setTextValueSuffix (info.unit);
        k.setWantsKeyboardFocus (true);
        k.setMouseClickGrabsKeyboardFocus (false);
        addAndMakeVisible (k);
        attachments.add (new juce::AudioProcessorValueTreeState::SliderAttachment (p.params, info.id, k));
        k.setDoubleClickReturnValue (true, info.start);
    }

    for (auto* tab : { &early, &late })
    {
        tab->setTitle (tab->getButtonText() + " controls");
        tab->setToggleable (true);
        tab->onClick = [this, tab] { showPage (tab == &late); };
        addAndMakeVisible (tab);
    }

    for (auto* name : { &modeName, &presetName })
    {
        name->setFont (font (17.0f, "Medium"));
        name->setColour (juce::Label::textColourId, ink);
        name->setJustificationType (juce::Justification::centred);
        name->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (name);
    }

    previousMode.setTitle ("Previous mode");
    nextMode.setTitle ("Next mode");
    previousPreset.setTitle ("Previous preset");
    nextPreset.setTitle ("Next preset");
    previousMode.onClick = [this] { changeMode (-1); };
    nextMode.onClick = [this] { changeMode (1); };
    previousPreset.onClick = [this] { changePreset (-1); };
    nextPreset.onClick = [this] { changePreset (1); };
    for (auto* arrow : { &previousMode, &nextMode, &previousPreset, &nextPreset }) addAndMakeVisible (arrow);

    modeAttachment.sendInitialUpdate();
    findPreset();
    setSize (720, 440);
    showPage (true);
    startTimerHz (10);
}

ValkyrieRoomEditor::~ValkyrieRoomEditor()
{
    for (auto& k : knobs) k.setLookAndFeel (nullptr);
}

void ValkyrieRoomEditor::showPage (bool isLate)
{
    early.setToggleState (! isLate, juce::dontSendNotification);
    late.setToggleState (isLate, juce::dontSendNotification);
    for (size_t i = room::earlySize; i < knobs.size(); ++i) knobs[i].setVisible ((i >= room::lateSize) == isLate);
    repaint();
}

void ValkyrieRoomEditor::changeMode (int direction)
{
    modeAttachment.setValueAsCompleteGesture ((float) juce::negativeAwareModulo (currentMode + direction, (int) room::modes.size()));
    findPreset();
}

void ValkyrieRoomEditor::changePreset (int direction)
{
    const auto& preset = room::presets[(size_t) juce::negativeAwareModulo (lastPreset + direction, (int) room::presets.size())];
    const auto set = [this] (const char* id, float value)
    {
        auto* param = params.getParameter (id);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (value));
        param->endChangeGesture();
    };
    for (size_t i = 0; i < knobs.size(); ++i) set (room::knobs[i].id, preset.values[i]);
    set ("mode", (float) preset.mode);
    findPreset();
}

// The name follows the knobs, so it is right after automation, undo and loading a project too.
void ValkyrieRoomEditor::findPreset()
{
    const auto matches = [this] (const char* id, float value)
    {
        const auto* param = params.getParameter (id);
        return std::abs (param->getValue() - param->convertTo0to1 (value)) < 1.0e-4f;
    };
    juce::String text = "Custom";
    for (size_t p = 0; p < room::presets.size(); ++p)
    {
        const auto& preset = room::presets[p];
        auto same = matches ("mode", (float) preset.mode);
        for (size_t i = 0; same && i < knobs.size(); ++i) same = matches (room::knobs[i].id, preset.values[i]);
        if (! same) continue;
        lastPreset = (int) p;
        text = preset.name;
        break;
    }
    presetName.setText (text, juce::dontSendNotification);
}

void ValkyrieRoomEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (ink);
    g.fillPath (logo);
    g.setColour (grey);
    g.setFont (font (13.0f));
    g.drawText ("by datwalkerv", 492, 22, 200, 20, juce::Justification::centredRight);

    g.setColour (panel);
    g.fillRoundedRectangle (knobPanel.toFloat(), 10.0f);
    for (auto& plate : { modePlate, presetPlate })
    {
        g.setColour (panel);
        g.fillRoundedRectangle (plate.toFloat(), 8.0f);
        g.setColour (raised);
        g.drawRoundedRectangle (plate.toFloat().reduced (0.5f), 8.0f, 1.0f);
    }

    g.setColour (grey);
    g.setFont (font (11.0f));
    g.drawText ("Mode", modePlate.withHeight (22), juce::Justification::centred);
    g.drawText ("Preset", presetPlate.withHeight (22), juce::Justification::centred);

    g.setFont (font (12.0f, "Medium"));
    for (auto& k : knobs)
        if (k.isVisible())
            g.drawText (k.getTitle().replace ("Early ", "").replace ("Late ", ""),
                        k.getBounds().withHeight (16).translated (0, -18), juce::Justification::centred);
}

void ValkyrieRoomEditor::resized()
{
    for (int i = 0; i < room::earlySize; ++i) knobs[(size_t) i].setBounds (24 + i * 62, 78, 62, 266);
    const auto place = [this] (size_t knob, size_t cell)
    {
        knobs[knob].setBounds (knobPanel.getX() + 2 + (int) (cell % 4) * 82, knobPanel.getY() + 32 + (int) (cell / 4) * 118, 82, 76);
    };
    for (size_t i = room::earlySize; i < room::lateSize; ++i) place (i, i - room::earlySize);
    for (size_t i = room::lateSize; i < knobs.size(); ++i) place (i, i - room::lateSize);

    early.setBounds (360, 60, 163, 30);
    late.setBounds (529, 60, 163, 30);
    previousMode.setBounds (28, 370, 32, 32);
    nextMode.setBounds (298, 370, 32, 32);
    previousPreset.setBounds (360, 370, 32, 32);
    nextPreset.setBounds (660, 370, 32, 32);
    modeName.setBounds (modePlate.withTrimmedTop (18));
    presetName.setBounds (presetPlate.withTrimmedTop (18));
}
