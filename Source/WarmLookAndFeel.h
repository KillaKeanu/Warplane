#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace WarmColours
{
    inline const juce::Colour background { 0xff1c1714 };
    inline const juce::Colour panel      { 0xff2a221d };
    inline const juce::Colour panelEdge  { 0xff3d322a };
    inline const juce::Colour accent     { 0xffe8933a };   // amber
    inline const juce::Colour accentDim  { 0xff7a4d22 };
    inline const juce::Colour text       { 0xfff1e4d3 };
    inline const juce::Colour textDim    { 0xffa89580 };
    inline const juce::Colour knobBody   { 0xff3a302a };
}

class WarmLookAndFeel : public juce::LookAndFeel_V4
{
public:
    WarmLookAndFeel()
    {
        using namespace WarmColours;
        setColour (juce::ResizableWindow::backgroundColourId, background);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, text);
        setColour (juce::ComboBox::backgroundColourId, knobBody);
        setColour (juce::ComboBox::outlineColourId, panelEdge);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::arrowColourId, accent);
        setColour (juce::PopupMenu::backgroundColourId, panel);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accentDim);
        setColour (juce::PopupMenu::highlightedTextColourId, text);
        setColour (juce::TextButton::buttonColourId, knobBody);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, accent);
        setColour (juce::TooltipWindow::backgroundColourId, panel);
        setColour (juce::TooltipWindow::textColourId, text);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace WarmColours;
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float lineW = juce::jmax (2.5f, radius * 0.14f);
        const float arcR = radius - lineW * 0.5f;
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        // track
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (panelEdge);
        g.strokePath (track, { lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });

        // value arc (bipolar params start from the top)
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
        const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
        if (slider.isEnabled())
        {
            juce::Path value;
            value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                                 juce::jmin (from, angle), juce::jmax (from, angle), true);
            g.setColour (accent);
            g.strokePath (value, { lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
        }

        // knob body
        const float bodyR = arcR - lineW * 1.2f;
        g.setGradientFill (juce::ColourGradient (knobBody.brighter (0.25f), centre.x, centre.y - bodyR,
                                                 knobBody.darker (0.4f), centre.x, centre.y + bodyR, false));
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        // pointer
        juce::Path pointer;
        pointer.addRoundedRectangle (-1.5f, -bodyR, 3.0f, bodyR * 0.55f, 1.5f);
        g.setColour (text);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override       { return juce::Font (juce::FontOptions (13.0f)); }
    juce::Font getPopupMenuFont() override                       { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::Font (juce::FontOptions (13.0f)); }
    juce::Font getLabelFont (juce::Label& l) override            { return l.getFont(); }
};
