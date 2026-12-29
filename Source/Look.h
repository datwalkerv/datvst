#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

// Colours, fonts and the percentage knob shared by the plugins.
namespace ui
{
inline const juce::Colour background { 0xff0b0b0c }, panel { 0xff121214 }, raised { 0xff1d1d20 },
                   grey { 0xff8c8c93 }, ink { 0xfff4f4f5 }, accent { 0xffe5193a };

inline juce::Font font (float height, const char* style = "Regular")
{
   #if JUCE_WINDOWS
    // Segoe UI has no Medium.
    return juce::Font (juce::FontOptions ("Segoe UI", juce::String (style) == "Medium" ? "Semibold" : style, height));
   #else
    return juce::Font (juce::FontOptions ("Helvetica Neue", style, height));
   #endif
}

struct KnobLook final : juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

inline void KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                     float startAngle, float endAngle, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto centre = area.getCentre();
    const auto radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const auto circle = [centre] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre); };
    const auto lit = [centre] (float r, juce::Colour top, juce::Colour bottom)
    {
        return juce::ColourGradient (top, centre.x - r * 0.35f, centre.y - r, bottom, centre.x + r * 0.35f, centre.y + r, false);
    };

    const auto angle = startAngle + pos * (endAngle - startAngle);
    const juce::PathStrokeType stroke (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (raised.brighter (0.05f));
    g.strokePath (track, stroke);
    if (pos > 0.0f)
    {
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (value, stroke);
    }

    const auto body = radius - 11.0f;
    juce::Path shape;
    shape.addEllipse (circle (body));
    juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 16, { 0, 7 }).drawForPath (g, shape);

    // Metal rim, a dark groove, then the cap: each lit from above.
    g.setGradientFill (lit (body, juce::Colour (0xff85858c), juce::Colour (0xff1a1a1d)));
    g.fillEllipse (circle (body));
    g.setGradientFill (lit (body, juce::Colour (0xff39393e), juce::Colour (0xff232327)));
    g.fillEllipse (circle (body - 1.2f));
    g.setColour (juce::Colour (0xff09090a));
    g.fillEllipse (circle (body - 7.0f));
    g.setGradientFill (lit (body, juce::Colour (0xff2f2f34), juce::Colour (0xff131315)));
    g.fillEllipse (circle (body - 8.2f));
    g.setGradientFill (lit (body, juce::Colours::white.withAlpha (0.22f), juce::Colours::transparentWhite));
    g.drawEllipse (circle (body - 8.8f), 1.0f);

    g.setColour (ink);
    g.drawLine ({ centre.getPointOnCircumference (body - 22.0f, angle), centre.getPointOnCircumference (body - 12.0f, angle) }, 2.6f);

    if (s.hasKeyboardFocus (false))
        g.drawEllipse (circle (body + 3.0f), 1.2f);

    g.setFont (font (27.0f, "Medium"));
    g.drawText (juce::String (juce::roundToInt (s.getValue())) + "%", circle (body).translated (0.0f, -5.0f), juce::Justification::centred);
    g.setColour (grey);
    g.setFont (font (12.0f));
    g.drawText (s.getTitle(), circle (body).translated (0.0f, 16.0f), juce::Justification::centred);
}

// A chevron: "<" or ">".
struct ArrowButton final : juce::Button
{
    explicit ArrowButton (const juce::String& text) : Button (text) { setMouseClickGrabsKeyboardFocus (false); }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        if (over || down)
        {
            g.setColour (raised.withMultipliedAlpha (down ? 1.0f : 0.6f));
            g.fillRoundedRectangle (r, 6.0f);
        }
        if (hasKeyboardFocus (false))
        {
            g.setColour (ink);
            g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.2f);
        }

        const auto tip = getButtonText() == "<" ? -3.0f : 3.0f;
        juce::Path chevron;
        chevron.startNewSubPath (r.getCentreX() - tip, r.getCentreY() - 6.0f);
        chevron.lineTo (r.getCentreX() + tip, r.getCentreY());
        chevron.lineTo (r.getCentreX() - tip, r.getCentreY() + 6.0f);
        g.setColour (over ? ink : grey);
        g.strokePath (chevron, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};
}
