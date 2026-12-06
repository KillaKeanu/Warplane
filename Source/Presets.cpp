#include "Presets.h"
#include "Parameters.h"

using namespace ParamIDs;

const std::vector<FactoryPreset>& getFactoryPresets()
{
    // Choice parameters use their index: oscWaves 0 Saw,1 Square,2 Tri,3 Sine | filterMode 0 12dB,1 24dB
    // voiceMode 0 Poly,1 Mono,2 Legato | lfoShape 0 Sine,1 Tri,2 Saw,3 Square,4 S&H | subWave 0 Sine,1 Square
    static const std::vector<FactoryPreset> presets
    {
        { "Init", {} },

        { "Warm Bass",
          { { osc1Wave, 0 }, { osc2Wave, 1 }, { osc2Semi, -12 }, { osc2PW, 0.42f }, { detune, 5.0f },
            { osc1Level, 0.85f }, { osc2Level, 0.5f }, { subWave, 0 }, { subLevel, 0.7f },
            { filterMode, 1 }, { cutoff, 420.0f }, { resonance, 0.22f }, { filterEnvAmt, 0.42f }, { keytrack, 0.3f },
            { fAttack, 0.002f }, { fDecay, 0.28f }, { fSustain, 0.15f }, { fRelease, 0.18f },
            { aAttack, 0.002f }, { aDecay, 0.5f }, { aSustain, 0.85f }, { aRelease, 0.12f },
            { voiceMode, 2 }, { glide, 0.06f }, { velocity, 0.5f }, { drift, 0.25f },
            { drive, 0.35f }, { chorusMix, 0.0f }, { master, -6.0f } } },

        { "Dusty Pad",
          { { osc1Wave, 0 }, { osc2Wave, 0 }, { osc2Fine, 6.0f }, { detune, 18.0f },
            { osc1Level, 0.7f }, { osc2Level, 0.7f }, { subLevel, 0.15f }, { noiseLevel, 0.06f },
            { filterMode, 0 }, { cutoff, 1500.0f }, { resonance, 0.15f }, { filterEnvAmt, 0.2f }, { keytrack, 0.4f },
            { fAttack, 1.2f }, { fDecay, 2.5f }, { fSustain, 0.5f }, { fRelease, 2.0f },
            { aAttack, 0.9f }, { aDecay, 1.5f }, { aSustain, 0.85f }, { aRelease, 2.2f },
            { lfoShape, 1 }, { lfoRate, 0.35f }, { lfoCutoff, 0.15f },
            { voiceMode, 0 }, { velocity, 0.3f }, { drift, 0.6f },
            { drive, 0.1f }, { chorusRate, 0.45f }, { chorusDepth, 0.7f }, { chorusMix, 0.6f }, { master, -8.0f } } },

        { "Soul Lead",
          { { osc1Wave, 1 }, { osc1PW, 0.35f }, { osc2Wave, 0 }, { osc2Semi, 12 }, { detune, 8.0f },
            { osc1Level, 0.8f }, { osc2Level, 0.35f }, { subLevel, 0.2f },
            { filterMode, 1 }, { cutoff, 1800.0f }, { resonance, 0.35f }, { filterEnvAmt, 0.3f }, { keytrack, 0.7f },
            { fAttack, 0.01f }, { fDecay, 0.6f }, { fSustain, 0.4f }, { fRelease, 0.3f },
            { aAttack, 0.01f }, { aDecay, 0.4f }, { aSustain, 0.9f }, { aRelease, 0.25f },
            { lfoShape, 0 }, { lfoRate, 5.2f }, { lfoPitch, 0.18f },
            { voiceMode, 2 }, { glide, 0.12f }, { velocity, 0.5f }, { drift, 0.3f },
            { drive, 0.3f }, { chorusMix, 0.2f }, { master, -7.0f } } },

        { "Lo-Fi Keys",
          { { osc1Wave, 2 }, { osc2Wave, 3 }, { osc2Semi, 12 }, { detune, 4.0f },
            { osc1Level, 0.8f }, { osc2Level, 0.35f }, { subLevel, 0.1f }, { noiseLevel, 0.03f },
            { filterMode, 0 }, { cutoff, 1100.0f }, { resonance, 0.1f }, { filterEnvAmt, 0.38f }, { keytrack, 0.6f },
            { fAttack, 0.001f }, { fDecay, 0.7f }, { fSustain, 0.1f }, { fRelease, 0.4f },
            { aAttack, 0.002f }, { aDecay, 1.6f }, { aSustain, 0.25f }, { aRelease, 0.45f },
            { lfoShape, 1 }, { lfoRate, 4.5f }, { lfoAmp, 0.12f },
            { voiceMode, 0 }, { velocity, 0.8f }, { drift, 0.7f },
            { drive, 0.25f }, { chorusRate, 0.7f }, { chorusDepth, 0.4f }, { chorusMix, 0.35f }, { master, -6.0f } } },

        { "Sub Boom",
          { { osc1Wave, 3 }, { osc2Wave, 2 }, { osc1Level, 0.9f }, { osc2Level, 0.15f }, { detune, 0.0f },
            { subWave, 0 }, { subLevel, 0.4f },
            { filterMode, 1 }, { cutoff, 300.0f }, { resonance, 0.0f }, { filterEnvAmt, 0.2f }, { keytrack, 1.0f },
            { fAttack, 0.001f }, { fDecay, 0.15f }, { fSustain, 0.0f }, { fRelease, 0.3f },
            { aAttack, 0.001f }, { aDecay, 2.5f }, { aSustain, 0.0f }, { aRelease, 0.4f },
            { voiceMode, 1 }, { glide, 0.05f }, { velocity, 0.4f }, { drift, 0.05f },
            { drive, 0.45f }, { chorusMix, 0.0f }, { master, -6.0f } } },
    };
    return presets;
}

void applyPreset (juce::AudioProcessorValueTreeState& state, const FactoryPreset& preset)
{
    for (auto* p : state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : preset.values)
        if (auto* rp = state.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}
