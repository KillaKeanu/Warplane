#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

WarmlineProcessor::WarmlineProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "WarmlineState", createParameterLayout())
{
    using namespace ParamIDs;
    auto g = [this] (const char* id)
    {
        auto* ptr = apvts.getRawParameterValue (id);
        jassert (ptr != nullptr);
        return ptr;
    };

    pp.osc1Wave = g (osc1Wave); pp.osc1Semi = g (osc1Semi); pp.osc1Fine = g (osc1Fine); pp.osc1PW = g (osc1PW);
    pp.osc2Wave = g (osc2Wave); pp.osc2Semi = g (osc2Semi); pp.osc2Fine = g (osc2Fine); pp.osc2PW = g (osc2PW);
    pp.detune = g (detune);
    pp.osc1Level = g (osc1Level); pp.osc2Level = g (osc2Level); pp.subWave = g (subWave);
    pp.subLevel = g (subLevel); pp.noiseLevel = g (noiseLevel);
    pp.filterMode = g (filterMode); pp.cutoff = g (cutoff); pp.resonance = g (resonance);
    pp.filterEnvAmt = g (filterEnvAmt); pp.keytrack = g (keytrack);
    pp.fA = g (fAttack); pp.fD = g (fDecay); pp.fS = g (fSustain); pp.fR = g (fRelease);
    pp.aA = g (aAttack); pp.aD = g (aDecay); pp.aS = g (aSustain); pp.aR = g (aRelease);
    pp.lfoShape = g (lfoShape); pp.lfoRate = g (lfoRate); pp.lfoPitch = g (lfoPitch);
    pp.lfoCutoff = g (lfoCutoff); pp.lfoAmp = g (lfoAmp);
    pp.voiceMode = g (voiceMode); pp.glide = g (glide); pp.velocity = g (velocity);
    pp.drift = g (drift); pp.bendRange = g (bendRange);
    pp.drive = g (ParamIDs::drive); pp.chorusRate = g (chorusRate); pp.chorusDepth = g (chorusDepth);
    pp.chorusMix = g (chorusMix); pp.master = g (master);

    heldNotes.reserve (128);
}

bool WarmlineProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void WarmlineProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (auto& v : voices) { v.prepare (sampleRate); v.kill(); }
    heldNotes.clear();
    lfo.reset();
    drive.prepare (sampleRate);
    chorus.prepare (sampleRate);

    const int n = juce::jmax (1, samplesPerBlock);
    monoBuffer.setSize (1, n);
    lfoBuffer.setSize (1, n);

    masterGain.reset (sampleRate, 0.03);
    driveAmt.reset (sampleRate, 0.03);
    chorusMixS.reset (sampleRate, 0.03);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pp.master->load()));
    driveAmt.setCurrentAndTargetValue (pp.drive->load());
    chorusMixS.setCurrentAndTargetValue (pp.chorusMix->load());
}

VoiceParams WarmlineProcessor::readParams()
{
    VoiceParams p;
    p.osc1Wave   = (int) pp.osc1Wave->load();
    p.osc2Wave   = (int) pp.osc2Wave->load();
    p.subWave    = (int) pp.subWave->load();
    p.filterMode = (int) pp.filterMode->load();

    const float spread = pp.detune->load() * 0.5f;     // cents, split between the two oscillators
    p.osc1Ratio = std::exp2 ((pp.osc1Semi->load() + (pp.osc1Fine->load() - spread) / 100.0f) / 12.0f);
    p.osc2Ratio = std::exp2 ((pp.osc2Semi->load() + (pp.osc2Fine->load() + spread) / 100.0f) / 12.0f);
    p.osc1PW = pp.osc1PW->load();
    p.osc2PW = pp.osc2PW->load();

    p.osc1Level  = pp.osc1Level->load();
    p.osc2Level  = pp.osc2Level->load();
    p.subLevel   = pp.subLevel->load();
    p.noiseLevel = pp.noiseLevel->load();

    p.cutoff    = pp.cutoff->load();
    p.resonance = pp.resonance->load();
    p.envAmt    = pp.filterEnvAmt->load();
    p.keytrack  = pp.keytrack->load();

    p.fA = pp.fA->load(); p.fD = pp.fD->load(); p.fS = pp.fS->load(); p.fR = pp.fR->load();
    p.aA = pp.aA->load(); p.aD = pp.aD->load(); p.aS = pp.aS->load(); p.aR = pp.aR->load();

    p.lfoPitch  = pp.lfoPitch->load() + modWheel * 0.5f;   // mod wheel adds up to half a semitone of vibrato
    p.lfoCutoff = pp.lfoCutoff->load();
    p.lfoAmp    = pp.lfoAmp->load();

    p.glideTime = pp.glide->load();
    p.velSens   = pp.velocity->load();
    p.drift     = pp.drift->load();
    p.pitchBendSemis = pitchBendNorm * pp.bendRange->load();
    return p;
}

