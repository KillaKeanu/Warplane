#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <vector>

// Small, dependency-free DSP building blocks for Warmline.
namespace wl
{
    constexpr double twoPi = 6.283185307179586;
    constexpr double pi    = 3.141592653589793;

    inline float fastTanh (float x)
    {
        // Pade approximation, accurate enough for saturation, clamped outside +-3
        if (x < -3.0f) return -1.0f;
        if (x >  3.0f) return  1.0f;
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    //==========================================================================
    // Band-limited oscillator (PolyBLEP saw / pulse, naive triangle and sine)
    struct Oscillator
    {
        enum Wave { Saw = 0, Square, Triangle, Sine };

        double phase = 0.0; // 0..1

        static float polyBlep (double t, double dt) noexcept
        {
            if (t < dt)       { t /= dt;               return (float) (t + t - t * t - 1.0); }
            if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return (float) (t * t + t + t + 1.0); }
            return 0.0f;
        }

        float process (int wave, double dt, float pw) noexcept
        {
            float out = 0.0f;
            switch (wave)
            {
                case Saw:
                    out = (float) (2.0 * phase - 1.0) - polyBlep (phase, dt);
                    break;
                case Square:
                {
                    out = phase < pw ? 1.0f : -1.0f;
                    out += polyBlep (phase, dt);
                    double t2 = phase - pw;
                    if (t2 < 0.0) t2 += 1.0;
                    out -= polyBlep (t2, dt);
                    // keep DC centred for non-50% pulse widths
                    out -= (2.0f * pw - 1.0f);
                    break;
                }
                case Triangle:
                    out = (float) (4.0 * std::abs (phase - 0.5) - 1.0);
                    break;
                case Sine:
                default:
                    out = (float) std::sin (twoPi * phase);
                    break;
            }

            phase += dt;
            if (phase >= 1.0) phase -= 1.0;
            return out;
        }
    };

    //==========================================================================
    // Analog-style ADSR with exponential (RC-like) segments.
    struct Envelope
    {
        enum Stage { Idle, Attack, Decay, Sustain, Release };

        void setSampleRate (double sr) noexcept { sampleRate = sr; dirty = true; }

        void setParameters (float a, float d, float s, float r) noexcept
        {
            if (! juce::exactlyEqual (a, attack) || ! juce::exactlyEqual (d, decay)
                || ! juce::exactlyEqual (s, sustain) || ! juce::exactlyEqual (r, release))
            {
                attack = a; decay = d; sustain = s; release = r;
                dirty = true;
            }
        }

        void noteOn() noexcept  { stage = Attack; }            // restarts from current level: no clicks
        void noteOff() noexcept { if (stage != Idle) stage = Release; }
        void reset() noexcept   { stage = Idle; level = 0.0f; }
        bool isActive() const noexcept { return stage != Idle; }
        bool isReleasing() const noexcept { return stage == Release; }
        float getLevel() const noexcept { return level; }

        float next() noexcept
        {
            if (dirty) recalc();

            switch (stage)
            {
                case Idle: level = 0.0f; break;
                case Attack:
                    level = attackBase + level * attackCoef;
                    if (level >= 1.0f) { level = 1.0f; stage = Decay; }
                    break;
                case Decay:
                    level = decayBase + level * decayCoef;
                    if (level <= sustain) { level = sustain; stage = Sustain; }
                    break;
                case Sustain:
                    level += (sustain - level) * 0.002f; // follow sustain changes smoothly
                    break;
                case Release:
                    level = releaseBase + level * releaseCoef;
                    if (level <= 1.0e-5f) { level = 0.0f; stage = Idle; }
                    break;
            }
            return level;
        }

    private:
        static float coef (float seconds, double sr, float ratio)
        {
            const double samples = std::max (1.0, (double) seconds * sr);
            return (float) std::exp (-std::log ((1.0 + ratio) / ratio) / samples);
        }

        void recalc() noexcept
        {
            constexpr float attackRatio = 0.3f, drRatio = 0.0001f;
            attackCoef  = coef (attack, sampleRate, attackRatio);
            attackBase  = (1.0f + attackRatio) * (1.0f - attackCoef);
            decayCoef   = coef (decay, sampleRate, drRatio);
            decayBase   = (sustain - drRatio) * (1.0f - decayCoef);
            releaseCoef = coef (release, sampleRate, drRatio);
            releaseBase = -drRatio * (1.0f - releaseCoef);
            dirty = false;
        }

        double sampleRate = 44100.0;
        float attack = 0.01f, decay = 0.1f, sustain = 1.0f, release = 0.1f;
        float attackCoef = 0, attackBase = 0, decayCoef = 0, decayBase = 0, releaseCoef = 0, releaseBase = 0;
        bool dirty = true;
        Stage stage = Idle;
        float level = 0.0f;
    };

    //==========================================================================
    // 12 dB/oct state-variable (TPT / Simper) and 24 dB/oct ladder (TPT, zero-delay feedback)
    struct Filter
    {
        void reset() noexcept { ic1 = ic2 = 0.0f; s[0] = s[1] = s[2] = s[3] = 0.0f; }

