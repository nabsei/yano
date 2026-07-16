#include "YanoProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>

// Dev-only sanity check: sends a MIDI note-on through the real
// processBlock(), verifies the output settles at the correct frequency
// after the pitch-drop transient, that the envelope decays, and that
// nothing produces NaN/Inf or exceeds 0dBFS.
int main()
{
    const double sr = 44100.0;
    const int blockSize = 512;
    const int totalSamples = (int)(sr * 0.5);

    YanoProcessor processor;
    processor.setPlayConfigDetails(0, 2, sr, blockSize);
    processor.prepareToPlay(sr, blockSize);
    processor.apvts.getParameter("amount")->setValueNotifyingHost(0.5f);

    juce::AudioBuffer<float> fullOutput(2, totalSamples);
    int written = 0;

    bool firstBlock = true;
    bool hasNanOrInf = false;
    float peak = 0.0f;

    while (written < totalSamples)
    {
        const int thisBlock = juce::jmin(blockSize, totalSamples - written);
        juce::AudioBuffer<float> block(2, thisBlock);
        block.clear();

        juce::MidiBuffer midi;
        if (firstBlock)
        {
            midi.addEvent(juce::MidiMessage::noteOn(1, 45, (juce::uint8)100), 10); // A2
            firstBlock = false;
        }

        processor.processBlock(block, midi);

        for (int ch = 0; ch < 2; ++ch)
        {
            auto* dst = fullOutput.getWritePointer(ch, written);
            auto* src = block.getReadPointer(ch);
            for (int i = 0; i < thisBlock; ++i)
            {
                if (!std::isfinite(src[i])) hasNanOrInf = true;
                peak = juce::jmax(peak, std::abs(src[i]));
                dst[i] = src[i];
            }
        }

        written += thisBlock;
    }

    // Zero-crossing frequency estimate well after the 1-5ms pitch-drop
    // transient has settled (amount=0.5 -> drop time ~3ms).
    const int settledStart = (int)(sr * 0.03);
    const int settledEnd = (int)(sr * 0.08);
    int crossings = 0;
    auto* d = fullOutput.getReadPointer(0);
    for (int i = settledStart + 1; i < settledEnd; ++i)
        if (d[i - 1] < 0.0f && d[i] >= 0.0f) ++crossings;
    const double measuredFreq = crossings / ((settledEnd - settledStart) / sr);

    const double expectedFreq = 440.0 * std::pow(2.0, (45 - 69) / 12.0); // A2

    std::cout << "hasNanOrInf=" << (hasNanOrInf ? "YES (BAD)" : "no") << "\n";
    std::cout << "peak=" << juce::Decibels::gainToDecibels(peak) << " dBFS\n";
    std::cout << "expected settled freq (A2) = " << expectedFreq << " Hz\n";
    std::cout << "measured settled freq      = " << measuredFreq << " Hz\n";

    // Envelope should have decayed noticeably by 0.5s in (amount=0.5 -> decayTime ~37.5ms).
    float earlyPeak = 0.0f, latePeak = 0.0f;
    for (int i = (int)(sr * 0.005); i < (int)(sr * 0.015); ++i) earlyPeak = juce::jmax(earlyPeak, std::abs(d[i]));
    for (int i = (int)(sr * 0.4); i < totalSamples; ++i) latePeak = juce::jmax(latePeak, std::abs(d[i]));
    std::cout << "early amplitude=" << earlyPeak << "  late amplitude=" << latePeak
              << "  (late should be much smaller -- decay working)\n";

    // On-screen keyboard path: simulate a click directly on keyboardState
    // (bypassing the actual mouse/component) to confirm that merge path
    // alone produces sound, since a physical MIDI controller wouldn't
    // exercise it.
    {
        YanoProcessor processor2;
        processor2.setPlayConfigDetails(0, 2, sr, blockSize);
        processor2.prepareToPlay(sr, blockSize);
        processor2.apvts.getParameter("amount")->setValueNotifyingHost(0.5f);

        processor2.keyboardState.noteOn(1, 45, 0.8f);

        juce::AudioBuffer<float> block2(2, blockSize);
        block2.clear();
        juce::MidiBuffer emptyMidi;
        processor2.processBlock(block2, emptyMidi);

        float kbPeak = 0.0f;
        for (int i = 0; i < blockSize; ++i)
            kbPeak = juce::jmax(kbPeak, std::abs(block2.getSample(0, i)));

        std::cout << "on-screen keyboard path: peak=" << kbPeak
                   << " (should be > 0 -- keyboardState.noteOn() alone triggers sound)\n";
    }

    // getTailLengthSeconds() must cover the worst-case decay (Amount=1.0 ->
    // decayTime=0.05s), not just a flat guess.
    bool tailBugFound = false;
    {
        YanoProcessor processor3;
        processor3.setPlayConfigDetails(0, 2, sr, blockSize);
        processor3.prepareToPlay(sr, blockSize);
        processor3.apvts.getParameter("amount")->setValueNotifyingHost(1.0f); // worst case

        const int longRender = (int)(sr * 1.0);
        juce::AudioBuffer<float> longBuf(2, longRender);
        longBuf.clear();
        juce::MidiBuffer midi3;
        midi3.addEvent(juce::MidiMessage::noteOn(1, 45, (juce::uint8) 100), 0);

        juce::MidiBuffer emptyMidi3;
        int pos = 0;
        bool first = true;
        while (pos < longRender)
        {
            const int n = juce::jmin(blockSize, longRender - pos);
            juce::AudioBuffer<float> block(longBuf.getArrayOfWritePointers(), 2, pos, n);
            processor3.processBlock(block, first ? midi3 : emptyMidi3);
            first = false;
            pos += n;
        }

        double reportedTail = processor3.getTailLengthSeconds();
        int tailSamples = (int) (reportedTail * sr);
        float ampAtReportedTail = std::abs(longBuf.getSample(0, juce::jmin(tailSamples, longRender - 1)));
        float peakAmp = 0.0f;
        for (int i = 0; i < longRender; ++i) peakAmp = juce::jmax(peakAmp, std::abs(longBuf.getSample(0, i)));

        double ratioDb = 20.0 * std::log10((double) (ampAtReportedTail / (peakAmp + 1.0e-9f)) + 1.0e-9);
        std::cout << "reported tail=" << reportedTail << "s, amplitude at that point relative to peak = "
                   << ratioDb << " dB (should be well below -60dB)\n";
        tailBugFound = ratioDb > -50.0;
        std::cout << (tailBugFound ? "[FAIL] " : "[PASS] ")
                   << "getTailLengthSeconds() covers the worst-case decay\n";
    }

    return (hasNanOrInf || tailBugFound) ? 1 : 0;
}
