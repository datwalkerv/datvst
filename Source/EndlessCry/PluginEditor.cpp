#include "PluginEditor.h"
#include "Wordmark.h"

using namespace ui;

static constexpr int numStyles = (int) cry::styles.size();

Face::Face (EndlessCryProcessor& p) : processor (p)
{
    setInterceptsMouseClicks (false, false);
    setTitle ("Face that cries harder as intensity rises");
    startTimerHz (30);
}

void Face::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const auto a = processor.params.getRawParameterValue ("intensity")->load() / 100.0f;
    const auto mix = [a] (float calm, float crying) { return calm + a * (crying - calm); };
    const auto rounded = [] (float width) { return juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };

    juce::Path frame;
    frame.addRoundedRectangle (r, 10.0f);
    g.reduceClipRegion (frame);
    g.fillAll (panel);

    const auto centre = r.getCentre().translated (0.0f, mix (0.0f, -34.0f));
    const auto at = [centre] (float x, float y) { return centre.translated (x, y); };
    const auto surface = r.getBottom() - a * r.getHeight() * 0.25f;

    g.setColour (raised);
    g.fillEllipse (juce::Rectangle<float> (224.0f, 224.0f).withCentre (centre));

    for (auto side : { -1.0f, 1.0f })
    {
        // Tears start as drops under the eyes and become streams that reach the pool.
        if (a > 0.0f)
        {
            const auto top = at (side * 55.0f, -16.0f);
            const auto width = mix (5.0f, 24.0f);
            const auto length = juce::jmin (surface + 10.0f - top.y, width + a * 420.0f);
            g.setColour (accent);
            g.fillRoundedRectangle (top.x - width * 0.5f, top.y, width, length, width * 0.5f);
        }

        g.setColour (ink);
        juce::Path eye, brow;
        eye.startNewSubPath (at (side * 24.0f, -18.0f));
        eye.quadraticTo (at (side * 46.0f, mix (-8.0f, -44.0f)), at (side * 68.0f, mix (-18.0f, -10.0f)));
        g.strokePath (eye, rounded (5.0f));
        brow.startNewSubPath (at (side * 24.0f, mix (-46.0f, -74.0f)));
        brow.quadraticTo (at (side * 48.0f, mix (-54.0f, -66.0f)), at (side * 72.0f, mix (-46.0f, -42.0f)));
        g.strokePath (brow, rounded (5.0f));
    }

    // A closed line that opens into a downturned wail.
    const auto half = mix (18.0f, 42.0f);
    juce::Path mouth;
    mouth.startNewSubPath (at (-half, mix (44.0f, 72.0f)));
    mouth.cubicTo (at (-half, mix (44.0f, 4.0f)), at (half, mix (44.0f, 4.0f)), at (half, mix (44.0f, 72.0f)));
    mouth.cubicTo (at (half * 0.7f, mix (44.0f, 88.0f)), at (-half * 0.7f, mix (44.0f, 88.0f)), at (-half, mix (44.0f, 72.0f)));
    mouth.closeSubPath();
    g.setColour (background);
    g.fillPath (mouth);
    g.setColour (ink);
    g.strokePath (mouth, rounded (5.0f));

    if (a > 0.0f)
    {
        const auto time = (float) std::fmod (juce::Time::getMillisecondCounterHiRes() / 1000.0, 1000.0 * juce::MathConstants<double>::twoPi);
        juce::Path pool;
        pool.startNewSubPath (r.getBottomLeft());
        for (auto x = r.getX(); x <= r.getRight() + 4.0f; x += 4.0f)
            pool.lineTo (x, surface + 4.0f * a * std::sin (x * 0.035f + 2.0f * time));
        pool.lineTo (r.getBottomRight());
        pool.closeSubPath();
        g.setColour (accent);
        g.fillPath (pool);
    }
}

EndlessCryEditor::EndlessCryEditor (EndlessCryProcessor& p)
    : AudioProcessorEditor (p), face (p),
      intensityAttachment (p.params, "intensity", intensity),
      styleAttachment (*p.params.getParameter ("style"), [this] (float v)
      {
          currentStyle = juce::roundToInt (v);
          name.setText (cry::styles[(size_t) currentStyle].name, juce::dontSendNotification);
          repaint();
      })
{
    logo.restoreFromString (wordmark);
    logo.scaleToFit (28.0f, 24.0f, 280.0f, 16.0f, true);
    logo.applyTransform (juce::AffineTransform::translation (28.0f - logo.getBounds().getX(), 0.0f));
    addAndMakeVisible (face);

    intensity.setLookAndFeel (&look);
    intensity.setTitle ("Intensity");
    intensity.setTextValueSuffix ("%");
    intensity.setWantsKeyboardFocus (true);
    intensity.setMouseClickGrabsKeyboardFocus (false);
    intensity.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (intensity);

    name.setFont (font (19.0f, "Medium"));
    name.setColour (juce::Label::textColourId, ink);
    name.setJustificationType (juce::Justification::centred);
    name.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (name);

    previous.setTitle ("Previous style");
    next.setTitle ("Next style");
    previous.onClick = [this] { changeStyle (-1); };
    next.onClick = [this] { changeStyle (1); };
    addAndMakeVisible (previous);
    addAndMakeVisible (next);

    styleAttachment.sendInitialUpdate();
    setSize (720, 440);
}

EndlessCryEditor::~EndlessCryEditor() { intensity.setLookAndFeel (nullptr); }

void EndlessCryEditor::changeStyle (int direction)
{
    styleAttachment.setValueAsCompleteGesture ((float) juce::negativeAwareModulo (currentStyle + direction, numStyles));
}

void EndlessCryEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (ink);
    g.fillPath (logo);
    g.setColour (grey);
    g.setFont (font (13.0f));
    g.drawText ("by datwalkerv", 492, 22, 200, 20, juce::Justification::centredRight);

    const auto plate = name.getBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (plate, 8.0f);
    g.setColour (raised);
    g.drawRoundedRectangle (plate.reduced (0.5f), 8.0f, 1.0f);

    // The level tag sits on the plate and moves right as the styles get harder.
    const auto room = plate.getWidth() - 16.0f - 72.0f;
    const juce::Rectangle<float> tag { plate.getX() + 8.0f + room * (float) currentStyle / (float) (numStyles - 1), plate.getY() - 21.0f, 72.0f, 21.0f };
    juce::Path shape;
    shape.addRoundedRectangle (tag.getX(), tag.getY(), tag.getWidth(), tag.getHeight(), 5.0f, 5.0f, true, true, false, false);
    g.setColour (accent);
    g.fillPath (shape);
    g.setColour (juce::Colours::white);
    g.setFont (font (12.0f, "Medium"));
    g.drawText (juce::String (cry::styles[(size_t) currentStyle].level).toUpperCase(), tag, juce::Justification::centred);
}

void EndlessCryEditor::resized()
{
    face.setBounds (372, 60, 320, 352);
    intensity.setBounds (74, 66, 224, 224);
    previous.setBounds (28, 370, 32, 32);
    next.setBounds (312, 370, 32, 32);
    name.setBounds (66, 360, 240, 52);
}
