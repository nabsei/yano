#include "YanoProcessor.h"
#include "PluginEditor.h"

YanoProcessor::YanoProcessor()
    : AudioProcessor(BusesProperties()
                          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout YanoProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "amount", "Amount", juce::NormalisableRange<float>(0.0f, 1.0f), 0.5f));

    return { params.begin(), params.end() };
}

void YanoProcessor::prepareToPlay(double sampleRate, int)
{
    lastSampleRate = sampleRate;

    attackSamplesTotal = juce::jmax(1, (int)(sampleRate * 0.001));
    attackSamplesDone = 0;
    inAttack = false;
    ampEnvelope = 0.0f;
    carrierPhase = 0.0;
    noteIsOn = false;
    lowpassState = 0.0f;

    amountSmoothed.reset(sampleRate, 0.03);
    amountSmoothed.setCurrentAndTargetValue(*apvts.getRawParameterValue("amount"));
}

void YanoProcessor::startNote(int midiNote, float velocity)
{
    targetFreq = 440.0 * std::pow(2.0, (midiNote - 69) / 12.0);

    const float amount01 = amountSmoothed.getCurrentValue();

    // Fast pitch-drop transient, scaling with Amount -- sourced from
    // production reference ("quick down pitch for a few milliseconds"), not
    // a slow glide. The exact curve shipped in the production plugin is
    // tuned against reference material and is not reproduced here.
    const float dropTime = juce::jmap(amount01, 0.0f, 1.0f, 0.002f, 0.006f);
    dropDepth = juce::jmap(amount01, 0.0f, 1.0f, 1.4f, 3.5f);
    pitchEnvCoef = std::exp(-1.0f / (float)(lastSampleRate * dropTime));
    pitchEnvValue = 1.0f;

    // FM modulation index, front-loaded (metallic click) then decaying into
    // a cleaner sine body.
    modIndexStart = juce::jmap(amount01, 0.0f, 1.0f, 1.5f, 5.0f);
    const float modDecayTime = juce::jmap(amount01, 0.0f, 1.0f, 0.01f, 0.02f);
    modDecayCoef = std::exp(-1.0f / (float)(lastSampleRate * modDecayTime));
    modIndexCurrent = modIndexStart;

    carrierPhase = 0.0;
    ampEnvelope = 0.0f;
    inAttack = true;
    attackSamplesDone = 0;

    velocityGain = juce::jlimit(0.2f, 1.0f, velocity);
    noteIsOn = true;
    lastPlayedNote.store(midiNote, std::memory_order_relaxed);
}

void YanoProcessor::stopNote()
{
    // Deliberately does not gate the envelope -- a percussive log-drum hit
    // rings out its own decay regardless of how long the key is held.
    noteIsOn = false;
    lastPlayedNote.store(-1, std::memory_order_relaxed);
}

void YanoProcessor::handleMidiEvent(const juce::MidiMessage& message)
{
    if (message.isNoteOn())
        startNote(message.getNoteNumber(), message.getFloatVelocity());
    else if (message.isNoteOff())
        stopNote();
}

void YanoProcessor::renderBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (numSamples <= 0)
        return;

    const float amount01 = amountSmoothed.skip(numSamples);

    // Amplitude envelope: instant attack, decay scaling with Amount --
    // matches typical production-reference ranges. The exact envelope,
    // drive and filter curves shipped in the production plugin are tuned
    // against reference material and are not reproduced in this public
    // version.
    const float decayTime = juce::jmap(amount01, 0.0f, 1.0f, 0.02f, 0.06f);
    const float decayCoef = std::exp(-1.0f / (float)(lastSampleRate * decayTime));

    const float driveAmt = juce::jmap(amount01, 0.0f, 1.0f, 1.2f, 3.2f);
    const float cutoffHz = juce::jmap(amount01, 0.0f, 1.0f, 800.0f, 1500.0f);
    const float lowpassCoef = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * cutoffHz / (float)lastSampleRate);

    constexpr float modRatio = 3.0f;

    auto* left = buffer.getWritePointer(0, startSample);
    auto* right = buffer.getWritePointer(1, startSample);

    for (int i = 0; i < numSamples; ++i)
    {
        if (inAttack)
        {
            ampEnvelope = (float)attackSamplesDone / (float)attackSamplesTotal;
            ++attackSamplesDone;
            if (attackSamplesDone >= attackSamplesTotal)
            {
                inAttack = false;
                ampEnvelope = 1.0f;
            }
        }
        else
        {
            ampEnvelope *= decayCoef;
        }

        const double pitchHz = targetFreq * (1.0 + (double)(dropDepth - 1.0f) * pitchEnvValue);
        pitchEnvValue *= pitchEnvCoef;

        carrierPhase += juce::MathConstants<double>::twoPi * pitchHz / lastSampleRate;
        if (carrierPhase > juce::MathConstants<double>::twoPi)
            carrierPhase -= juce::MathConstants<double>::twoPi;

        const float modulator = (float)std::sin(carrierPhase * modRatio);
        const float carrier = (float)std::sin(carrierPhase + modIndexCurrent * modulator);
        modIndexCurrent *= modDecayCoef;

        float sample = carrier * ampEnvelope;

        lowpassState += lowpassCoef * (sample - lowpassState);
        sample = lowpassState;

        sample = std::tanh(sample * driveAmt) / std::tanh(driveAmt);
        sample *= velocityGain * 0.8f;

        left[i] = sample;
        right[i] = sample;
    }
}

void YanoProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    amountSmoothed.setTargetValue(*apvts.getRawParameterValue("amount"));

    int samplePos = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventSample = metadata.samplePosition;
        if (eventSample > samplePos)
        {
            renderBlock(buffer, samplePos, eventSample - samplePos);
            samplePos = eventSample;
        }
        handleMidiEvent(metadata.getMessage());
    }

    if (samplePos < buffer.getNumSamples())
        renderBlock(buffer, samplePos, buffer.getNumSamples() - samplePos);
}

juce::AudioProcessorEditor* YanoProcessor::createEditor()
{
    return new YanoEditor(*this);
}

void YanoProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
        if (auto xml = state.createXml())
            copyXmlToBinary(*xml, destData);
}

void YanoProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
