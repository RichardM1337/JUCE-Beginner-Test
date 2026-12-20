# Sample JUCE Project

Cloned from the [official Pamplejuce documentation](https://melatonin.dev/manuals/pamplejuce/how-does-this-all-work/).

Built in: JUCE, C++23, CPM, CMake, and Ninja.

## This project

This is a sample project for demonstration of C++ applications within the realm of audio technology. As such, it is buggy and features many problems and missing features.

Its intended purpose is to be a basic and functionally coded sampling project. Loading in a WAV file allows it to be playable by pitch. The plugin also comes with a reverb slider, a mono toggle, and an element inspector.

## Commands

To run the project, you have to build it in cmake first.

`cmake -B build -G Ninja
cmake --build build --config Release` <-- You can include the parallel flag here if you want.

I highly recommend using the Ninja generator for the project, but if you use something else, just replace the text after `-G` with whatever you use.

In order to access the application, all builds are under `./build/squawkBox_artefacts/Release`.

If you choose to open it standalone, you can find that in `./build/squawkBox_artefacts/Release/Standalone/squawkBox`. Otherwise, it comes built in VST3, CLAP, AAX, and AU. They can be found in their respective folders. For example, VST3 can be found in `./build/squawkBox_artefacts/Release/VST3/squawkBox.vst3`.

## AI Disclosure

For the project, I used artificial intelligence for the following procedures:

- Mathematical explanations of audio engineering, including the formula of pitch range (2^(r/12)) and other calculations for sample rates.
- Explanations of code in JUCE, especially in default library arguments and code I was sourcing from elsewhere.
- Explanations of topics not yet explained in class but that were necessary in building a program (Lambda functions, unique pointers, the auto class).
- Troubleshooting certain quirks with JUCE:
  1. I consulted AI after I realized that the fileManager in JUCE does not accept MP3 built in, and I had to modify it for that change.
  2. I consulted AI in creating a Github workflow to build an AU file in Github Actions, since that filetype is proprietary (requires Xcode) and I am not working on a Mac.
  3. I consulted AI with troubleshooting GUI elements

## Sources

Throughout the project, I consulted various videos and documentation in order to get the exact result I needed. I consulted the docs for the [file uploading](https://juce.com/tutorials/tutorial_audio_thumbnail/) and [waveform thumbnail process](https://github.com/juce-framework/JUCE/blob/master/modules/juce_audio_utils/gui/juce_AudioVisualiserComponent.h). I also used the documentation for [playing sound files](https://juce.com/tutorials/tutorial_playing_sound_files/).

[This YouTube tutorial](https://www.youtube.com/watch?v=vWAJo30fizQ) assisted me in the waveform process, and [this YouTube tutorial](https://www.youtube.com/watch?v=JieJUxFcAXk) provided explanation on the slider class. Overall, I consulted [The Audio Programmer](https://www.youtube.com/@TheAudioProgrammer) heavily on this project.

When testing, I used [this website](https://freewavesamples.com/alesis-fusion-nylon-string-guitar-c4) for free audio samples to play.

## YouTube Demonstrations

[Intro to Project and Demonstration](https://youtu.be/1lddEwUxDbE).

The Explanation of Code video is too long for YouTube processing, but I can send it in another way if necessary.
