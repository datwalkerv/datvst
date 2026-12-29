# Kickstop

By datwalkerv.

Tempo-synced ducking (sidechain-style pumping without routing) as a VST3 for Apple Silicon Macs.

## Build and install
Needs the Xcode Command Line Tools and CMake (`brew install cmake`). The first configure downloads JUCE 9.0.7.

    cmake -B build
    cmake --build build -j8
    ctest --test-dir build --output-on-failure

The build copies the plugin to `~/Library/Audio/Plug-Ins/VST3/Kickstop.vst3`.

## FL Studio
1. Options > Manage plugins > Find installed plugins.
2. Add Kickstop to the mixer track you want to duck (bass, pads), not the kick.
3. Press play. Pick a Length (1/4 for four-on-the-floor), a curve, and set Mix.
4. The arrows move the graph left or right by 1/16 of its width; Shift-click moves it by 1/256.

Ducking follows the song position, so audio passes through unchanged while the transport is stopped.
Double-click the knob to return to 100%.

## Licence note
JUCE is AGPLv3 or commercial. Sharing the plugin means publishing its source or buying a JUCE licence.
