#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace ParamIDs;

namespace
{
    constexpr int headerH = 48, rowH = 138, gap = 8, keyboardH = 64;
    const int rowLayout[3] = { 3, 3, 3 };   // sections per row
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& labelText)
    : attachment (state, paramId, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 16);
    slider.setDoubleClickReturnValue (true, (double) state.getParameter (paramId)->convertFrom0to1 (
                                                 state.getParameter (paramId)->getDefaultValue()));
    slider.setPopupDisplayEnabled (false, false, nullptr);
    if (auto* p = state.getParameter (paramId)) slider.setTooltip (p->getName (64));
    addAndMakeVisible (slider);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
    label.setColour (juce::Label::textColourId, WarmColours::textDim);
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

Choice::Choice (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& labelText)
    : attachment (state, paramId, box)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (paramId)))
        box.addItemList (p->choices, 1);
    // re-sync after items were added (attachment was created before the list existed)
    if (auto* p = state.getParameter (paramId))
        box.setSelectedItemIndex (juce::roundToInt (p->convertFrom0to1 (p->getValue())), juce::dontSendNotification);
    addAndMakeVisible (box);

    label.setText (labelText, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
    label.setColour (juce::Label::textColourId, WarmColours::textDim);
    addAndMakeVisible (label);
}

void Choice::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    r.removeFromTop (14);
    box.setBounds (r.removeFromTop (26).reduced (2, 0));
}

//==============================================================================
void Section::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (WarmColours::panel);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (WarmColours::panelEdge);
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    g.setColour (WarmColours::accent);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (title.toUpperCase(), getLocalBounds().removeFromTop (24).reduced (12, 0),
                juce::Justification::centredLeft);
}

void Section::resized()
{
    auto r = getLocalBounds().reduced (6);
    r.removeFromTop (20);
    if (items.empty()) return;
    const float unit = (float) r.getWidth() / getTotalWeight();
    float x = (float) r.getX();
    for (size_t i = 0; i < items.size(); ++i)
    {
        const float w = unit * weights[i];
        items[i]->setBounds (juce::Rectangle<int> (juce::roundToInt (x), r.getY(), juce::roundToInt (w), r.getHeight()).reduced (2, 0));
        x += w;
    }
}

//==============================================================================
Section& WarmlineEditor::makeSection (const juce::String& title)
{
    sections.push_back (std::make_unique<Section> (title));
    addAndMakeVisible (*sections.back());
    return *sections.back();
}

WarmlineEditor::WarmlineEditor (WarmlineProcessor& p)
    : AudioProcessorEditor (&p), synth (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    auto& s = synth.apvts;
    auto knob   = [&s] (const char* id, const char* label) { return std::make_unique<Knob> (s, id, label); };
    auto choice = [&s] (const char* id, const char* label) { return std::make_unique<Choice> (s, id, label); };

    // Row 1
    auto& o1 = makeSection ("Osc 1");
    o1.add (choice (osc1Wave, "Wave")); o1.add (knob (osc1Semi, "Semi"));
    o1.add (knob (osc1Fine, "Fine"));   o1.add (knob (osc1PW, "PW"));

    auto& o2 = makeSection ("Osc 2");
    o2.add (choice (osc2Wave, "Wave")); o2.add (knob (osc2Semi, "Semi"));
    o2.add (knob (osc2Fine, "Fine"));   o2.add (knob (osc2PW, "PW"));

    auto& mx = makeSection ("Mixer");
    mx.add (knob (osc1Level, "Osc 1")); mx.add (knob (osc2Level, "Osc 2"));
    mx.add (knob (subLevel, "Sub"));    mx.add (choice (subWave, "Sub Wave"));
    mx.add (knob (noiseLevel, "Noise")); mx.add (knob (detune, "Detune"));

    // Row 2
    auto& fl = makeSection ("Filter");
    fl.add (choice (filterMode, "Mode")); fl.add (knob (cutoff, "Cutoff"));
    fl.add (knob (resonance, "Reso"));    fl.add (knob (filterEnvAmt, "Env Amt"));
    fl.add (knob (keytrack, "Key Trk"));

    auto& fe = makeSection ("Filter Env");
    fe.add (knob (fAttack, "A")); fe.add (knob (fDecay, "D"));
    fe.add (knob (fSustain, "S")); fe.add (knob (fRelease, "R"));

    auto& ae = makeSection ("Amp Env");
    ae.add (knob (aAttack, "A")); ae.add (knob (aDecay, "D"));
    ae.add (knob (aSustain, "S")); ae.add (knob (aRelease, "R"));

    // Row 3
    auto& lf = makeSection ("LFO");
    lf.add (choice (lfoShape, "Shape")); lf.add (knob (lfoRate, "Rate"));
    lf.add (knob (lfoPitch, "> Pitch"));  lf.add (knob (lfoCutoff, "> Cutoff"));
    lf.add (knob (lfoAmp, "> Amp"));

    auto& vc = makeSection ("Voice");
    vc.add (choice (voiceMode, "Mode")); vc.add (knob (glide, "Glide"));
    vc.add (knob (velocity, "Velocity")); vc.add (knob (drift, "Drift"));
    vc.add (knob (bendRange, "Bend"));

    auto& fx = makeSection ("FX / Master");
    fx.add (knob (drive, "Drive"));       fx.add (knob (chorusRate, "Ch Rate"));
    fx.add (knob (chorusDepth, "Ch Depth")); fx.add (knob (chorusMix, "Ch Mix"));
    fx.add (knob (master, "Volume"));

    // Header: presets
    refreshPresetBox();
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx != synth.getCurrentProgram())
            synth.setCurrentProgram (idx);
        shownProgram = idx;
    };
    prevButton.onClick = [this]
    {
        const int n = synth.getNumPrograms();
        synth.setCurrentProgram ((synth.getCurrentProgram() + n - 1) % n);
    };
    nextButton.onClick = [this]
    {
        synth.setCurrentProgram ((synth.getCurrentProgram() + 1) % synth.getNumPrograms());
    };
    saveButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Save preset",
                      juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.wlpreset");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f != juce::File())
                                      synth.savePresetToFile (f.withFileExtension ("wlpreset"));
                              });
    };
    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load preset",
                      juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.wlpreset");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f.existsAsFile())
                                      synth.loadPresetFromFile (f);
                              });
    };

    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &prevButton, &nextButton, &saveButton, &loadButton })
        addAndMakeVisible (c);

    keyboard.setAvailableRange (24, 96);
    keyboard.setLowestVisibleKey (24);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, WarmColours::accent);
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, WarmColours::accentDim.withAlpha (0.5f));
    addAndMakeVisible (keyboard);

    setSize (1120, headerH + 3 * rowH + 4 * gap + keyboardH + gap);
    startTimerHz (10);
}

