#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <utility>
#include <vector>

struct FactoryPreset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;   // parameter id -> real (denormalised) value
};

const std::vector<FactoryPreset>& getFactoryPresets();

// Resets every parameter to its default, then applies the preset's values.
void applyPreset (juce::AudioProcessorValueTreeState& state, const FactoryPreset& preset);
