#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "juce_audio_basics/juce_audio_basics.h"
#include "juce_audio_formats/juce_audio_formats.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_core/juce_core.h"
#include <vector>

//==============================================================================
PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
#if !JucePlugin_IsMidiEffect
    #if !JucePlugin_IsSynth
              .withInput ("Input", juce::AudioChannelSet::stereo(), true)
    #endif
              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
              ),
      state (*this, nullptr, "Parameters", createParameters())
{
    voices.resize (32);
    reverb.setSampleRate (44100.0); // setting a default samplerate so the plugin doesn't crash
    reverb.reset();
}

PluginProcessor::~PluginProcessor()
{
    if (getActiveEditor())
        delete getActiveEditor(); // deletes the editor when the plugin is closed
}

//==============================================================================
const juce::String PluginProcessor::getName() const
{
    return JucePlugin_Name;
}

bool PluginProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool PluginProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool PluginProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double PluginProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int PluginProcessor::getNumPrograms()
{
    return 1; // NB: some hosts don't cope very well if you tell them there are 0 programs,
    // so this should be at least 1, even if you're not really implementing programs.
}

int PluginProcessor::getCurrentProgram()
{
    return 0;
}

void PluginProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String PluginProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void PluginProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
    juce::ignoreUnused (sampleRate, samplesPerBlock); // sampleRate = samples per second, 44100
    // samplesPerBlock = samples in one 'procesing block', 512
    voices.resize (32); // 32 notes are allowed
    reverb.setSampleRate (sampleRate); // in JUCE, reverb must know the sample rate to properly reverberate
    reverb.reset();
}

void PluginProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
#else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
    #if !JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
    #endif

    return true;
#endif
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages) // an audiobuffer is a container of samples made of floats. a midi buffer is the same thing but for midi evnets
{
    std::atomic<float>* monoParam = state.getRawParameterValue ("mono"); // JUCE makes use of "atomic" (multithread safe variables)
    bool isMono = monoParam->load() > 0.5f; // JUCE makes use of "atomic" (multithread safe variables)
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    buffer.clear(); // clears all samples and refreshes
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true); // allows for midi messages to recognize alternative input
    const juce::ScopedLock lock (sampleLock); // a sample lock prevents code from 'jamming' for both the GUI and audio handling
    if (sampleBuffer.getNumSamples() == 0)
        return; // if no samples, don't do anything and stop the process from continously working
    for (juce::MidiMessageMetadata metadata : midiMessages)
    { // this is a for-each loop with the colon (:) operator
        juce::MidiMessage message = metadata.getMessage(); // takes message from metadata
        if (message.isNoteOn())
        {
            std::size_t voiceIndex = voices.size(); // to silence zed errors -- size_t is a C++ data type used for sizes of objects, in this case vectors
            int note = message.getNoteNumber(); // get note number, can also return name and hz
            float velocity = message.getFloatVelocity(); // between 0.0 & 1.0
            if (isMono)
            {
                for (std::size_t i = 0; i < (voices.size()); i++)
                {
                    voices[i].active = false;
                    voices[i].position = 0.0;
                }
                if (!voices.empty())
                {
                    voiceIndex = 0;
                }
            }
            else
            {
                for (std::size_t i = 0; i < (voices.size()); i++)
                {
                    bool isVoiceActive = voices[i].active;
                    if (voices[i].active == false)
                    {
                        voiceIndex = i;
                        break; // find the specific voice that isn't playing
                    }
                };
            }
            if (voiceIndex < voices.size())
            { // if a voice is playing
                double currentSampleRate = getSampleRate();
                if (currentSampleRate <= 0.0)
                    currentSampleRate = 44100.0;
                double semitones = note - 60; // half steps from middle C
                double pitchRatio = std::pow (2.0, semitones / 12.0); // this is the formula for equal changes in pitch where n is the number of semitones, since hz are logarithmic. 1 Octave up = 2^(12/12) = twice as fast etc.
                double sampleRateRatio = sourceSampleRate / currentSampleRate; // compensation for different sample rates. (sourceSampleRate is the sample rate of the audio file, currentSampleRate is the sample rate of the DAW)
                double playbackSpeed = sampleRateRatio * pitchRatio; // the speed at which the sample is PROCESSED * the pitch to determine the speed of the sample. Scales pitch changes from sample of audio
                voices[voiceIndex].position = 0.0; // rewinding
                voices[voiceIndex].velocity = velocity; // in DAWs you can detect the 'hardness' of a key press, called velocity
                voices[voiceIndex].active = true; // turns on voice
                voices[voiceIndex].increment = playbackSpeed; // increment = how fast it should play
            }
        }
    }
    for (std::size_t voiceIndex = 0; voiceIndex < (voices.size()); voiceIndex++)
    {
        if (voices[voiceIndex].active == false)
            continue; // if nothing is playing
        for (int sampleIndex = 0; sampleIndex < buffer.getNumSamples(); sampleIndex++)
        { // iterates through audio clip
            int position = static_cast<int> (voices[voiceIndex].position); // position of sample
            if (position < 0 || position >= sampleBuffer.getNumSamples())
            { // if sample is over or never played
                voices[voiceIndex].active = false;
                break;
            }
            for (int channel = 0; channel < buffer.getNumChannels(); channel++)
            {
                int srcChannel = channel % sampleBuffer.getNumChannels(); // differentiates between 0 and 1 for left and right, or if the wav is mono just does 0
                float audioSample = sampleBuffer.getSample (srcChannel, position); // get amplitude at sample position
                buffer.addSample (channel, sampleIndex, audioSample * voices[voiceIndex].velocity); // includes midi velocity, adds it to buffer (also now plays multi)
            }
            voices[voiceIndex].position += voices[voiceIndex].increment;
        }
    }

    // Reverb
    float currentReverb = state.getRawParameterValue ("reverb")->load() / 100; // getRawParameterValue returns datatype atomic<float> {wrapper in advanced CPP} which has helper function to get float
    reverbParams.wetLevel = currentReverb;
    reverbParams.dryLevel = 1.0f - currentReverb; // in float
    reverb.setParameters (reverbParams);
    if (buffer.getNumChannels() >= 2)
    { // stereo
        reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples()); // reminder that sampleBuffer refers to whole sample, and buffer refers to what is being worked on curently
        // buffer.getWritePointer gets a pointer to that specific channel
    }
    else if (buffer.getNumChannels() == 1)
    { // mono
        reverb.processMono (buffer.getWritePointer (0), buffer.getNumSamples());
    }
}

