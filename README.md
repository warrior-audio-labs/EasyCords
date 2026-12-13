# EasyCords

This is Easy Chords, a VCV Rack  plugin. I made it because I wanted a way to do chords in VCV rack where I could select chords from a preset list of chords and chord types. This plugin is completely accessible with rack access and should be compatible to blind users using screen readers. It was vibe coded with AI, open code specifically. I am not a software developer and I do not claim to be. Feel free to enjoy the plugin. If you are a user, enjoy it and if there's any bugs or errors, please let me know. If you are a developer and feel that you can make a contribution to the plugin in any meaningful way, please feel free to submit your contributions for review. Thank you very much for reading and enjoy this plugin.

An accessible polyphonic chord generator for VCV Rack 2, built with
RackAccess compatibility first. It takes a root note — from the Root Note knob
plus 1V/oct CV, or from MIDI notes — and outputs a polyphonic pitch CV chord
based on a selected chord type. It is a focused, performable chord stab module
with preset chord types, inversions, detune spread, bypass, and MIDI Learn for
capturing your own chord voicings, designed for house, jazz, dub, garage, dub
techno, and other electronic music styles.

## Using EasyCords with VoiceOver and RackAccess

Tab order follows the panel, top to bottom:

1. **Current Chord** read-only status field — speaks the current chord name.
2. **Chord Output** — polyphonic pitch CV output (C4 = 0 V). In Polyphonic
   mode the channel count equals the chord note count while sounding; in Mono
   Root and Mono Step modes it is 1 channel. When bypassed, gated off, or
   learning, the channel count is 0.
3. **Root Note** knob — note number 0–127, default C4, spoken by note name and
   octave.
4. **Root CV Input** — 1V/oct pitch CV added to the knob (12 semitones per
   volt, negative CV included, no rounding).
5. **Mode** switch — Gate trigger (the chord sounds only at or above 1 V on
   the Gate Input, or while a MIDI note is held) or Continuous.
6. **Gate Input** — with a gate light showing the current gate state.
7. **Learn** switch — Off/On. Only operates in MIDI mode; forced Off in CV
   mode. While Learn is on, distinct MIDI pitches are accumulated (note-offs
   ignored); turning Learn off captures the lowest eight pitches relative to
   the lowest pitch as a user chord, resets Inversion to Root, and makes the
   user chord active.
8. **Inversion** selector — Root through 3rd inversion, limited to the
   inversions available for the current chord size; spoken by name.
9. **Detune/Spread** knob — 0–100 cents total spread, root-anchored upward
   across voices, spoken in cents. Knob only, no CV.
10. **Bypass** switch — On sets the output channel count to 0.
11. **Output Mode** switch — Polyphonic, Mono Root (root pitch only), or Mono
    Step (steps through chord tones on each gate trigger or new MIDI root).

There is no Output Level knob: EasyCords outputs pitch CV at unity, so
loudness is controlled downstream.

**Chord types** (27 built in, chosen from Rack’s preset menu under Factory
Presets, grouped by category; the current chord name is shown in the status
field): Perfect fifth; Major, Minor, Diminished, Augmented, Sus2, Sus4
triads; Major 7th, Minor 7th, Dominant 7th, Diminished 7th, and
Half-diminished 7th chords; Major/Minor/Dominant 9ths, 11ths, and 13ths; plus
genre presets — House (Minor 9th stab), Jazz (Dominant 13th), Dub (Minor 7th),
Garage (Major 9th), Dub Techno (Minor 11th), and Reggae (Dominant 7th).

**MIDI mode:** the Input Source (CV / MIDI) is a context-menu choice for the
whole module instance, default CV. In MIDI mode, choose the device and channel
(or Omni) in the context menu; the latest held MIDI note is the root with
last-note priority. A learned user chord stays active until another preset is
loaded — save it with Rack’s Save As in the Preset menu to reload it later.

## Controls reference

| Control | Range | Default | Spoken value |
|---|---|---|---|
| Root Note | MIDI note 0–127 | C4 | note name and octave |
| Mode | Gate trigger / Continuous | Gate trigger | mode label |
| Learn | Off / On | Off | On/Off (MIDI mode only) |
| Inversion | Root – 3rd inversion | Root | inversion name |
| Detune/Spread | 0–100 cents | 0 cents | cents |
| Bypass | Off / On | Off | On/Off |
| Output Mode | Polyphonic / Mono Root / Mono Step | Polyphonic | mode label |

## Ports

| Port | Type | Notes |
|---|---|---|
| Root CV Input | CV in | 1V/oct added to Root Note (inactive in MIDI mode) |
| Gate Input | CV in | ≥1 V sounds the chord in Gate trigger mode |
| Chord Output | polyphonic CV out | pitch CV, C4 = 0 V; channel count follows mode/state above |

## Building from source

Requirements: [VCV Rack](https://vcvrack.com/) 2.x and the
[Rack SDK](https://vcvrack.com/downloads/) for your platform, plus GNU Make and a
C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/EasyCords-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `v2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json`).

Design notes live in `docs/` (`Module_Specs.md`, `Accessibility_Notes.md`,
`Implementation_Plan.md`).

## Installation

Manual install: unzip the `.vcvplugin` package into Rack’s user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence

EasyCords is free software under the **GNU General Public License v3.0 or
later** (see the `LICENSE` file). Original implementation; no third-party code
or content is included.
