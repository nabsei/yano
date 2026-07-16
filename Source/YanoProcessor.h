#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// One-knob amapiano log drum synth. Monophonic FM voice: sine carrier with
// a fast (1-5ms) pitch-drop transient into the played note, FM-modulated
// for the metallic/percussive click described in production references
// (KVR forum, Afroplug EFM1 tutorial), then a one-pole low-pass and tanh
// saturation. Single "Amount" macro drives FM depth, pitch-drop depth,
// decay length and drive together -- same philosophy as Montagem 808,
// but a distinct instrument/brand (see PluginEntry.cpp / company name).
class YanoProcessor : public juce::AudioProcessor
{
public:
    YanoProcessor();
    ~YanoProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // Explicitly stereo-output only -- renderBlock() writes to channels 0
    // and 1 unconditionally (always a mono voice into a stereo bus).
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Yano Log"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }

    // Worst-case decay: decayTime maxes at 0.05s (Amount=1.0, see
    // renderBlock), exponential envelope needs ~9.2x that to reach -80dB.
    double getTailLengthSeconds() const override { return 0.05 * 9.3; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<int> lastPlayedNote { -1 };

    // JUCE's standalone wrapper doesn't provide an on-screen keyboard --
    // the editor's own keyboard component reads/writes this, merged into
    // the real MIDI stream every block.
    juce::MidiKeyboardState keyboardState;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void renderBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void handleMidiEvent(const juce::MidiMessage& message);
    void startNote(int midiNote, float velocity);
    void stopNote();

    double lastSampleRate = 44100.0;

    // Voice state -- monophonic, single active note at a time.
    bool noteIsOn = false;
    double carrierPhase = 0.0;
    double targetFreq = 110.0;

    // Fast pitch-drop transient (1-5ms) and FM modulation index both decay
    // exponentially from note-on, same recursive-coefficient shape as the
    // amplitude envelope below -- each is a single multiply per sample.
    float pitchEnvValue = 0.0f;
    float pitchEnvCoef = 0.0f;
    float dropDepth = 0.0f;      // multiplier above targetFreq at note-on

    float modIndexCurrent = 0.0f;
    float modDecayCoef = 0.0f;
    float modIndexStart = 0.0f;

    float velocityGain = 1.0f;
    float ampEnvelope = 0.0f;
    int attackSamplesTotal = 0;
    int attackSamplesDone = 0;
    bool inAttack = false;

    // One-pole low-pass, cutoff tracks Amount (see renderBlock).
    float lowpassState = 0.0f;

    juce::SmoothedValue<float> amountSmoothed;
};
