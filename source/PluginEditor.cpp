#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "juce_events/juce_events.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include "juce_gui_extra/juce_gui_extra.h"

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    // processorRef is a permanent reference to the processor that is built into JUCE

    addAndMakeVisible (inspectButton);

    // this chunk of code instantiates and opens the melatonin inspector
    inspectButton.onClick = [&] {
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
        juce::FileChooser* chooser = new juce::FileChooser ("LOAD WAV", juce::File {}, "*.wav;*.mp3", false); // dialogBoxTitle, empty file to fill, filepatternsallowed, useOSdialog box
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, chooser] (const juce::FileChooser& fileChooser) { // this makes use of another lambda function to bring in the processor and the chooser to get the file
            juce::File file = fileChooser.getResult();
            if (file.existsAsFile())
            {
                processorRef.loadSample (file);
                sampleLabel.setText (processorRef.getSampleName(), juce::dontSendNotification);
            }
            delete chooser;
        });
    };
    setSize (400, 220); // must be at the end so taht all components are loaded before PluginEditor::resized is called
}
PluginEditor::~PluginEditor()
{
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
}

void PluginEditor::resized()
{
    // layout the positions of your child components here
    auto area = getLocalBounds();
    area.removeFromBottom (50);
    loadButton.setBounds (100, 70, 200, 40);
    sampleLabel.setBounds (50, 120, 300, 30);
    inspectButton.setBounds (getLocalBounds().withSizeKeepingCentre (100, 50));
    inspectButton.setBounds (area.withSizeKeepingCentre (100, 50)); // relative to top left of window
    keyboardComponent.setBounds (area.removeFromBottom (80)); // away from bottom
}
