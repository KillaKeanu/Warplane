#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "WarmLookAndFeel.h"

// A labelled rotary knob attached to a parameter.
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& labelText);
    void resized() override;

private:
    juce::Slider slider;
    juce::Label label;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

// A labelled drop-down attached to a choice parameter.
class Choice : public juce::Component
{
public:
    Choice (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& labelText);
    void resized() override;

private:
    juce::ComboBox box;
    juce::Label label;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment attachment;
};

// A titled panel that lays its controls out in a single row.
class Section : public juce::Component
{
public:
    explicit Section (const juce::String& t) : title (t) {}
    void add (std::unique_ptr<juce::Component> c)
    {
        weights.push_back (dynamic_cast<Choice*> (c.get()) != nullptr ? 1.5f : 1.0f);   // drop-downs get more room
        addAndMakeVisible (*c);
        items.push_back (std::move (c));
    }
    void paint (juce::Graphics&) override;
    void resized() override;
    float getTotalWeight() const { float t = 0; for (auto w : weights) t += w; return t; }

private:
    juce::String title;
    std::vector<std::unique_ptr<juce::Component>> items;
    std::vector<float> weights;
};

class WarmlineEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WarmlineEditor (WarmlineProcessor&);
    ~WarmlineEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshPresetBox();
    Section& makeSection (const juce::String& title);

    WarmlineProcessor& synth;
    WarmLookAndFeel lnf;

    std::vector<std::unique_ptr<Section>> sections;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "Save" }, loadButton { "Load" };
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;
    int shownProgram = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WarmlineEditor)
};