//==============================================================================
Voice& WarmlineProcessor::findVoiceToUse (int note)
{
    // 1. same note already sounding (re-strike)
    for (auto& v : voices)
        if (v.isActive() && v.getNote() == note && ! v.isGateOn())
            return v;
    // 2. idle voice
    for (auto& v : voices)
        if (! v.isActive())
            return v;
    // 3. quietest releasing voice
    Voice* best = nullptr;
    for (auto& v : voices)
        if (! v.isGateOn() && ! v.sustained && (best == nullptr || v.getLevel() < best->getLevel()))
            best = &v;
    if (best != nullptr) return *best;
    // 4. oldest voice
    best = &voices[0];
    for (auto& v : voices)
        if (v.getAge() < best->getAge())
            best = &v;
    return *best;
}

void WarmlineProcessor::noteOn (int note, float velocity, const VoiceParams& p)
{
    const bool glideOn = p.glideTime > 0.0005f;

    if (currentVoiceMode == 0) // Poly
    {
        auto& v = findVoiceToUse (note);
        v.sustained = false;
        v.start (note, velocity, (glideOn && lastPitch >= 0.0f) ? lastPitch : -1.0f, true, ++voiceStamp);
        lastPitch = (float) note;
        return;
    }

    // Mono / Legato: single voice with last-note priority
    const bool wasHeld = ! heldNotes.empty();
    heldNotes.erase (std::remove_if (heldNotes.begin(), heldNotes.end(),
                                     [note] (const HeldNote& h) { return h.note == note; }),
                     heldNotes.end());
    heldNotes.push_back ({ note, velocity });

    auto& v = voices[0];
    v.sustained = false;
    const bool legato = currentVoiceMode == 2;

    if (legato && wasHeld && v.isActive())
        v.glideTo (note, velocity, glideOn);           // no retrigger, glide between overlapping notes
    else
    {
        const bool glideNow = glideOn && v.isActive() && (currentVoiceMode == 1 || wasHeld);
        v.start (note, velocity, glideNow ? v.getCurrentPitch() : -1.0f, true, ++voiceStamp);
    }
    lastPitch = (float) note;
}

void WarmlineProcessor::noteOff (int note, const VoiceParams& p)
{
    if (currentVoiceMode == 0)
    {
        for (auto& v : voices)
            if (v.isGateOn() && v.getNote() == note)
            {
                if (sustainDown) v.sustained = true;
                else             v.release();
            }
        return;
    }

    const bool glideOn = p.glideTime > 0.0005f;
    auto& v = voices[0];
    const bool wasCurrent = ! heldNotes.empty() && heldNotes.back().note == note;

    heldNotes.erase (std::remove_if (heldNotes.begin(), heldNotes.end(),
                                     [note] (const HeldNote& h) { return h.note == note; }),
                     heldNotes.end());

    if (! wasCurrent) return;

    if (! heldNotes.empty())
    {
        const auto& h = heldNotes.back();
        if (currentVoiceMode == 2) v.glideTo (h.note, h.velocity, glideOn);
        else                       v.start (h.note, h.velocity, glideOn ? v.getCurrentPitch() : -1.0f, true, ++voiceStamp);
        lastPitch = (float) h.note;
    }
    else if (sustainDown) v.sustained = true;
    else                  v.release();
}

