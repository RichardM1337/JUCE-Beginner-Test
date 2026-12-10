#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "juce_events/juce_events.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "juce_gui_extra/juce_gui_extra.h"

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), thumbnailCache (5), thumbnail (512, formatManager, thumbnailCache)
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

    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    addAndMakeVisible (loadButton);
    addAndMakeVisible (sampleLabel);
    addAndMakeVisible (keyboardComponent); // all of these passed by reference as children
    keyboardComponent.setKeyPressBaseOctave (4); // Changes the base note above which key-press-triggered notes are played. A key = Middle C
    setWantsKeyboardFocus (true);
    sampleLabel.setText (processorRef.getSampleName(), juce::dontSendNotification);
    sampleLabel.setJustificationType (juce::Justification::centred); // center element
    loadButton.onClick = [this]() { // docs make use of a "lambda function" aka a function that uses variables from the surrouding scope (in this case, this)
        loadButton.setEnabled (false);
        delete chooser; // deletes previous chooser if still in memory
        chooser = new juce::FileChooser ("LOAD WAV", juce::File {}, "*.wav;*.mp3", false, false, this); // dialogBoxTitle, empty file to fill, filepatternsallowed, useOSdialogBox bool, treatFilePackagesAsDirectories, pass ref from parent
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fileChooser) {
            juce::File file = chooser->getResult();
            if (file.existsAsFile())
            {
                processorRef.loadSample (file);
                sampleLabel.setText (processorRef.getSampleName(), juce::dontSendNotification);
                thumbnail.setSource (new juce::FileInputSource (file)); // since plugineditor contains everything visual, the thumbnail is generated when the file is submitted on the UI side
            }
            loadButton.setEnabled (true);
        });
    };

    //waveform thumbnail

    thumbnail.addChangeListener (this);

    setSize (1000, 1000); // must be at the end so taht all components are loaded before PluginEditor::resized is called
}
PluginEditor::~PluginEditor()
{
    delete chooser; // deletes the file chooser at plugin close
    chooser = nullptr; // resets the pointer so it doesn't point to anything
    thumbnail.removeChangeListener (this); // removes listener
    inspector.reset(); // resets GUI inspector
}

void PluginEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    auto area = getLocalBounds();
    g.setColour (juce::Colours::white);
    g.setFont (16.0f);
    auto helloWorld = juce::String ("Hello from ") + PRODUCT_NAME_WITHOUT_VERSION + " v" VERSION + " running in " + CMAKE_BUILD_TYPE;
    g.drawText (helloWorld, area.removeFromTop (150), juce::Justification::centred, false);
    juce::Rectangle<int> thumbnailBounds (10, 100, getWidth() - 20, getHeight() - 120);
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
    // layout the positions of your child components here
    auto area = getLocalBounds();
    area.removeFromBottom (50);
    loadButton.setBounds (100, 70, 200, 40);
    sampleLabel.setBounds (50, 120, 300, 30);
    inspectButton.setBounds (area.withSizeKeepingCentre (100, 50)); // relative to top left of window
    keyboardComponent.setBounds (area.removeFromBottom (80)); // away from bottom
}
