#pragma once
#include "DSP.h"

// Block-rate snapshot of every parameter a voice needs.
struct VoiceParams
{
    int   osc1Wave = 0, osc2Wave = 0, subWave = 0, filterMode = 1;
    float osc1Ratio = 1.0f, osc2Ratio = 1.0f;       // includes semi, fine and detune spread
    float osc1PW = 0.5f, osc2PW = 0.5f;
    float osc1Level = 0.8f, osc2Level = 0.6f, subLevel = 0.3f, noiseLevel = 0.0f;
    float cutoff = 2000.0f, resonance = 0.2f, envAmt = 0.3f, keytrack = 0.5f;
    float fA = 0.005f, fD = 0.4f, fS = 0.3f, fR = 0.4f;
    float aA = 0.003f, aD = 0.6f, aS = 0.8f, aR = 0.3f;
    float lfoPitch = 0.0f, lfoCutoff = 0.0f, lfoAmp = 0.0f;
    float glideTime = 0.0f, velSens = 0.6f, drift = 0.3f;
    float pitchBendSemis = 0.0f;
};

class Voice
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        ampEnv.setSampleRate (sr);
        filterEnv.setSampleRate (sr);
        filter.reset();
        // each voice gets its own small, fixed "component tolerance"
        staticCutoffOffset = (random.nextFloat() * 2.0f - 1.0f) * 0.08f;   // octaves
        staticPitchOffset  = (random.nextFloat() * 2.0f - 1.0f) * 0.04f;   // semitones
        osc1.phase = random.nextDouble();
        osc2.phase = random.nextDouble();
    }

    // glideFrom < 0 means "jump straight to the note"
    void start (int midiNote, float vel, float glideFrom, bool retrigger, uint64_t stamp)
    {
        if (! ampEnv.isActive())
        {
            filter.reset();
            subPhaseReset();
        }

        note = midiNote;
        velocity = vel;
        targetPitch = (float) midiNote;
        currentPitch = glideFrom >= 0.0f ? glideFrom : targetPitch;

        if (retrigger || ! ampEnv.isActive())
        {
            ampEnv.noteOn();
            filterEnv.noteOn();
        }
        gate = true;
        age = stamp;
    }

    // Change pitch without retriggering envelopes (legato).
    void glideTo (int midiNote, float vel, bool glideEnabled)
    {
        note = midiNote;
        velocity = vel;
        targetPitch = (float) midiNote;
        if (! glideEnabled) currentPitch = targetPitch;
        gate = true;
    }

    void release()
    {
        gate = false;
        ampEnv.noteOff();
        filterEnv.noteOff();
    }

    void kill()
    {
        gate = false;
        ampEnv.reset();
        filterEnv.reset();
    }

    bool  isActive() const noexcept     { return ampEnv.isActive(); }
    bool  isGateOn() const noexcept     { return gate; }
    bool  isReleasing() const noexcept  { return ampEnv.isReleasing(); }
    float getLevel() const noexcept     { return ampEnv.getLevel(); }
    int   getNote() const noexcept      { return note; }
    float getCurrentPitch() const noexcept { return currentPitch; }
    uint64_t getAge() const noexcept    { return age; }

    bool sustained = false;   // held by sustain pedal after key release

    void render (float* out, const float* lfo, int numSamples, const VoiceParams& p)
    {
        if (! ampEnv.isActive()) return;

        ampEnv.setParameters (p.aA, p.aD, p.aS, p.aR);
        filterEnv.setParameters (p.fA, p.fD, p.fS, p.fR);

        const float glideCoef = p.glideTime > 0.0005f
                                  ? (float) std::exp (-1.0 / (p.glideTime * 0.25 * sampleRate))
                                  : 0.0f;
        const float velGain   = 1.0f - p.velSens * (1.0f - velocity);
        const float velFilt   = 1.0f - 0.5f * p.velSens * (1.0f - velocity);
        const float maxFreq   = (float) (sampleRate * 0.45);
        const double invSr    = 1.0 / sampleRate;

        // slow random-walk drift, updated per block
        driftTarget += ((random.nextFloat() * 2.0f - 1.0f) * 0.3f - driftTarget) * 0.02f;
        driftValue  += (driftTarget - driftValue) * 0.05f;
        const float driftSemis  = p.drift * (staticPitchOffset + driftValue * 0.12f);
        const float driftCutOct = p.drift * staticCutoffOffset;

        const float keyOct = p.keytrack * ((float) note - 60.0f) / 12.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            currentPitch = targetPitch + (currentPitch - targetPitch) * glideCoef;

            const float l = lfo[i];
            const float pitch = currentPitch + p.pitchBendSemis + l * p.lfoPitch + driftSemis;
            const double baseHz = 440.0 * std::exp2 ((pitch - 69.0) / 12.0);

            const double dt1   = std::min ((double) maxFreq, baseHz * p.osc1Ratio) * invSr;
            const double dt2   = std::min ((double) maxFreq, baseHz * p.osc2Ratio) * invSr;
            const double dtSub = baseHz * 0.5 * invSr;

            float mix = osc1.process (p.osc1Wave, dt1, p.osc1PW) * p.osc1Level
                      + osc2.process (p.osc2Wave, dt2, p.osc2PW) * p.osc2Level;

            // sub oscillator, one octave below the played note
            float sub;
            if (p.subWave == 0)
                sub = (float) std::sin (wl::twoPi * subPhase);
            else
            {
                sub = subPhase < 0.5 ? 1.0f : -1.0f;
                sub += wl::Oscillator::polyBlep (subPhase, dtSub);
                double t2 = subPhase - 0.5; if (t2 < 0.0) t2 += 1.0;
                sub -= wl::Oscillator::polyBlep (t2, dtSub);
            }
            subPhase += dtSub; if (subPhase >= 1.0) subPhase -= 1.0;

            mix += sub * p.subLevel;
            mix += (random.nextFloat() * 2.0f - 1.0f) * p.noiseLevel;
            mix *= 0.5f;

            const float fEnv = filterEnv.next();
            const float aEnv = ampEnv.next();

            const float octaves = p.envAmt * fEnv * 7.0f * velFilt
                                + keyOct
                                + l * p.lfoCutoff * 4.0f
                                + driftCutOct;
            const float fc = juce::jlimit (16.0f, maxFreq, p.cutoff * std::exp2 (octaves));
            const float g  = (float) std::tan (wl::pi * fc * invSr);

            const float filtered = p.filterMode == 0 ? filter.processSVF (mix, g, p.resonance)
                                                     : filter.processLadder (mix, g, p.resonance);

            const float trem = 1.0f - p.lfoAmp * 0.5f * (1.0f - l);
            out[i] += filtered * aEnv * velGain * trem;

            if (! ampEnv.isActive())
            {
                sustained = false;
                break;
            }
        }
    }

private:
    void subPhaseReset() { subPhase = osc1.phase * 0.5; }

    double sampleRate = 44100.0;
    wl::Oscillator osc1, osc2;
    double subPhase = 0.0;
    wl::Envelope ampEnv, filterEnv;
    wl::Filter filter;
    juce::Random random;

    int note = 60;
    float velocity = 1.0f;
    float currentPitch = 60.0f, targetPitch = 60.0f;
    bool gate = false;
    uint64_t age = 0;

    float staticCutoffOffset = 0.0f, staticPitchOffset = 0.0f;
    float driftTarget = 0.0f, driftValue = 0.0f;
};