void WarmlineProcessor::setSustain (bool down)
{
    sustainDown = down;
    if (! down)
        for (auto& v : voices)
            if (v.sustained)
            {
                v.sustained = false;
                v.release();
            }
}

void WarmlineProcessor::allNotesOff (bool hard)
{
    heldNotes.clear();
    sustainDown = false;
    for (auto& v : voices)
    {
        v.sustained = false;
        if (hard) v.kill(); else v.release();
    }
}

void WarmlineProcessor::handleMidi (const juce::MidiMessage& m, const VoiceParams& p)
{
    if (m.isNoteOn())                     noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
    else if (m.isNoteOff())               noteOff (m.getNoteNumber(), p);
    else if (m.isPitchWheel())            pitchBendNorm = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isSustainPedalOn())        setSustain (true);
    else if (m.isSustainPedalOff())       setSustain (false);
    else if (m.isController() && m.getControllerNumber() == 1) modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isAllNotesOff())           allNotesOff (false);
    else if (m.isAllSoundOff())           allNotesOff (true);
}

//==============================================================================
void WarmlineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (numSamples == 0) return;

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    if (monoBuffer.getNumSamples() < numSamples)
    {
        monoBuffer.setSize (1, numSamples, false, false, true);
        lfoBuffer.setSize (1, numSamples, false, false, true);
    }
    monoBuffer.clear();

    // Voice-mode changes release everything to avoid stuck notes
    const int vm = (int) pp.voiceMode->load();
    if (vm != currentVoiceMode)
    {
        allNotesOff (false);
        currentVoiceMode = vm;
    }

    // Global LFO for the whole block
    {
        const int shape = (int) pp.lfoShape->load();
        const double inc = pp.lfoRate->load() / sr;
        auto* l = lfoBuffer.getWritePointer (0);
        for (int i = 0; i < numSamples; ++i)
            l[i] = lfo.next (shape, inc);
    }

    auto* mono = monoBuffer.getWritePointer (0);
    const auto* lfoData = lfoBuffer.getReadPointer (0);

    VoiceParams params = readParams();
    int pos = 0;

    auto renderTo = [&] (int end)
    {
        if (end <= pos) return;
        for (auto& v : voices)
            v.render (mono + pos, lfoData + pos, end - pos, params);
        pos = end;
    };

    for (const auto meta : midi)
    {
        const int when = juce::jlimit (0, numSamples, meta.samplePosition);
        renderTo (when);
        handleMidi (meta.getMessage(), params);
        params = readParams();   // pitch bend / mod wheel may have changed
    }
    renderTo (numSamples);

    // FX: drive -> chorus -> master
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (pp.master->load(), -36.0f));
    driveAmt.setTargetValue (pp.drive->load());
    chorusMixS.setTargetValue (pp.chorusMix->load());
    const float chRate = pp.chorusRate->load();
    const float chDepth = pp.chorusDepth->load();

    const int numCh = buffer.getNumChannels();
    auto* outL = buffer.getWritePointer (0);
    auto* outR = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float x = drive.process (mono[i], driveAmt.getNextValue());
        float l, r;
        chorus.process (x, chRate, chDepth, chorusMixS.getNextValue(), l, r);
        const float g = masterGain.getNextValue();
        if (outR != nullptr) { outL[i] = l * g; outR[i] = r * g; }
        else                 { outL[i] = 0.5f * (l + r) * g; }
    }

    midi.clear();
}

//==============================================================================
int WarmlineProcessor::getNumPrograms() { return (int) getFactoryPresets().size(); }

void WarmlineProcessor::setCurrentProgram (int index)
{
    const auto& presets = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentProgram = index;
    applyPreset (apvts, presets[(size_t) index]);
}

const juce::String WarmlineProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? presets[(size_t) index].name : juce::String();
}

void WarmlineProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void WarmlineProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

bool WarmlineProcessor::savePresetToFile (const juce::File& file)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        return xml->writeTo (file);
    return false;
}

bool WarmlineProcessor::loadPresetFromFile (const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse (file))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            return true;
        }
    return false;
}

juce::AudioProcessorEditor* WarmlineProcessor::createEditor() { return new WarmlineEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WarmlineProcessor(); }
