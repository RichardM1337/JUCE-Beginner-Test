#include "PluginEditor.h"
#include "PluginProcessor.h"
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
      )
{
    voices.resize (32);
}

PluginProcessor::~PluginProcessor()
{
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
            for (std::size_t i = 0; i < (voices.size()); i++)
            {
                if (voices[i].active == false)
                {
                    voiceIndex = i;
                    break; // find the specific voice that isn't playing
                }
            };
            if (voiceIndex < voices.size())
            { // if a voice is playing
                double semitones = note - 60;
                double pitchRatio = std::pow (2.0, semitones / 12.0); // this is the formula for equal changes in pitch where n is the number of semitones, since hz are logarithmic
                double sampleRateRatio = sourceSampleRate / getSampleRate(); // checks if ratio of sample rate is equal AKA finds playback speed
                double playbackSpeed = sampleRateRatio * pitchRatio; // the speed at which the sample is PROCESSED * the pitch to determine the speed of the sample
                voices[voiceIndex].position = 0.0;
                voices[voiceIndex].increment = playbackSpeed;
                voices[voiceIndex].velocity = velocity;
                voices[voiceIndex].active = true;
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
            if (position >= sampleBuffer.getNumSamples())
            { // if sample is over
                voices[voiceIndex].active = false;
                break;
            }
            for (int channel = 0; channel < buffer.getNumChannels(); channel++)
            {
                if (channel >= sampleBuffer.getNumChannels())
                    channel = 0;
                float audioSample = sampleBuffer.getSample (channel, position);
                buffer.addSample (channel, sampleIndex, audioSample * voices[voiceIndex].velocity);
            }
            voices[voiceIndex].position += voices[voiceIndex].increment;
        }
    }
    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // This is the place where you'd normally do the guts of your plugin's
    // audio processing...
    // Make sure to reset the state if your inner loop is processing
    // the samples and the outer loop is handling the channels.
    // Alternatively, you can process the samples with the channels
    // interleaved by keeping the same state.
    for (int channel = 0; channel < totalNumInputChannels; ++channel)
    {
        auto* channelData = buffer.getWritePointer (channel);
        juce::ignoreUnused (channelData);
        // ..do something to the data...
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
    int numberOfSamples = reader->lengthInSamples;
    juce::AudioBuffer<float> newBuffer (numberOfChannels, numberOfSamples);
    reader->read (&newBuffer, 0, numberOfSamples, 0, true, true); // AudioBuffer<float>, buffer int startSampleInDestBuffer, int numSamples, int64 readerStartSample (aka long long), bool useReaderLeftChan, bool useReaderRightChan
    delete reader;
    juce::ScopedLock lock (sampleLock);
    sampleName = file.getFileName();

    return true;
};

juce::String PluginProcessor::getSampleName()
{
    return sampleName;
}
