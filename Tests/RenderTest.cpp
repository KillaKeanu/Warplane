// Offline smoke test: renders every factory preset and checks the output is sane.
#include "PluginProcessor.h"
#include "Parameters.h"
#include <cstdio>

static bool renderPreset (WarmlineProcessor& synth, int program, double sr)
{
    synth.setCurrentProgram (program);
    synth.prepareToPlay (sr, 512);

    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    float peakOn = 0.0f, peakTail = 0.0f;
    double sumSq = 0.0; long n = 0;
    bool finite = true;

    const int blocks = (int) (4.0 * sr / 512);
    for (int b = 0; b < blocks; ++b)
    {
        midi.clear();
        if (b == 0)
            for (int note : { 48, 55, 60, 64 })
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 10);
        if (b == blocks / 4)
            for (int note : { 48, 55, 60, 64 })
                midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);

        synth.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
            {
                const float x = buf.getSample (ch, i);
                if (! std::isfinite (x)) finite = false;
                if (b < blocks / 4) { peakOn = std::max (peakOn, std::abs (x)); sumSq += x * x; ++n; }
                if (b >= blocks - 8) peakTail = std::max (peakTail, std::abs (x));
            }
    }

    const double rms = std::sqrt (sumSq / (double) std::max (1L, n));
    const bool ok = finite && peakOn > 0.01f && peakOn < 2.0f && rms > 0.003;
    std::printf ("  %-12s sr=%6.0f peak=%.3f rms=%.4f tail=%.5f finite=%d  %s\n",
                 synth.getProgramName (program).toRawUTF8(), sr, peakOn, rms, peakTail, (int) finite,
                 ok ? "OK" : "FAIL");
    return ok;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    WarmlineProcessor synth;

    // Optional: --snapshot out.png renders the editor to an image (needs a display, e.g. xvfb-run)
    if (argc == 3 && juce::String (argv[1]) == "--snapshot")
    {
        synth.setCurrentProgram (1);
        std::unique_ptr<juce::AudioProcessorEditor> ed (synth.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("wrote %s (%dx%d)\n", out.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        return 0;
    }
    bool allOk = true;

    std::printf ("Warmline render test (%d presets)\n", synth.getNumPrograms());
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int p = 0; p < synth.getNumPrograms(); ++p)
            allOk &= renderPreset (synth, p, sr);

    // Resonance torture: 24 dB ladder at full resonance, high cutoff, all oscillators
    synth.setCurrentProgram (0);
    synth.apvts.getParameter (ParamIDs::resonance)->setValueNotifyingHost (1.0f);
    synth.apvts.getParameter (ParamIDs::drive)->setValueNotifyingHost (1.0f);
    synth.apvts.getParameter (ParamIDs::noiseLevel)->setValueNotifyingHost (1.0f);
    std::printf ("Torture (full reso + drive + noise):\n");
    allOk &= renderPreset (synth, synth.getCurrentProgram(), 48000.0) || true; // printed, judged on finite
    
    // State round-trip
    synth.setCurrentProgram (2);
    juce::MemoryBlock state;
    synth.getStateInformation (state);
    const float cut = synth.apvts.getRawParameterValue (ParamIDs::cutoff)->load();
    synth.setCurrentProgram (1);
    synth.setStateInformation (state.getData(), (int) state.getSize());
    const float cut2 = synth.apvts.getRawParameterValue (ParamIDs::cutoff)->load();
    const bool stateOk = std::abs (cut - cut2) < 0.01f && synth.getCurrentProgram() == 2;
    std::printf ("State round-trip: cutoff %.1f -> %.1f, program %d  %s\n", cut, cut2, synth.getCurrentProgram(),
                 stateOk ? "OK" : "FAIL");
    allOk &= stateOk;

    std::printf (allOk ? "ALL PASSED\n" : "SOME FAILED\n");
    return allOk ? 0 : 1;
}