//==============================================================================
bool PluginProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
    juce::ignoreUnused (destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
    juce::ignoreUnused (data, sizeInBytes);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}

bool PluginProcessor::loadSample (const juce::File& file)
{
    juce::AudioFormatManager manager; // figures out how to open given file
    manager.registerBasicFormats(); // register formats from JUCE like WAV
    juce::AudioFormatReader* reader = manager.createReaderFor (file); // reads file
    if (reader == nullptr)
        return false;
    int numberOfChannels = static_cast<int> (reader->numChannels); // needs to be static cast because parsed as unsigned, but breaks audiobuffer
    int numberOfSamples = reader->lengthInSamples; // sample rate
    juce::AudioBuffer<float> newBuffer (numberOfChannels, numberOfSamples); // creates nw (temporary buffer) in heap
    reader->read (&newBuffer, 0, numberOfSamples, 0, true, true); // AudioBuffer<float>, buffer int startSampleInDestBuffer, int numSamples, int64 readerStartSample (aka long long), bool useReaderLeftChan, bool useReaderRightChan. Fills buffer with audio
    double sampleRate = reader->sampleRate;
    delete reader;
    juce::ScopedLock lock (sampleLock); // pauses the "sampler" AKA the plugin processor so that there is no conflicts
    for (unsigned int i = 0; i < voices.size(); i++)
    {
        voices[i].active = false; // clears activity from previous sample
        voices[i].position = 0.0; // stops previous sample playing from carrying over
    }
    sampleBuffer = std::move (newBuffer); // uploads sample buffer to plugin processor for use
    sourceSampleRate = sampleRate; // uploads sample rate
    sampleName = file.getFileName(); // gets file name
    return true; // immediately unpauses sample lock
};

juce::String PluginProcessor::getSampleName()
{
    return sampleName;
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterInt> ( // no copying and automatic out of scope reallocation. JUCE does not allow raw pointers to parse through this
        juce::ParameterID { "reverb", 1 },
        "Reverb",
        0,
        100,
        0));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "mono", 1 },
        "Mono",
        false));
    return layout;
}

juce::AudioProcessorValueTreeState& PluginProcessor::getAPVTS()
{
    return this->state;
}
