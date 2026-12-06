#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ParamIDs
{
    // Oscillators
    inline constexpr const char* osc1Wave  = "osc1Wave";
    inline constexpr const char* osc1Semi  = "osc1Semi";
    inline constexpr const char* osc1Fine  = "osc1Fine";
    inline constexpr const char* osc1PW    = "osc1PW";
    inline constexpr const char* osc2Wave  = "osc2Wave";
    inline constexpr const char* osc2Semi  = "osc2Semi";
    inline constexpr const char* osc2Fine  = "osc2Fine";
    inline constexpr const char* osc2PW    = "osc2PW";
    inline constexpr const char* detune    = "detune";

    // Mixer
    inline constexpr const char* osc1Level  = "osc1Level";
    inline constexpr const char* osc2Level  = "osc2Level";
    inline constexpr const char* subWave    = "subWave";
    inline constexpr const char* subLevel   = "subLevel";
    inline constexpr const char* noiseLevel = "noiseLevel";

    // Filter
    inline constexpr const char* filterMode   = "filterMode";
    inline constexpr const char* cutoff       = "cutoff";
    inline constexpr const char* resonance    = "resonance";
    inline constexpr const char* filterEnvAmt = "filterEnvAmt";
    inline constexpr const char* keytrack     = "keytrack";

    // Envelopes
    inline constexpr const char* fAttack  = "fAttack";
    inline constexpr const char* fDecay   = "fDecay";
    inline constexpr const char* fSustain = "fSustain";
    inline constexpr const char* fRelease = "fRelease";
    inline constexpr const char* aAttack  = "aAttack";
    inline constexpr const char* aDecay   = "aDecay";
    inline constexpr const char* aSustain = "aSustain";
    inline constexpr const char* aRelease = "aRelease";

    // LFO
    inline constexpr const char* lfoShape  = "lfoShape";
    inline constexpr const char* lfoRate   = "lfoRate";
    inline constexpr const char* lfoPitch  = "lfoPitch";
    inline constexpr const char* lfoCutoff = "lfoCutoff";
    inline constexpr const char* lfoAmp    = "lfoAmp";

    // Voice
    inline constexpr const char* voiceMode = "voiceMode";
    inline constexpr const char* glide     = "glide";
    inline constexpr const char* velocity  = "velocity";
    inline constexpr const char* drift     = "drift";
    inline constexpr const char* bendRange = "bendRange";

    // FX / master
    inline constexpr const char* drive       = "drive";
    inline constexpr const char* chorusRate  = "chorusRate";
    inline constexpr const char* chorusDepth = "chorusDepth";
    inline constexpr const char* chorusMix   = "chorusMix";
    inline constexpr const char* master      = "master";
}

namespace Choices
{
    inline const juce::StringArray oscWaves  { "Saw", "Square", "Triangle", "Sine" };
    inline const juce::StringArray subWaves  { "Sine", "Square" };
    inline const juce::StringArray filterModes { "12 dB", "24 dB" };
    inline const juce::StringArray lfoShapes { "Sine", "Triangle", "Saw", "Square", "S&H" };
    inline const juce::StringArray voiceModes { "Poly", "Mono", "Legato" };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
