#pragma once
#include "YanoLookAndFeel.h"
#include "YanoProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>

class YanoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit YanoEditor(YanoProcessor&);
    ~YanoEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    YanoProcessor& processorRef;
    YanoLookAndFeel lookAndFeel;

    juce::Slider amountSlider;
    juce::Label amountValueLabel;
    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label footerLabel;
    juce::Label brandLabel;
    juce::Label noteLabel;
    juce::MidiKeyboardComponent keyboardComponent;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amountAttachment;

    void updateValueLabel();
    void timerCallback() override;
    static juce::String midiNoteToName(int noteNumber);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YanoEditor)
};