        float processSVF (float x, float g, float res) noexcept
        {
            const float k  = 2.0f - 1.96f * res;               // damping
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;
            x = fastTanh (x * 0.9f) / 0.9f;                   // gentle input saturation
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return v2;
        }

        float processLadder (float x, float g, float res) noexcept
        {
            const float k  = res * 3.95f;                      // self-oscillates near the top
            const float G  = g / (1.0f + g);
            const float b1 = s[0] / (1.0f + g), b2 = s[1] / (1.0f + g),
                        b3 = s[2] / (1.0f + g), b4 = s[3] / (1.0f + g);
            const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
            const float S  = G3 * b1 + G2 * b2 + G * b3 + b4;

            x *= (1.0f + 0.6f * k);                            // passband gain compensation
            const float y4est = (G4 * x + S) / (1.0f + k * G4);
            float u = fastTanh (x - k * y4est);                // saturating feedback path

            float y = 0.0f;
            for (int i = 0; i < 4; ++i)
            {
                const float v = (u - s[i]) * G;
                y = v + s[i];
                s[i] = y + v;
                u = y;
            }
            return y;
        }

        float ic1 = 0, ic2 = 0;
        float s[4] {};
    };

    //==========================================================================
    struct LFO
    {
        enum Shape { Sine = 0, Triangle, Saw, Square, SampleHold };

        void reset() noexcept { phase = 0.0; held = 0.0f; }

        float next (int shape, double inc) noexcept
        {
            float out = 0.0f;
            switch (shape)
            {
                case Sine:      out = (float) std::sin (twoPi * phase); break;
                case Triangle:  out = (float) (1.0 - 4.0 * std::abs (phase - 0.5)); break;
                case Saw:       out = (float) (1.0 - 2.0 * phase); break;
                case Square:    out = phase < 0.5 ? 1.0f : -1.0f; break;
                case SampleHold:
                default:        out = held; break;
            }

            phase += inc;
            if (phase >= 1.0)
            {
                phase -= 1.0;
                held = random.nextFloat() * 2.0f - 1.0f;
            }
            // light smoothing avoids clicks on square / S&H
            smoothed += (out - smoothed) * 0.05f;
            return smoothed;
        }

        double phase = 0.0;
        float held = 0.0f, smoothed = 0.0f;
        juce::Random random;
    };

    //==========================================================================
    // Asymmetric tube-ish soft clipper with tone rolloff and DC blocker.
    struct Drive
    {
        void prepare (double sr) { sampleRate = sr; reset(); }
        void reset() { lp = 0.0f; dcX = dcY = 0.0f; }

        float process (float x, float amount) noexcept
        {
            if (amount <= 0.0001f) return x;
            const float gain = 1.0f + amount * 11.0f;
            const float bias = 0.2f * amount;
            const float y = (fastTanh (gain * x + bias) - fastTanh (bias)) / fastTanh (gain) ;
            const float wet = y * (1.0f - 0.35f * amount);   // rough loudness compensation

            // tone: roll off fizz as drive rises
            const float fc = 16000.0f - 9000.0f * amount;
            const float a = (float) std::exp (-twoPi * fc / sampleRate);
            lp = wet + (lp - wet) * a;

            // DC blocker
            const float out = lp - dcX + 0.995f * dcY;
            dcX = lp; dcY = out;
            return out;
        }

        double sampleRate = 44100.0;
        float lp = 0.0f, dcX = 0.0f, dcY = 0.0f;
    };

    //==========================================================================
    // Juno-style stereo chorus: one modulated delay per side, LFOs in anti-phase.
    struct Chorus
    {
        void prepare (double sr)
        {
            sampleRate = sr;
            size = (int) std::ceil (sr * 0.05) + 4;
            buffer.assign ((size_t) size, 0.0f);
            reset();
        }

        void reset()
        {
            std::fill (buffer.begin(), buffer.end(), 0.0f);
            writePos = 0; phase = 0.0;
        }

        void process (float in, float rateHz, float depth, float mix, float& outL, float& outR) noexcept
        {
            buffer[(size_t) writePos] = in;

            const double lfo = std::sin (twoPi * phase);
            phase += rateHz / sampleRate;
            if (phase >= 1.0) phase -= 1.0;

            const double baseMs = 7.0, modMs = 0.3 + 4.7 * depth;
            const float wetL = read ((baseMs + modMs * lfo) * 0.001 * sampleRate);
            const float wetR = read ((baseMs - modMs * lfo) * 0.001 * sampleRate);

            if (++writePos >= size) writePos = 0;

            const float dryGain = 1.0f - 0.5f * mix;
            const float wetGain = 0.5f * mix * 1.2f;
            outL = in * dryGain + wetL * wetGain;
            outR = in * dryGain + wetR * wetGain;
        }

    private:
        float read (double delaySamples) const noexcept
        {
            double rp = (double) writePos - delaySamples;
            while (rp < 0.0) rp += size;
            const int i0 = (int) rp;
            const int i1 = (i0 + 1) % size;
            const float frac = (float) (rp - i0);
            return buffer[(size_t) i0] + frac * (buffer[(size_t) i1] - buffer[(size_t) i0]);
        }

        double sampleRate = 44100.0, phase = 0.0;
        std::vector<float> buffer;
        int size = 0, writePos = 0;
    };
}
