#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Engine.h"
#include <atomic>

class OrdProcessor : public juce::AudioProcessor, private juce::Thread,
                     private juce::AudioProcessorValueTreeState::Listener
{
public:
    OrdProcessor();
    ~OrdProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ORD REVERSE X"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void toggleRecord();
    void togglePlay();
    void requestRender() { dirty = true; notify(); }
    ord::Audio getSource() const;
    std::shared_ptr<const ord::Result> getResult() const;
    double getSourceRate() const { return sourceRate; }
    juce::File exportWav (const juce::File& folder) const;
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<bool> recording { false }, armed { false }, playing { false }, dirty { false };
    std::atomic<int> version { 0 };
    std::atomic<float> levelL { 0 }, levelR { 0 };

private:
    void run() override;
    void parameterChanged (const juce::String&, float) override;
    ord::Settings settings() const;

    juce::AudioBuffer<float> capture;
    std::atomic<int> captured { 0 };
    std::atomic<bool> captureReady { false };
    mutable juce::CriticalSection dataLock;   // fuente y resultado (nunca en el hilo de audio)
    juce::SpinLock playLock, captureLock;     // el hilo de audio solo usa tryLock
    ord::Audio source;
    double sourceRate = 44100.0, hostRate = 44100.0;
    std::shared_ptr<const ord::Result> result;
    std::shared_ptr<const ord::Audio> playback; // resultado a la frecuencia del host
    size_t playPos = 0;
    std::atomic<bool> restart { false };
    std::atomic<double> bpm { 120.0 };
    juce::SmoothedValue<float> gain;
};
