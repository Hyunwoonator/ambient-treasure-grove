# Ambient Treasure Grove

**[Website and demos](https://hyunwoonator.github.io/ambient-treasure-grove/)** · **[Download v1.1.0](https://github.com/Hyunwoonator/ambient-treasure-grove/releases/latest)**

A Frutiger Aero ambient soundscape generator: an AU, VST3 and Standalone instrument built with JUCE 8.
Everything is synthesized, so the plugin ships no samples.

## Sounds

| Section | Voices |
|---|---|
| **Pad Garden** | Skyline Choir (airy "ahh" formant choir), Aurora Glass (beating glassy sines), Bubble Lounge (warm FM), Cirrus Strings, Vista Haze (pitched breath), Lagoon Swell (underwater filter swell) |
| **Melody Spring** | Aero Keys (DX7-style FM tine piano), Aqua Glock, Bamboo Marimba, Dewdrop Kalimba, Coral Steel, Breeze Harp |
| **Nature Layers** | Crystal Bells, Breeze Chimes (wind chimes + harp gliss), Morning Meadow (birdsong + breeze), Lens Flare (high twinkles panned wide + swooshes) |
| **Water macro** | Faucet drips, bubble bursts, babbling brook bed |
| **Glass FX** | Light chorus, ping-pong delay (dotted 1/8 at host tempo), octave-up shimmer reverb, high-shelf "gloss" |

**Harmony:** Major or Lydian only. Chords are maj7, add9 or sus2 on diatonic roots, with slow voice-led changes.

**Chord Path** sets how the chords move:
- **Drift:** wanders on its own; Motion sets the pace.
- **Sequence:** loops four steps chosen from a 9-chord menu, with Skip for shorter loops. Each chord lasts 1 to 16 bars, and the loop locks to Logic's bar lines while the transport plays.
- **Hold:** freezes the current chord.

Changing the Melody Spring voice plays a short phrase with the new sound so you hear it right away.

**Macros**
- **Density:** note rate and layer activity. Above about 55% it adds a doubled top pad note.
- **Gloss:** high-shelf boost, shimmer amount, bell level and FM brightness, reverb damping.
- **Space:** reverb size, decay and mix, and delay feedback.
- **Motion:** chord-change rate, pad LFOs, stereo drift, chime gusts and harp gliss chance.
- **Water:** drips, then a second faucet, then bubbles and the brook.

**Dice:** randomizes key, scale (Major or Lydian only), pad, melody voice and macros.

**MIDI:** notes play the current melody voice. With **Free Run** off, the grove grows only while a note is held, and the lowest held note sets the key.

**Presets:** Aqua Lobby, Vista Sunrise, Bubble Bath, Meadow Desktop, Glass Atrium, Aurora Screensaver.

## Build (macOS)

```bash
git submodule update --init --depth 1   # fetches JUCE 8.0.4 into libs/JUCE (or clone with --recursive)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The build produces a universal (arm64 + x86_64) binary and copies the plugin to `~/Library/Audio/Plug-Ins/Components` and `~/Library/Audio/Plug-Ins/VST3`.
To check the AU, run `auval -v aumu Atgv Tgrv`.

### Standalone app

The build also produces `build/AmbientTreasureGrove_artefacts/Release/Standalone/Ambient Treasure Grove.app`. To install it:

```bash
ditto "build/AmbientTreasureGrove_artefacts/Release/Standalone/Ambient Treasure Grove.app" "/Applications/Ambient Treasure Grove.app"
codesign --force --deep -s - "/Applications/Ambient Treasure Grove.app"
```

The app icon is `resources/icon.png`. It is drawn with the plugin's own Aero code, and you can re-render it with:

```bash
cmake -S . -B build -DATG_BUILD_TOOLS=ON && cmake --build build --target IconRender
build/IconRender_artefacts/Release/IconRender resources/icon.png
```

## Layout

- `Source/dsp/`: a pure C++ engine with no JUCE dependency.
  - `Engine.*`: the scheduler, harmony and voices.
  - `Effects.h`: the FX chain.
  - `DspCore.h`: filters and utilities.
- `Source/Parameters.h`: parameter IDs, sound names and factory presets.
- `Source/ui/AeroLookAndFeel.*`: glossy orb knobs, glass panels and pill controls.
- `Source/PluginEditor.*`: animated sky, bubbles and aurora ribbons, plus the "Now Blooming" display.

## License

AGPLv3: see [LICENSE](LICENSE). This matches the open-source license of the [JUCE framework](https://juce.com) the plugin is built on.
