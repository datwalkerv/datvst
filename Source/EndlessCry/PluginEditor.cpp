#include "PluginEditor.h"
#include "Wordmark.h"

using namespace ui;

void StyleTile::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const auto on = getToggleState();

    if (on || over || down)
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
    g.setFont (font (13.0f, "Medium"));
    g.drawText (getButtonText(), r.removeFromBottom (36.0f), juce::Justification::centred);

    const auto area = r.reduced (9.0f, 14.0f);
    const auto wildness = (float) (index + 1) / (float) cry::styles.size();
    juce::Path wave;
    for (int i = 0; i <= 120; ++i)
    {
        const auto x = (float) i / 120.0f;
        const auto y = x * wildness * std::sin (juce::MathConstants<float>::twoPi * x * (1.5f + (float) index * 0.75f));
        const juce::Point<float> pt { area.getX() + x * area.getWidth(), area.getCentreY() - y * area.getHeight() * 0.5f };
        i == 0 ? wave.startNewSubPath (pt) : wave.lineTo (pt);
    }
    if (on) g.setColour (accent);
    g.strokePath (wave, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved));
}

History::History (EndlessCryProcessor& p) : processor (p)
{
    setInterceptsMouseClicks (false, false);
    setTitle ("Waveform and intensity display");
    startTimerHz (30);
}

void History::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (bounds, 10.0f);

    const auto r = bounds.reduced (14.0f, 18.0f);
    g.setColour (raised);
    for (int i = 1; i < 4; ++i)
        g.fillRect (r.getX() + r.getWidth() * (float) i / 4.0f, r.getY(), 1.0f, r.getHeight());

    constexpr auto numBins = EndlessCryProcessor::numBins;
    const auto oldest = processor.newestBin.load (std::memory_order_relaxed) + 1;
    const auto binWidth = r.getWidth() / (float) numBins;
    juce::Path line;
    g.setColour (grey.withAlpha (0.45f));
    for (int i = 0; i < numBins; ++i)
    {
        const auto bin = (size_t) ((oldest + i) % numBins);
        const auto x = r.getX() + (float) i * binWidth;
        const auto height = juce::jmin (1.0f, processor.peaks[bin].load (std::memory_order_relaxed)) * r.getHeight();
        if (height > 0.5f)
            g.fillRect (x, r.getCentreY() - height * 0.5f, binWidth, height);

        const juce::Point<float> pt { x, r.getBottom() - processor.intensities[bin].load (std::memory_order_relaxed) * r.getHeight() };
        i == 0 ? line.startNewSubPath (pt) : line.lineTo (pt);
    }

    auto tide = line;
    tide.lineTo (r.getBottomRight());
    tide.lineTo (r.getBottomLeft());
    tide.closeSubPath();
    g.setColour (accent.withAlpha (0.07f));
    g.fillPath (tide);
    g.setColour (accent);
    g.strokePath (line, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));
}

EndlessCryEditor::EndlessCryEditor (EndlessCryProcessor& p)
    : AudioProcessorEditor (p), history (p),
      intensityAttachment (p.params, "intensity", intensity),
      styleAttachment (*p.params.getParameter ("style"), [this] (float v)
      {
          for (int i = 0; i < tiles.size(); ++i)
              tiles[i]->setToggleState (i == juce::roundToInt (v), juce::dontSendNotification);
      })
{
    logo.restoreFromString (wordmark);
    logo.scaleToFit (28.0f, 24.0f, 280.0f, 16.0f, true);
    logo.applyTransform (juce::AffineTransform::translation (28.0f - logo.getBounds().getX(), 0.0f));
    addAndMakeVisible (history);

    intensity.setLookAndFeel (&look);
    intensity.setTitle ("Intensity");
    intensity.setTextValueSuffix ("%");
    intensity.setWantsKeyboardFocus (true);
    intensity.setMouseClickGrabsKeyboardFocus (false);
    intensity.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (intensity);

    for (int i = 0; i < (int) cry::styles.size(); ++i)
    {
        auto* b = tiles.add (new StyleTile (i));
        b->setTitle ("Style " + b->getButtonText());
        b->setToggleable (true);
        b->onClick = [this, i] { styleAttachment.setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    styleAttachment.sendInitialUpdate();
    setSize (720, 440);
}

EndlessCryEditor::~EndlessCryEditor() { intensity.setLookAndFeel (nullptr); }

void EndlessCryEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (ink);
    g.fillPath (logo);
    g.setColour (grey);
    g.setFont (font (13.0f));
    g.drawText ("by datwalkerv", 492, 22, 200, 20, juce::Justification::centredRight);
}

void EndlessCryEditor::resized()
{
    history.setBounds (28, 60, 664, 188);
    intensity.setBounds (24, 264, 152, 152);
    for (int i = 0; i < tiles.size(); ++i)
        tiles[i]->setBounds (202 + i * 70, 280, 70, 120);
}
