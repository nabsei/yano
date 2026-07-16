#include "PluginEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    YanoProcessor processor;
    processor.prepareToPlay(44100.0, 512);
    processor.apvts.getParameter("amount")->setValueNotifyingHost(0.6f);

    YanoEditor editor(processor);
    editor.setVisible(true);
    editor.resized();

    auto image = editor.createComponentSnapshot(editor.getLocalBounds());
    juce::File outFile("/Users/nabil/.claude/jobs/b49db9b3/tmp/yano_ui_snapshot.png");
    outFile.deleteFile();
    juce::FileOutputStream stream(outFile);
    juce::PNGImageFormat png;
    png.writeImageToStream(image, stream);

    editor.setSize(400, 360);
    editor.resized();
    auto minImg = editor.createComponentSnapshot(editor.getLocalBounds());
    juce::File minFile("/Users/nabil/.claude/jobs/b49db9b3/tmp/yano_ui_snapshot_min.png");
    minFile.deleteFile();
    juce::FileOutputStream minStream(minFile);
    juce::PNGImageFormat().writeImageToStream(minImg, minStream);

    editor.setSize(900, 720);
    editor.resized();
    auto maxImg = editor.createComponentSnapshot(editor.getLocalBounds());
    juce::File maxFile("/Users/nabil/.claude/jobs/b49db9b3/tmp/yano_ui_snapshot_max.png");
    maxFile.deleteFile();
    juce::FileOutputStream maxStream(maxFile);
    juce::PNGImageFormat().writeImageToStream(maxImg, maxStream);

    return 0;
}
