# Kickstop

By datwalkerv.

Tempo-synced ducking (sidechain-style pumping without routing) as a VST3 for Apple Silicon Macs and 64-bit Windows.

## Build and install
### Mac
Needs the Xcode Command Line Tools and CMake (`brew install cmake`). The first configure downloads JUCE 9.0.7.

    cmake -B build
    cmake --build build -j8
    ctest --test-dir build --output-on-failure

The build copies the plugin to `~/Library/Audio/Plug-Ins/VST3/Kickstop.vst3`.

### Windows
Every push builds and tests the plugin on GitHub: open the latest run under Actions and download `Kickstop-Windows`.
Unzip it and copy the `Kickstop.vst3` folder to `C:\Program Files\Common Files\VST3`.

To build it yourself, install Visual Studio with the C++ workload and CMake:

    cmake -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

The plugin ends up in `build\Kickstop_artefacts\Release\VST3`.

## FL Studio
1. Options > Manage plugins > Find installed plugins.
2. Add Kickstop to the mixer track you want to duck (bass, pads), not the kick.
3. Press play. Pick a Length (1/4 for four-on-the-floor), a curve, and set Mix.
4. The arrows move the graph left or right by 1/16 of its width; Shift-click moves it by 1/256.

Ducking follows the song position, so audio passes through unchanged while the transport is stopped.
Double-click the knob to return to 100%.

## Licence note
JUCE is AGPLv3 or commercial. Sharing the plugin means publishing its source or buying a JUCE licence.
