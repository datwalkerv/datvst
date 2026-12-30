# Kickstop, Endless Cry and Valkyrie Room

By datwalkerv. VST3 plugins for Apple Silicon Macs and 64-bit Windows.

- **Kickstop**: tempo-synced ducking (sidechain-style pumping without routing).
- **Endless Cry**: build-ups with one Intensity knob and seven styles, from soft to extreme.
- **Valkyrie Room**: reverb with separate early and late sections, six modes and nine presets.

## Build and install
### Mac
Needs the Xcode Command Line Tools and CMake (`brew install cmake`). The first configure downloads JUCE 9.0.7.

    cmake -B build
    cmake --build build -j8
    ctest --test-dir build --output-on-failure

The build copies the plugins to `~/Library/Audio/Plug-Ins/VST3`.

### Windows
Every push builds and tests the plugins on GitHub: open the latest run under Actions and download `Kickstop-Windows`, `EndlessCry-Windows` or `ValkyrieRoom-Windows`.
Unzip it and copy the `.vst3` folder to `C:\Program Files\Common Files\VST3`.

To build it yourself, install Visual Studio with the C++ workload and CMake:

    cmake -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

The plugins end up in `build\<name>_artefacts\Release\VST3`, where `<name>` is `Kickstop`, `EndlessCry` or `ValkyrieRoom`.

## FL Studio
First, Options > Manage plugins > Find installed plugins.

### Kickstop
1. Add Kickstop to the mixer track you want to duck (bass, pads), not the kick.
2. Press play. Pick a Length (1/4 for four-on-the-floor), a curve, and set Mix.
3. The arrows move the graph left or right by 1/16 of its width; Shift-click moves it by 1/256.

Ducking follows the song position, so audio passes through unchanged while the transport is stopped.
Double-click the knob to return to 100%.

### Endless Cry
1. Add Endless Cry to the master, a bus or a single track, and pick a style with the arrows:
   - Soft: Tears in the Air, Helium Sobbing. The bass fades out; the rest stays.
   - Medium: No Tissues, Face Melting Grief. A steep filter climbs until only the highs are left.
   - Hard: Slap in the Feels, Broken Heart. The same, with hiss and tones that keep rising.
   - Extreme: Drama Dynamite. The rising tones follow the knob.
2. Automate Intensity up through the build, then back to 0 on the drop.

At 0 the audio passes through unchanged, and echo and reverb tails are cut. It also works while the transport is stopped.
Double-click the knob to return to 0. The style values are in `Source/EndlessCry/Cry.h`.

### Valkyrie Room
1. Add Valkyrie Room to a track and set Mix, or put it on a send track with Mix at 100%.
2. Pick a preset with the arrows, then adjust. Picking another preset replaces every control, Mix included.
3. Depth goes from only early reverb (0%) to only late reverb (100%).
   - Early is a burst of echoes that stops after its Size, so long sizes sound gated. Send sets how much of it feeds the late reverb.
   - Late is the tail. Bass Mult and High Mult make the lows and highs last longer or shorter than Decay.
   - Cross sets how much each side spreads into the other.
4. Modes:
   - Longhouse: natural.
   - Mead Hall: large and smooth.
   - Shield Wall: bright and dense.
   - Stone Crypt: dark.
   - Fjord: huge and sparse.
   - Ragnarok: vast, dark and drifting.

Click a value to type it. Double-click a control to reset it. Changing the mode cuts the tail that is still ringing.
The mode and preset values are in `Source/ValkyrieRoom/Room.h`.

## Licence note
JUCE is AGPLv3 or commercial. Sharing the plugins means publishing their source or buying a JUCE licence.