WarmlineEditor::~WarmlineEditor()
{
    setLookAndFeel (nullptr);
}

void WarmlineEditor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < synth.getNumPrograms(); ++i)
        presetBox.addItem (synth.getProgramName (i), i + 1);
    presetBox.setSelectedItemIndex (synth.getCurrentProgram(), juce::dontSendNotification);
    shownProgram = synth.getCurrentProgram();
}

void WarmlineEditor::timerCallback()
{
    // keep the preset box in sync when the host changes program
    if (synth.getCurrentProgram() != shownProgram)
    {
        shownProgram = synth.getCurrentProgram();
        presetBox.setSelectedItemIndex (shownProgram, juce::dontSendNotification);
    }
}

void WarmlineEditor::paint (juce::Graphics& g)
{
    g.fillAll (WarmColours::background);

    auto header = getLocalBounds().removeFromTop (headerH).reduced (16, 0);
    g.setColour (WarmColours::accent);
    g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    g.drawText ("WARMLINE", header, juce::Justification::centredLeft);
    g.setColour (WarmColours::textDim);
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawText ("analog-style poly synth", header.withTrimmedLeft (150), juce::Justification::centredLeft);
}

void WarmlineEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop (headerH).reduced (16, 10);

    loadButton.setBounds (header.removeFromRight (60));
    header.removeFromRight (6);
    saveButton.setBounds (header.removeFromRight (60));
    header.removeFromRight (12);
    nextButton.setBounds (header.removeFromRight (28));
    header.removeFromRight (4);
    presetBox.setBounds (header.removeFromRight (200));
    header.removeFromRight (4);
    prevButton.setBounds (header.removeFromRight (28));

    area.reduce (gap, 0);
    keyboard.setBounds (area.removeFromBottom (keyboardH + gap).withTrimmedBottom (gap));
    keyboard.setKeyWidth ((float) keyboard.getWidth() / 43.0f);   // 43 white keys from C1 to C7

    size_t idx = 0;
    for (int row = 0; row < 3; ++row)
    {
        auto rowArea = area.removeFromTop (rowH);
        area.removeFromTop (gap);

        float totalWeight = 0.0f;
        for (int i = 0; i < rowLayout[row]; ++i)
            totalWeight += sections[idx + (size_t) i]->getTotalWeight();

        const int available = rowArea.getWidth() - gap * (rowLayout[row] - 1);
        for (int i = 0; i < rowLayout[row]; ++i)
        {
            auto& sec = *sections[idx + (size_t) i];
            const int w = (i == rowLayout[row] - 1) ? rowArea.getWidth()
                                                    : juce::roundToInt ((float) available * sec.getTotalWeight() / totalWeight);
            sec.setBounds (rowArea.removeFromLeft (w));
            rowArea.removeFromLeft (gap);
        }
        idx += (size_t) rowLayout[row];
    }
}
