#pragma once

#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_core/juce_core.h"
#include <juce_audio_processors/juce_audio_processors.h>

#if (MSVC)
    #include "ipps.h"
#endif

class PluginProcessor : public juce::AudioProcessor
{
public:
    PluginProcessor();

    ~PluginProcessor() override;

    bool loadSample (const juce::File& file);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;

    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;
    juce::String getSampleName();
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::MidiKeyboardState keyboardState; // in public so can be accessible by editor
    juce::AudioProcessorValueTreeState& getAPVTS();

private:
    class Voice
    { // a voice is how the library refers to one thing making noise
    public:
        double position = 0.0; // position in file measured in samples
        double increment = 1.0; // speed of file which affects pitch -- default is C4
        float velocity = 1.0f; // volume multiplier in file, with f making it a 32-bit float
        bool active = false; // if voic s active
    };
    juce::AudioBuffer<float> sampleBuffer;
    double sourceSampleRate = 44100.0;
    juce::String sampleName = "No sample loaded";
    std::vector<Voice> voices;
    juce::CriticalSection sampleLock;
    juce::AudioProcessorValueTreeState state;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters(); // needs to be self-contained and passed to rest of processor object

    // reverb
    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
