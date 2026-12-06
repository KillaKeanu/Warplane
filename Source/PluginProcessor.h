#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include "Voice.h"

class WarmlineProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numVoices = 8;

    WarmlineProcessor();
    ~WarmlineProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Preset files (.wlpreset, XML) for sharing sounds between projects
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;   // lets the on-screen keyboard play the synth

private:
    struct HeldNote { int note; float velocity; };

    VoiceParams readParams();
    void handleMidi (const juce::MidiMessage& m, const VoiceParams& p);
    void noteOn (int note, float velocity, const VoiceParams& p);
    void noteOff (int note, const VoiceParams& p);
    void setSustain (bool down);
    void allNotesOff (bool hard);
    Voice& findVoiceToUse (int note);

    std::array<Voice, numVoices> voices;
    std::vector<HeldNote> heldNotes;          // mono/legato note stack
    int currentVoiceMode = 0;
    bool sustainDown = false;
    float lastPitch = -1.0f;                   // for glide in poly mode
    float pitchBendNorm = 0.0f;                // -1..1
    float modWheel = 0.0f;                     // 0..1, adds vibrato
    uint64_t voiceStamp = 0;

    wl::LFO lfo;
    wl::Drive drive;
    wl::Chorus chorus;
    juce::SmoothedValue<float> masterGain, driveAmt, chorusMixS;
    juce::AudioBuffer<float> monoBuffer, lfoBuffer;
    double sr = 44100.0;

    int currentProgram = 0;

    // cached raw parameter pointers (lock-free reads on the audio thread)
    struct ParamPtrs
    {
        std::atomic<float> *osc1Wave, *osc1Semi, *osc1Fine, *osc1PW, *osc2Wave, *osc2Semi, *osc2Fine, *osc2PW, *detune,
                           *osc1Level, *osc2Level, *subWave, *subLevel, *noiseLevel,
                           *filterMode, *cutoff, *resonance, *filterEnvAmt, *keytrack,
                           *fA, *fD, *fS, *fR, *aA, *aD, *aS, *aR,
                           *lfoShape, *lfoRate, *lfoPitch, *lfoCutoff, *lfoAmp,
                           *voiceMode, *glide, *velocity, *drift, *bendRange,
                           *drive, *chorusRate, *chorusDepth, *chorusMix, *master;
    } pp {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WarmlineProcessor)
};
