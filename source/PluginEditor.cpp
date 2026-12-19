#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "juce_events/juce_events.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "juce_gui_extra/juce_gui_extra.h"

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), thumbnailCache (5), thumbnail (512, formatManager, thumbnailCache), reverbSliderAttachment (processorRef.getAPVTS(), "reverb", reverbSlider), monoButtonAttachment (processorRef.getAPVTS(), "mono", monoButton)
{
    // processorRef is a permanent reference to the processor that is built into JUCE
    formatManager.registerBasicFormats();
    addAndMakeVisible (inspectButton);

    // this chunk of code instantiates and opens the melatonin inspector
    inspectButton.onClick = [this] {
        if (!inspector)
        {
            inspector = std::make_unique<melatonin::Inspector> (*this);
            inspector->onClose = [this]() { inspector.reset(); };
        }

        inspector->setVisible (true);
    };

    addAndMakeVisible (loadButton);
    addAndMakeVisible (sampleLabel);
    addAndMakeVisible (keyboardComponent); // all of these passed by reference as children
    keyboardComponent.setKeyPressBaseOctave (4); // Changes the base note above which key-press-triggered notes are played. A key = Middle C
    setWantsKeyboardFocus (true);
    sampleLabel.setText (processorRef.getSampleName(), juce::dontSendNotification);
    sampleLabel.setJustificationType (juce::Justification::centred); // center element
    loadButton.onClick = [this]() { // docs make use of a "lambda function" aka a function that uses variables from the surrouding scope (in this case, this)
        loadButton.setEnabled (false);
        chooser = std::make_unique<juce::FileChooser> (
            "LOAD WAV",
            juce::File {},
            "*.wav;*.mp3",
            true); // dialogBoxTitle, empty file to fill, filepatternsallowed, useOSdialogBox bool, treatFilePackagesAsDirectories, pass ref from parent
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser&) {
            juce::File file = chooser->getResult();
            if (file.existsAsFile())
            {
                processorRef.loadSample (file);
                sampleLabel.setText (processorRef.getSampleName(), juce::dontSendNotification);
                thumbnail.setSource (new juce::FileInputSource (file)); // since plugineditor contains everything visual, the thumbnail is generated when the file is submitted on the UI side
            }
            loadButton.setEnabled (true);
            chooser.reset(); // deletes the file chooser at plugin close
        });
    };

    //waveform thumbnail

    thumbnail.addChangeListener (this);
    reverbSlider.setSliderStyle (juce::Slider::SliderStyle::LinearHorizontal);
    reverbSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 45, 25);
    addAndMakeVisible (reverbSlider);
    addAndMakeVisible (monoButton);
    setSize (500, 400); // must be at the end so that all components are loaded before PluginEditor::resized is called
}
PluginEditor::~PluginEditor()
{
    chooser.reset(); // deletes the file chooser at plugin close
    /* I am aware that uniqueptr would allow me to not have to deallocate the pointer and destroy memory here, but I'm using this to demonstrate learning */
    thumbnail.removeChangeListener (this); // removes listener
    inspector.reset(); // resets GUI inspector
}

void PluginEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (16.0f);
    juce::Rectangle<int> thumbnailBounds (10, 100, getWidth() - 20, getHeight() - 210); // spans width of plugin but makes room for the keyboard and the "top row"
    if (thumbnail.getNumChannels() == 0) // if no file
        paintIfNoFileLoaded (g, thumbnailBounds);
    else
        paintIfFileLoaded (g, thumbnailBounds);
}
// the two functions here are specifically for use in the above paint function in order to paint thumbnail
void PluginEditor::paintIfNoFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    g.setColour (juce::Colours::darkgrey);
    g.fillRect (thumbnailBounds);
    g.setColour (juce::Colours::white);
    g.drawFittedText ("No File Loaded", thumbnailBounds, juce::Justification::centred, 1);
}

void PluginEditor::paintIfFileLoaded (juce::Graphics& g, const juce::Rectangle<int>& thumbnailBounds)
{
    g.setColour (juce::Colours::darkgrey);
    g.fillRect (thumbnailBounds);
    g.setColour (juce::Colours::red);
    thumbnail.drawChannels (g, thumbnailBounds, 0.0, thumbnail.getTotalLength(), 1.0f);
}

void PluginEditor::changeListenerCallback (juce::ChangeBroadcaster* source) // this was made in order to change thumbnail
{ // param = pointer to object
    if (source == &thumbnail) // if the object that calls this is a thumbnail. The thumbnail object inherently calls listener change as built in from JUCE
        repaint(); //  calls audiothumbnail repaint
} // this is only possible because in JUCE, the AudioThumbnail is a class of ChangeBroadcaster, which calls specific Listener functions when they are changed. Other children of that class also need to be updated live

void PluginEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    auto topRow = area.removeFromTop (40);
    loadButton.setBounds (topRow.removeFromLeft (130));
    topRow.removeFromLeft (15);
    reverbSlider.setBounds (topRow.removeFromLeft (180));
    inspectButton.setBounds (topRow.removeFromRight (90));
    topRow.removeFromRight (10);
    monoButton.setBounds (topRow.removeFromRight (80));
    sampleLabel.setBounds (area.removeFromTop (35).withTrimmedTop (5));
    keyboardComponent.setBounds (area.removeFromBottom (80));
    // all positioning commands can be chained together in dot notation
}
