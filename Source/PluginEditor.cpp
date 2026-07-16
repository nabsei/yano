#include "PluginEditor.h"

YanoEditor::YanoEditor(YanoProcessor& p)
    : juce::AudioProcessorEditor(&p), processorRef(p),
      keyboardComponent(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel(&lookAndFeel);

    keyboardComponent.setAvailableRange(36, 84);
    keyboardComponent.setLowestVisibleKey(40);
    addAndMakeVisible(keyboardComponent);

    titleLabel.setText("YANO LOG", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, YanoLookAndFeel::cream);
    titleLabel.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)));
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("LOG DRUM  /  ONE-KNOB SYNTH", juce::dontSendNotification);
    subtitleLabel.setJustificationType(juce::Justification::centred);
    subtitleLabel.setColour(juce::Label::textColourId, YanoLookAndFeel::textDim);
    subtitleLabel.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::plain)));
    addAndMakeVisible(subtitleLabel);

    amountSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    amountSlider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    amountSlider.setRotaryParameters(juce::MathConstants<float>::pi * 1.2f,
                                      juce::MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible(amountSlider);

    amountAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "amount", amountSlider);

    amountValueLabel.setJustificationType(juce::Justification::centred);
    amountValueLabel.setColour(juce::Label::textColourId, YanoLookAndFeel::cream);
    amountValueLabel.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::bold)));
    addAndMakeVisible(amountValueLabel);

    footerLabel.setText("AMOUNT", juce::dontSendNotification);
    footerLabel.setJustificationType(juce::Justification::centred);
    footerLabel.setColour(juce::Label::textColourId, YanoLookAndFeel::textDim);
    footerLabel.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(footerLabel);

    amountSlider.onValueChange = [this] { updateValueLabel(); repaint(); };
    updateValueLabel();

    noteLabel.setText("--", juce::dontSendNotification);
    noteLabel.setJustificationType(juce::Justification::centred);
    noteLabel.setColour(juce::Label::textColourId, YanoLookAndFeel::textDim);
    noteLabel.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    addAndMakeVisible(noteLabel);

    brandLabel.setText("Bumpin Audio", juce::dontSendNotification);
    brandLabel.setJustificationType(juce::Justification::centredRight);
    brandLabel.setColour(juce::Label::textColourId, YanoLookAndFeel::textDim.withAlpha(0.5f));
    brandLabel.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::plain)));
    addAndMakeVisible(brandLabel);

    setResizable(true, true);
    setResizeLimits(400, 360, 900, 720);
    setSize(480, 440);

    startTimerHz(20);
}

YanoEditor::~YanoEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void YanoEditor::updateValueLabel()
{
    const int pct = (int)std::round(amountSlider.getValue() * 100.0);
    amountValueLabel.setText(juce::String(pct) + "%", juce::dontSendNotification);
}

juce::String YanoEditor::midiNoteToName(int noteNumber)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int octave = noteNumber / 12 - 1;
    return juce::String(names[noteNumber % 12]) + juce::String(octave);
}

void YanoEditor::timerCallback()
{
    const int note = processorRef.lastPlayedNote.load(std::memory_order_relaxed);
    noteLabel.setText(note >= 0 ? midiNoteToName(note) : "--", juce::dontSendNotification);
}

void YanoEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient bgGradient(YanoLookAndFeel::bg.brighter(0.04f), bounds.getCentre(),
                                     YanoLookAndFeel::bg.darker(0.2f), bounds.getBottomLeft(), true);
    g.setGradientFill(bgGradient);
    g.fillAll();
}

void YanoEditor::resized()
{
    auto full = getLocalBounds();
    keyboardComponent.setBounds(full.removeFromBottom(80));

    auto area = full.reduced(16);

    titleLabel.setBounds(area.removeFromTop(36));
    subtitleLabel.setBounds(area.removeFromTop(20));

    area.removeFromTop(8);
    brandLabel.setBounds(area.removeFromBottom(14));
    footerLabel.setBounds(area.removeFromBottom(18));
    amountValueLabel.setBounds(area.removeFromBottom(28));
    noteLabel.setBounds(area.removeFromBottom(20));

    const int knobSize = juce::jlimit(120, 260, juce::jmin(area.getWidth(), area.getHeight()) - 40);
    juce::Rectangle<int> knobArea(0, 0, knobSize, knobSize);
    knobArea.setCentre(area.getCentre());
    amountSlider.setBounds(knobArea);
}
