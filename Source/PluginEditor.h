#pragma once
#include "PluginProcessor.h"

struct GoldLook : juce::LookAndFeel_V4
{
    GoldLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
};

// Lienzo de diseno fijo (1536 x 1024, igual que la imagen); el editor solo lo escala.
class Face : public juce::Component, private juce::Timer, public juce::DragAndDropContainer
{
public:
    explicit Face (OrdProcessor&);
    ~Face() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void openDrawer (int which);

private:
    struct Knob
    {
        juce::Slider slider; juce::String id, label; juce::Rectangle<int> area; int drawer = 0;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    struct Choice
    {
        juce::ComboBox box; juce::String label; int drawer = 0;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    };
    Knob& addKnob (const char* id, const char* label, juce::Rectangle<int>, int drawer = 0);
    void addChoice (const char* id, const char* label, juce::Rectangle<int>, int drawer = 0);
    void setParam (const char* id, float value);
    juce::String valueText (const juce::String& id) const;
    void timerCallback() override;
    void drawWave (juce::Graphics&);

    OrdProcessor& proc;
    GoldLook look;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<Choice> choices;
    int drawer = 0, seenVersion = -1;
    bool showResult = true, dragging = false;
    ord::Audio shown; size_t selStart = 0, selLen = 0; bool isResult = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

class OrdEditor : public juce::AudioProcessorEditor
{
public:
    explicit OrdEditor (OrdProcessor&);
    void resized() override;
    Face face;
};
