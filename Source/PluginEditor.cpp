#include "PluginEditor.h"
#include "Wordmark.h"

using namespace ui;

namespace
{
juce::Path curvePath (const ducker::Curve& c, juce::Rectangle<float> r, double shift = 0.0)
{
    juce::Path p;
    const auto steps = juce::jmax (2, (int) r.getWidth() * 2);
    for (int i = 0; i <= steps; ++i)
    {
        // Sampled just inside the cycle, so the right edge does not wrap round to the start.
        const auto phase = ducker::phaseAt ((i + 0.5) / (steps + 1) - shift, 1.0);
        const juce::Point<float> pt { r.getX() + r.getWidth() * (float) i / (float) steps,
                                      r.getBottom() - r.getHeight() * (float) ducker::evaluate (c, phase) };
        i == 0 ? p.startNewSubPath (pt) : p.lineTo (pt);
    }
    return p;
}
}

void FlatButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    const auto on = getToggleState();
    const auto isText = curve == nullptr && isToggleable();

    if (! isText && (on || over || down))
    {
        g.setColour (raised.withMultipliedAlpha (on || down ? 1.0f : 0.6f));
        g.fillRoundedRectangle (r, 6.0f);
    }
    if (hasKeyboardFocus (false))
    {
        g.setColour (ink);
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.2f);
    }

    g.setColour (on || over ? ink : grey);
    if (curve != nullptr)
    {
        if (on) g.setColour (accent);
        g.strokePath (curvePath (*curve, r.reduced (10.0f, 15.0f)), juce::PathStrokeType (1.6f, juce::PathStrokeType::curved));
    }
    else if (isText)
    {
        g.setFont (font (15.0f, "Medium"));
        g.drawText (getButtonText(), r, juce::Justification::centred);
        if (on)
        {
            g.setColour (accent);
            g.fillRect (r.withSizeKeepingCentre (22.0f, 2.0f).withY (r.getCentreY() + 11.0f));
        }
    }
    else
    {
        const auto tip = getButtonText() == "<" ? -3.0f : 3.0f;
        juce::Path chevron;
        chevron.startNewSubPath (r.getCentreX() - tip, r.getCentreY() - 6.0f);
        chevron.lineTo (r.getCentreX() + tip, r.getCentreY());
        chevron.lineTo (r.getCentreX() - tip, r.getCentreY() + 6.0f);
        g.strokePath (chevron, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

Display::Display (KickstopProcessor& p) : processor (p)
{
    setInterceptsMouseClicks (false, false);
    setTitle ("Waveform and curve display");
    startTimerHz (30);
}

void Display::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (bounds, 10.0f);

    const auto r = bounds.reduced (14.0f, 18.0f);
    g.setColour (raised);
    for (int i = 1; i < 4; ++i)
        g.fillRect (r.getX() + r.getWidth() * (float) i / 4.0f, r.getY(), 1.0f, r.getHeight());

    const auto& curve = ducker::curves[(size_t) juce::roundToInt (processor.params.getRawParameterValue ("curve")->load())];
    const auto depth = processor.params.getRawParameterValue ("mix")->load() / 100.0f;

    const auto shift = processor.params.getRawParameterValue ("shift")->load() / ducker::shiftSteps;

    // Mix scales the drawn curve too, so the line is the gain actually applied.
    auto line = curvePath (curve, r, shift);
    line.applyTransform (juce::AffineTransform::scale (1.0f, depth, 0.0f, r.getY()));

    auto tide = line;
    tide.lineTo (r.getBottomRight());
    tide.lineTo (r.getBottomLeft());
    tide.closeSubPath();
    g.setColour (accent.withAlpha (0.07f));
    g.fillPath (tide);

    g.setColour (grey.withAlpha (0.45f));
    const auto binWidth = r.getWidth() / (float) KickstopProcessor::numBins;
    for (int i = 0; i < KickstopProcessor::numBins; ++i)
    {
        const auto height = juce::jmin (1.0f, processor.peaks[(size_t) i].load (std::memory_order_relaxed)) * r.getHeight();
        if (height > 0.5f)
            g.fillRect (r.getX() + (float) i * binWidth, r.getCentreY() - height * 0.5f, binWidth, height);
    }

    g.setColour (accent);
    g.strokePath (line, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));

    if (const auto phase = processor.playhead.load (std::memory_order_relaxed); phase >= 0.0f)
    {
        g.setColour (ink.withAlpha (0.7f));
        g.fillRect (r.getX() + phase * r.getWidth(), r.getY(), 1.0f, r.getHeight());
    }
}

