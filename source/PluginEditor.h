#pragma once

#include "BinaryData.h"
#include "PluginProcessor.h"
#include "juce_audio_processors/juce_audio_processors.h"
#include "melatonin_inspector/melatonin_inspector.h"
#include <juce_audio_utils/juce_audio_utils.h> // for midi keyboard
//==============================================================================
class PluginEditor : public juce::AudioProcessorEditor, juce::ChangeListener
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void updateThumbnail();
    void paintIfNoFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
    void paintIfFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds);
    void changeListenerCallback (juce::ChangeBroadcaster* source);

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    PluginProcessor& processorRef;
    std::unique_ptr<melatonin::Inspector> inspector;
    juce::TextButton inspectButton { "Inspect" };
    juce::TextButton loadButton { "Load WAV" };
    juce::Label sampleLabel;
    juce::AudioFormatManager formatManager; // needed for thumbnail to decode audio format
    juce::AudioThumbnailCache thumbnailCache; // must be listed first, keeps low res thumbnails
    juce::AudioThumbnail thumbnail;
    juce::MidiKeyboardComponent keyboardComponent { processorRef.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard }; // juce comes built in with a keyboard component
    juce::Slider reverbSlider;
    juce::AudioProcessorValueTreeState::SliderAttachment reverbSliderAttachment; // JUCE comes built in with attaching the APVTS directly to certain sliders;
    juce::FileChooser* chooser = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
