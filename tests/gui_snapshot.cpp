// Ritar FASVAKT-panelen till PNG: FasvaktSnapshot ut.png [lås = 1 visar licensrutan]
#include "../src/PluginEditor.h"
#include "../src/PluginProcessor.h"
using namespace juce;
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    FasvaktProcessor p;
    licens::upplast().store (! (argc > 2 && atoi (argv[2]) == 1));
    p.setRateAndBufferSizeDetails (48000, 512); p.prepareToPlay (48000, 512);
    std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
    ed->resized();
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    File f (File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "fasvakt.png"));
    f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (img, out);
    std::printf ("skrev %s (%dx%d)\n", f.getFullPathName().toRawUTF8(), ed->getWidth(), ed->getHeight());
}
