// Graba una senal por el plugin real y captura la interfaz a PNG.
#include "../Source/PluginEditor.h"
int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    OrdProcessor p;
    p.setPlayConfigDetails (2, 2, 48000, 480);
    p.prepareToPlay (48000, 480);
    juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer midi;
    juce::Random rnd (1);
    p.toggleRecord();
    for (int k = 0; k < 250; ++k)
    {
        for (int i = 0; i < 480; ++i)
        {
            const double t = (k * 480 + i) / 48000.0 - 0.25;
            const float v = t < 0 ? 0.0f : (float) (std::exp (-t * 2.2) * (rnd.nextFloat() * 2 - 1) * 0.8);
            b.setSample (0, i, v); b.setSample (1, i, v);
        }
        p.processBlock (b, midi);
    }
    p.toggleRecord();
    juce::Thread::sleep (1500);
    const auto res = p.getResult();
    if (res == nullptr || res->audio.size() == 0) { puts ("FALLA: sin resultado"); return 1; }
    p.togglePlay();
    float peak = 0;
    for (int k = 0; k < 300; ++k) { b.clear(); p.processBlock (b, midi); peak = std::max (peak, b.getMagnitude (0, 480)); }
    printf ("resultado %zu muestras, pico reproducido %.2f\n", res->audio.size(), peak);
    juce::MemoryBlock state; p.getStateInformation (state);
    OrdProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
    printf ("estado %zu bytes, audio recuperado %zu muestras\n", state.getSize(), q.getSource().size());
    auto save = [] (Face& f, const char* name)
    {
        const auto img = f.createComponentSnapshot (f.getLocalBounds(), false, 1.0f);
        juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (name); file.deleteFile();
        juce::FileOutputStream os (file); juce::PNGImageFormat().writeImageToStream (img, os);
    };
    std::unique_ptr<OrdEditor> ed (dynamic_cast<OrdEditor*> (p.createEditor()));
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
    save (ed->face, "ui.png");
    ed->face.openDrawer (3); save (ed->face, "ui_delay.png");
    return 0;
}