KickstopEditor::KickstopEditor (KickstopProcessor& p)
    : AudioProcessorEditor (p), display (p),
      mixAttachment (p.params, "mix", mix),
      lengthAttachment (*p.params.getParameter ("length"), [this] (float v)
      {
          for (int i = 0; i < lengths.size(); ++i)
              lengths[i]->setToggleState (i == juce::roundToInt (v), juce::dontSendNotification);
      }),
      curveAttachment (*p.params.getParameter ("curve"), [this] (float v)
      {
          currentCurve = juce::roundToInt (v);
          for (int i = 0; i < tiles.size(); ++i)
              tiles[i]->setToggleState (i == currentCurve, juce::dontSendNotification);
          repaint();
      }),
      shiftAttachment (*p.params.getParameter ("shift"), [this] (float v) { currentShift = juce::roundToInt (v); })
{
    logo.restoreFromString (wordmark);
    logo.scaleToFit (28.0f, 24.0f, 200.0f, 16.0f, true);
    logo.applyTransform (juce::AffineTransform::translation (28.0f - logo.getBounds().getX(), 0.0f));
    addAndMakeVisible (display);

    mix.setLookAndFeel (&look);
    mix.setTitle ("Mix");
    mix.setTextValueSuffix ("%");
    mix.setWantsKeyboardFocus (true);
    mix.setMouseClickGrabsKeyboardFocus (false);
    mix.setDoubleClickReturnValue (true, 100.0);
    addAndMakeVisible (mix);

    const juce::StringArray names { "1/8", "1/4", "1/2", "1/1" };
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = lengths.add (new FlatButton (names[i]));
        b->setTitle ("Length " + names[i]);
        b->setToggleable (true);
        b->onClick = [this, i] { lengthAttachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    for (int i = 0; i < (int) ducker::curves.size(); ++i)
    {
        const auto& c = ducker::curves[(size_t) i];
        auto* b = tiles.add (new FlatButton (c.name, &c));
        b->setTitle ("Curve " + juce::String (c.name));
        b->setToggleable (true);
        b->onClick = [this, i] { curveAttachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    previous.setTitle ("Move graph left");
    next.setTitle ("Move graph right");
    previous.onClick = [this] { moveGraph (-1); };
    next.onClick = [this] { moveGraph (1); };
    addAndMakeVisible (previous);
    addAndMakeVisible (next);

    lengthAttachment.sendInitialUpdate();
    curveAttachment.sendInitialUpdate();
    shiftAttachment.sendInitialUpdate();
    setSize (720, 440);
}

KickstopEditor::~KickstopEditor() { mix.setLookAndFeel (nullptr); }

void KickstopEditor::moveGraph (int direction)
{
    const auto step = juce::ModifierKeys::currentModifiers.isShiftDown() ? 1 : ducker::shiftSteps / 16;
    shiftAttachment.setValueAsCompleteGesture ((float) juce::negativeAwareModulo (currentShift + direction * step, ducker::shiftSteps));
}

void KickstopEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (ink);
    g.fillPath (logo);
    g.setColour (grey);
    g.setFont (font (13.0f));
    g.drawText ("by datwalkerv", 492, 22, 200, 20, juce::Justification::centredRight);
    g.setColour (ink);
    g.setFont (font (14.0f, "Medium"));
    g.drawText (ducker::curves[(size_t) currentCurve].name, 404, 260, 210, 32, juce::Justification::centredRight);
}

void KickstopEditor::resized()
{
    display.setBounds (28, 60, 664, 188);
    mix.setBounds (24, 264, 152, 152);
    for (int i = 0; i < lengths.size(); ++i)
        lengths[i]->setBounds (204 + i * 48, 260, 44, 32);
    previous.setBounds (624, 260, 32, 32);
    next.setBounds (660, 260, 32, 32);
    for (int i = 0; i < tiles.size(); ++i)
        tiles[i]->setBounds (204 + i / 2 * 61, 302 + i % 2 * 58, 61, 56); // curves run down, then across
}
