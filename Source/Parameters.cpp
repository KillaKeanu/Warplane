#include "Parameters.h"

namespace
{
    using APF = juce::AudioParameterFloat;
    using APC = juce::AudioParameterChoice;
    using API = juce::AudioParameterInt;
    using Range = juce::NormalisableRange<float>;

    juce::ParameterID pid (const char* id) { return { id, 1 }; }

    Range skewed (float lo, float hi, float centre, float interval = 0.0f)
    {
        Range r (lo, hi, interval);
        r.setSkewForCentre (centre);
        return r;
    }

    juce::AudioParameterFloatAttributes withLabel (const juce::String& label, int decimals = 2)
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel (label)
            .withStringFromValueFunction ([decimals] (float v, int) { return juce::String (v, decimals); });
    }

    juce::AudioParameterFloatAttributes percent()
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)); })
            .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100.0f; });
    }

    juce::AudioParameterFloatAttributes seconds()
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel ("s")
            .withStringFromValueFunction ([] (float v, int)
            {
                return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms"
                                : juce::String (v, 2) + " s";
            });
    }

    juce::AudioParameterFloatAttributes hertz()
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int)
            {
                return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz"
                                    : juce::String (v, v < 10.0f ? 2 : 0) + " Hz";
            });
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace ParamIDs;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // ---- Oscillators
    layout.add (std::make_unique<APC> (pid (osc1Wave), "Osc 1 Wave", Choices::oscWaves, 0));
    layout.add (std::make_unique<API> (pid (osc1Semi), "Osc 1 Semi", -24, 24, 0));
    layout.add (std::make_unique<APF> (pid (osc1Fine), "Osc 1 Fine", Range (-100.0f, 100.0f), 0.0f, withLabel ("ct", 0)));
    layout.add (std::make_unique<APF> (pid (osc1PW),   "Osc 1 PW",   Range (0.05f, 0.95f), 0.5f, percent()));

    layout.add (std::make_unique<APC> (pid (osc2Wave), "Osc 2 Wave", Choices::oscWaves, 0));
    layout.add (std::make_unique<API> (pid (osc2Semi), "Osc 2 Semi", -24, 24, 0));
    layout.add (std::make_unique<APF> (pid (osc2Fine), "Osc 2 Fine", Range (-100.0f, 100.0f), 0.0f, withLabel ("ct", 0)));
    layout.add (std::make_unique<APF> (pid (osc2PW),   "Osc 2 PW",   Range (0.05f, 0.95f), 0.5f, percent()));

    layout.add (std::make_unique<APF> (pid (detune), "Detune", skewed (0.0f, 50.0f, 10.0f), 7.0f, withLabel ("ct", 1)));

    // ---- Mixer
    layout.add (std::make_unique<APF> (pid (osc1Level),  "Osc 1 Level", Range (0.0f, 1.0f), 0.8f, percent()));
    layout.add (std::make_unique<APF> (pid (osc2Level),  "Osc 2 Level", Range (0.0f, 1.0f), 0.6f, percent()));
    layout.add (std::make_unique<APC> (pid (subWave),    "Sub Wave", Choices::subWaves, 0));
    layout.add (std::make_unique<APF> (pid (subLevel),   "Sub Level",   Range (0.0f, 1.0f), 0.3f, percent()));
    layout.add (std::make_unique<APF> (pid (noiseLevel), "Noise Level", Range (0.0f, 1.0f), 0.0f, percent()));

    // ---- Filter
    layout.add (std::make_unique<APC> (pid (filterMode), "Filter Mode", Choices::filterModes, 1));
    layout.add (std::make_unique<APF> (pid (cutoff),     "Cutoff", skewed (20.0f, 20000.0f, 1000.0f), 2200.0f, hertz()));
    layout.add (std::make_unique<APF> (pid (resonance),  "Resonance", Range (0.0f, 1.0f), 0.25f, percent()));
    layout.add (std::make_unique<APF> (pid (filterEnvAmt), "Filter Env Amount", Range (-1.0f, 1.0f), 0.35f, percent()));
    layout.add (std::make_unique<APF> (pid (keytrack),   "Keytrack", Range (0.0f, 1.0f), 0.5f, percent()));

    // ---- Envelopes
    auto envTime = [] (float centre) { return skewed (0.001f, 10.0f, centre); };
    layout.add (std::make_unique<APF> (pid (fAttack),  "Filter Attack",  envTime (0.5f), 0.005f, seconds()));
    layout.add (std::make_unique<APF> (pid (fDecay),   "Filter Decay",   envTime (0.8f), 0.45f, seconds()));
    layout.add (std::make_unique<APF> (pid (fSustain), "Filter Sustain", Range (0.0f, 1.0f), 0.3f, percent()));
    layout.add (std::make_unique<APF> (pid (fRelease), "Filter Release", envTime (0.8f), 0.4f, seconds()));

    layout.add (std::make_unique<APF> (pid (aAttack),  "Amp Attack",  envTime (0.5f), 0.003f, seconds()));
    layout.add (std::make_unique<APF> (pid (aDecay),   "Amp Decay",   envTime (0.8f), 0.6f, seconds()));
    layout.add (std::make_unique<APF> (pid (aSustain), "Amp Sustain", Range (0.0f, 1.0f), 0.8f, percent()));
    layout.add (std::make_unique<APF> (pid (aRelease), "Amp Release", envTime (0.8f), 0.3f, seconds()));

    // ---- LFO
    layout.add (std::make_unique<APC> (pid (lfoShape),  "LFO Shape", Choices::lfoShapes, 0));
    layout.add (std::make_unique<APF> (pid (lfoRate),   "LFO Rate", skewed (0.05f, 20.0f, 3.0f), 4.0f, hertz()));
    layout.add (std::make_unique<APF> (pid (lfoPitch),  "LFO > Pitch",  skewed (0.0f, 12.0f, 1.0f), 0.0f, withLabel ("st", 2)));
    layout.add (std::make_unique<APF> (pid (lfoCutoff), "LFO > Cutoff", Range (0.0f, 1.0f), 0.0f, percent()));
    layout.add (std::make_unique<APF> (pid (lfoAmp),    "LFO > Amp",    Range (0.0f, 1.0f), 0.0f, percent()));

    // ---- Voice
    layout.add (std::make_unique<APC> (pid (voiceMode), "Voice Mode", Choices::voiceModes, 0));
    layout.add (std::make_unique<APF> (pid (glide),     "Glide", skewed (0.0f, 2.0f, 0.25f), 0.0f, seconds()));
    layout.add (std::make_unique<APF> (pid (velocity),  "Velocity Sens", Range (0.0f, 1.0f), 0.6f, percent()));
    layout.add (std::make_unique<APF> (pid (drift),     "Analog Drift",  Range (0.0f, 1.0f), 0.3f, percent()));
    layout.add (std::make_unique<API> (pid (bendRange), "Bend Range", 0, 12, 2));

    // ---- FX / master
    layout.add (std::make_unique<APF> (pid (drive),       "Drive", Range (0.0f, 1.0f), 0.2f, percent()));
    layout.add (std::make_unique<APF> (pid (chorusRate),  "Chorus Rate",  skewed (0.05f, 5.0f, 0.8f), 0.5f, hertz()));
    layout.add (std::make_unique<APF> (pid (chorusDepth), "Chorus Depth", Range (0.0f, 1.0f), 0.5f, percent()));
    layout.add (std::make_unique<APF> (pid (chorusMix),   "Chorus Mix",   Range (0.0f, 1.0f), 0.3f, percent()));
    layout.add (std::make_unique<APF> (pid (master),      "Master Volume", Range (-36.0f, 6.0f, 0.1f), -6.0f, withLabel ("dB", 1)));

    return layout;
}
