# Warmline — design notes

## Signal flow

```
            ┌─────────────── per voice (×8, or ×1 in Mono/Legato) ────────────────┐
 MIDI ──►   │ pitch (glide ► bend ► LFO·pitch ► drift)                              │
 note/vel   │    │                                                                  │
            │    ├► OSC 1 (saw/sq+PW/tri/sine, semi, fine, −detune/2) ─┐            │
            │    ├► OSC 2 (saw/sq+PW/tri/sine, semi, fine, +detune/2) ─┤            │
            │    ├► SUB  (−1 oct, sine/square) ────────────────────────┼► MIXER ►   │
            │    └  NOISE (white) ───────────────────────────────────┘     │       │
            │                                                            ▼       │
            │  FILTER  12 dB SVF | 24 dB ladder (tanh-saturated feedback)       │
            │    cutoff × 2^(envAmt·FiltEnv·7oct·vel + keytrack + LFO·4oct + drift)
            │                                                            ▼       │
            │  VCA  × AmpEnv × velocity × (LFO tremolo)                          │
            └────────────────────────────────────────────────────────────┬───────┘
                                                              sum (mono) ▼
                            DRIVE (asymmetric soft clip, tone roll-off, DC block)
                                                                         ▼
                            CHORUS (Juno-style, 2 anti-phase modulated delays) ► stereo
                                                                         ▼
                            MASTER VOLUME (smoothed dB) ► L/R out
```

* Oscillators are PolyBLEP band-limited (saw/pulse). The sub is phase-locked to the played note.
* Envelopes are exponential RC-style segments that restart from the current level, so they don't click.
* The ladder is a zero-delay-feedback (TPT) 4-pole with a `tanh` in the feedback loop. Resonance
  ~100% self-oscillates. Bass loss at high resonance is partly compensated.
* "Analog drift" gives each voice a fixed small pitch/cutoff offset plus a slow random pitch wander.
* The LFO is global (shared by all voices), free-running, and slightly smoothed to avoid clicks.
* Voice allocation (Poly): re-strike the same note > idle voice > quietest releasing voice > oldest voice.
* Mono/Legato use a last-note-priority key stack. Mono retriggers envelopes and always glides.
  Legato only glides between overlapping notes and doesn't retrigger.
* MIDI: note on/off (sample-accurate), pitch bend (±Bend Range), CC1 mod wheel (adds vibrato),
  CC64 sustain, all-notes-off/all-sound-off.

## Parameters

| Section | ID | Name | Range | Default |
|---|---|---|---|---|
| Osc 1 | osc1Wave | Wave | Saw / Square / Triangle / Sine | Saw |
| | osc1Semi | Semi | −24 … +24 st | 0 |
| | osc1Fine | Fine | −100 … +100 ct | 0 |
| | osc1PW | Pulse width | 5 … 95 % | 50 % |
| Osc 2 | osc2Wave / osc2Semi / osc2Fine / osc2PW | (same as Osc 1) | | Saw, 0, 0, 50 % |
| Mixer | detune | Detune (spread between osc 1 and 2) | 0 … 50 ct | 7 ct |
| | osc1Level | Osc 1 level | 0 … 100 % | 80 % |
| | osc2Level | Osc 2 level | 0 … 100 % | 60 % |
| | subWave | Sub wave | Sine / Square | Sine |
| | subLevel | Sub level | 0 … 100 % | 30 % |
| | noiseLevel | Noise level | 0 … 100 % | 0 % |
| Filter | filterMode | Mode | 12 dB (SVF) / 24 dB (ladder) | 24 dB |
| | cutoff | Cutoff | 20 Hz … 20 kHz (log) | 2.2 kHz |
| | resonance | Resonance | 0 … 100 % | 25 % |
| | filterEnvAmt | Env amount | −100 … +100 % (±7 oct) | +35 % |
| | keytrack | Keytrack | 0 … 100 % | 50 % |
| Filter env | fAttack / fDecay / fSustain / fRelease | ADSR | 1 ms … 10 s / 0 … 100 % | 5 ms, 450 ms, 30 %, 400 ms |
| Amp env | aAttack / aDecay / aSustain / aRelease | ADSR | 1 ms … 10 s / 0 … 100 % | 3 ms, 600 ms, 80 %, 300 ms |
| LFO | lfoShape | Shape | Sine / Triangle / Saw / Square / S&H | Sine |
| | lfoRate | Rate | 0.05 … 20 Hz | 4 Hz |
| | lfoPitch | > Pitch | 0 … 12 st | 0 |
| | lfoCutoff | > Cutoff | 0 … 100 % (±4 oct) | 0 |
| | lfoAmp | > Amp (tremolo) | 0 … 100 % | 0 |
| Voice | voiceMode | Mode | Poly (8) / Mono / Legato | Poly |
| | glide | Glide time | 0 … 2 s | 0 |
| | velocity | Velocity sensitivity (amp + filter env) | 0 … 100 % | 60 % |
| | drift | Analog drift | 0 … 100 % | 30 % |
| | bendRange | Pitch-bend range | 0 … 12 st | 2 |
| FX | drive | Drive | 0 … 100 % | 20 % |
| | chorusRate | Chorus rate | 0.05 … 5 Hz | 0.5 Hz |
| | chorusDepth | Chorus depth | 0 … 100 % | 50 % |
| | chorusMix | Chorus mix | 0 … 100 % | 30 % |
| Master | master | Volume | −36 … +6 dB | −6 dB |

## State and presets

* All parameters live in an `AudioProcessorValueTreeState`, so hosts can automate them.
* `getStateInformation` saves the whole tree plus the current program index as XML. The host
  stores it in the project.
* Factory presets are exposed as host "programs" and in the GUI drop-down. Selecting one resets
  all parameters to their defaults, then applies the preset's values.
* User presets are saved and loaded as `.wlpreset` XML files.

## Verification done

* Built on Linux (GCC 14, JUCE 8.0.15): VST3 + Standalone, no warnings in project code.
* `pluginval` strictness level 10 (including editor tests): passed.
* Offline render test: every preset at 44.1, 48 and 96 kHz gives finite, non-silent output below 0 dBFS
  that decays to silence. A full-resonance, full-drive torture test also passed, and state saves and
  restores correctly.
