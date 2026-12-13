# EasyCords - Module Specifications

## Module Identity

- **Plugin:** EasyCords
- **Brand:** Warrior Audio Labs
- **Module slug:** EasyCords
- **Model:** EasyCords
- **Panel size:** Single-column panel, target approximately 20 HP. Standard VCV control sizes only. Final exact HP is recorded after the SVG layout is drawn.
- **Status:** Design locked through documentation review. Not yet implemented.

## Chord Types (27 total, 5 categories)

Chord selection is a context-menu state, not a panel parameter. The current chord is always exclusive: either one built-in type or the learned user chord.

### Category 1: Fifths (2 notes)
1. Perfect fifth — root, +7 semitones

### Category 2: Triads (3 notes)
2. Major — root, +4, +7
3. Minor — root, +3, +7
4. Diminished — root, +3, +6
5. Augmented — root, +4, +8
6. Sus2 — root, +2, +7
7. Sus4 — root, +5, +7

### Category 3: 7th Chords (4 notes)
8. Major 7th — root, +4, +7, +11
9. Minor 7th — root, +3, +7, +10
10. Dominant 7th — root, +4, +7, +10
11. Diminished 7th — root, +3, +6, +9
12. Half-diminished 7th — root, +3, +6, +10

### Category 4: Extended Chords (5–7 notes)
13. Major 9th — root, +4, +7, +11, +14
14. Minor 9th — root, +3, +7, +10, +14
15. Dominant 9th — root, +4, +7, +10, +14
16. Major 11th — root, +4, +7, +11, +14, +17
17. Minor 11th — root, +3, +7, +10, +14, +17
18. Dominant 11th — root, +4, +7, +10, +14, +17
19. Major 13th — root, +4, +7, +11, +14, +17, +21
20. Minor 13th — root, +3, +7, +10, +14, +17, +21
21. Dominant 13th — root, +4, +7, +10, +14, +17, +21

### Category 5: Genre Presets
22. House: Minor 9th stab — root, +3, +7, +10, +14 (5 notes)
23. Jazz: Dominant 13th — root, +4, +7, +10, +14, +17, +21 (7 notes)
24. Dub: Minor 7th — root, +3, +7, +10 (4 notes)
25. Garage: Major 9th — root, +4, +7, +11, +14 (5 notes)
26. Dub Techno: Minor 11th — root, +3, +7, +10, +14, +17 (6 notes)
27. Reggae: Dominant 7th — root, +4, +7, +10 (4 notes)

Items 22–27 duplicate standard chord types by pitch but are distinct named selections for genre recognition and status display.

## Parameter IDs

Real-unit readouts are used wherever a meaningful unit exists.

| Param ID | Type | Range (displayed) | Default | Name | Description |
|---|---|---|---|---|---|
| `ROOT_NOTE_PARAM` | RoundBlackSnapKnob | MIDI 0–127, displayed as note name/octave | C4 (60) | Root Note | Root note in CV mode. Inactive in MIDI mode. |
| `MODE_PARAM` | CKSS | Gate trigger / Continuous | Gate trigger | Mode | Gate trigger only sounds while the gate condition passes. Continuous always sounds unless bypassed or learning. |
| `LEARN_PARAM` | CKSS | Off / On | Off | Learn | Toggle Learn capture. MIDI mode only; forced Off in CV mode. |
| `INVERSION_PARAM` | RoundBlackSnapKnob | Root to 3rd inversion, maximum depends on chord size | Root | Inversion | Chord rotation. Maximum is note count minus 1, capped at 3rd. |
| `DETUNE_PARAM` | RoundBlackKnob | 0 to 100 cents total spread, exponential taper | 0 cents | Detune/Spread | Root-anchored upward spread across voices. No CV. |
| `BYPASS_PARAM` | CKSS | Off / On | Off | Bypass | On sets the output channel count to 0. |
| `OUTPUT_MODE_PARAM` | CKSSThree | Polyphonic / Mono Root / Mono Step | Polyphonic | Output Mode | Appended parameter (after Bypass; existing patches default to Polyphonic). Selects channel count and pitch selection of the Chord Output jack. |

There is no Output Level parameter, by decision. EasyCords outputs pitch CV only, so loudness is controlled downstream.

## Input IDs

Physical Rack inputs only. MIDI input is handled by a Rack MIDI device port in the module, not by a cable port, so there is no physical MIDI input jack and no MIDI input enum widget.

| Input ID | Name |
|---|---|
| `ROOT_CV_INPUT` | Root CV Input |
| `GATE_INPUT` | Gate Input |

## Output IDs

| Output ID | Name |
|---|---|
| `POLY_OUTPUT` | Chord Output |

## Light IDs

| Light ID | Name | Behaviour |
|---|---|---|
| `GATE_LIGHT` | Gate Light | On while the gate condition passes in Gate trigger mode; off in Continuous mode. |

## Read-Only Chord Status Display

- A tabbable read-only `ui::TextField` following the Map23 `ReadOnlyTextField` pattern. Custom-drawn canvas text must not be used, because it is not reliably readable by VoiceOver.
- The field is first in tab order.
- Text shows the current chord name, for example `Minor 7th`, `House: Minor 9th stab`, or `User Chord (5 notes)`. In Mono Root or Mono Step output modes the chord name carries the suffix ` [Mono Root]` or ` [Mono Step]`; in Polyphonic mode the text is exactly the chord name. Learn progress text is unchanged by Output Mode.
- While Learn is active, the text also shows Learn progress, including the number of distinct notes captured so far.
- The widget updates its locked text from module state in `step()` only when the text changes.

## Input Source and MIDI Settings (Context Menu Only)

**Input Source** — CV / MIDI check list, default CV. Saved in patch JSON. Factory preset files omit it, so loading a factory preset leaves the current Input Source unchanged.

When CV:

- Root Note knob, Root CV Input, Gate Input, and Mode selector are active.
- MIDI playback and Learn are inactive. Learn is forced Off.

When MIDI:

- The selected MIDI device and channel provide both playback notes and Learn capture.
- Root Note knob and Root CV Input are inactive; their values are retained and become active again when switching back to CV.
- Gate Input is inactive. The Mode selector gate condition comes from held MIDI notes instead.

**MIDI Device** menu:

- None (default), plus the devices available each time the menu is opened. The module uses a Rack MIDI port; device and channel persistence uses the SDK port JSON helpers.
- If no device is selected or the selected device is disconnected, MIDI playback and Learn are inactive.
- Changing Input Source, MIDI device, or MIDI channel clears held notes and cancels any Learn capture. If the selected device disconnects while notes are held, held notes are cleared so nothing sticks.

**MIDI Channel** menu:

- Omni (default selection remains Channel 1 on a new module), plus Channels 1–16. Omni accepts notes on all channels from the selected device. Default Channel 1.
- Velocity and sustain pedal are ignored. All Notes Off and All Sound Off clear held notes, as described under MIDI Playback.

## MIDI Playback Note Handling

- The module tracks held notes on the selected MIDI channel (or all channels in Omni) as a stack.
- The most recently pressed held note is the root (last-note priority). Releasing it while an earlier note remains held returns the root to that earlier note.
- **Continuous mode:** note-offs never silence the chord. When all notes are released, the last root is retained.
- **Gate trigger mode:** the chord sounds only while at least one eligible note is held.
- Duplicate note-ons for an already held pitch move that pitch to the top of the stack without duplicating it.
- All Notes Off (CC 123) and All Sound Off (CC 120) clear the held-note stack without disturbing an active Learn capture.

## MIDI Learn

Learn is a toggle switch parameter, Off by default. It operates only in MIDI mode.

- Turning Learn on starts capture and clears the held-note stack and any previously accumulated capture notes.
- While Learn is active, exact note pitches received on the selected MIDI channel are accumulated. Note-offs are ignored, so notes may be played in any order and released before capture ends. Exact duplicate pitches are counted once. Octave doublings are preserved as separate pitches.
- Chord output channel count is 0 while Learn is active.
- Turning Learn off completes capture:
  - Zero accumulated pitches: capture is cancelled with no chord change.
  - One or more pitches: pitches are sorted ascending. If more than eight distinct pitches were accumulated, the lowest eight are kept. The lowest kept pitch becomes the root, and intervals are the other kept pitches minus that root. The learned chord becomes the active selection, inversion resets to Root, the held-note stack is cleared, and the retained MIDI root becomes the lowest captured pitch.
- Switching Input Source to CV during Learn cancels capture, discards accumulated notes, and forces Learn Off. Toggling Learn on in CV mode has no effect and the switch is returned to Off.
- After a chord has been learned or loaded, a **User Chord** context-menu item remains available so the learned chord can be reselected after choosing a built-in type. It is check-marked only while the user chord is active.

## Root Note Processing (CV Mode)

1. Read the Root Note knob as a MIDI note value from 0 to 127. Its quantity displays the note name and octave, with MIDI 60 displayed as C4.
2. If a Root CV cable is patched, read channel 1 only. The semitone offset is `voltage × 12` for 1V/oct pitch. Negative voltages transpose down and positive voltages transpose up. An unpatched input contributes 0.
3. Add the offset without rounding, preserving glide and continuous CV.
4. Clamp the resulting root to MIDI 0–127.

## Chord Generation

1. Obtain the active interval list: the selected built-in chord, or the learned user chord when active.
2. Apply inversion by rotation. For inversion `k`, the first `k` intervals move up one octave, and the rotated intervals are then sorted ascending. Sorting matters for extended chords, whose intervals already exceed one octave. Root position is unchanged. Example major triad `[0, 4, 7]`: 1st inversion is `[4, 7, 12]`, 2nd is `[7, 12, 16]`. Example Minor 9th `[0, 3, 7, 10, 14]` in 3rd inversion is `[10, 12, 14, 15, 19]`.
3. The inversion parameter maximum is `min(noteCount - 1, 3)`. Loading a factory preset applies its saved inversion (Root in all factory files), clamped to the new maximum.
4. Add the final root to each rotated interval.
5. Clamp each resulting note to MIDI 0–127. Duplicate pitches created by clamping are allowed and the voice count is unchanged.
6. Apply detune in cents per voice (see Detune below), then convert each final MIDI pitch value to volts as `(midiValue - 60) / 12`, so C4 is 0 V.
7. Sanitize every output voltage.

## Gate, Bypass, Learn, and Output Channel Count

The chord is sounding only when all of the following are true: Bypass is Off, Learn is inactive, and either Mode is Continuous or the gate condition passes.

- Gate condition in CV mode: Gate Input channel 1 is at or above 1 V, evaluated with a Schmitt trigger to avoid chatter.
- Gate condition in MIDI mode: at least one eligible MIDI note is held.
- While sounding, output channel count equals the active chord's note count. Voices are in ascending chord order after inversion, before detune offsets are applied in volts.
- When not sounding, output channel count is 0. Inactive voices are absent rather than held at 0 V, so downstream polyphonic inputs receive no voices.
- The Gate Light follows the gate condition in Gate trigger mode in both input modes. It is off in Continuous mode.

Output Mode (locked; switch on the existing Chord Output jack, ID unchanged):

- **Polyphonic:** exactly as above. While sounding, channel count equals note count; each channel carries that voice's pitch (ascending order after inversion, detune offset per voice).
- **Mono Root:** while sounding, channel count is 1 carrying the root pitch — identical to polyphonic channel 1, including detune anchoring (voice 1 is exactly in tune, so detune has no effect in this mode). When not sounding, channel count is 0.
- **Mono Step:** while sounding, channel count is 1 carrying the chord tone at the current step index, identical in pitch to that voice in Polyphonic mode (same inversion rotation and same per-voice detune offset). When not sounding, channel count is 0. This is gate-stepped chord tones for a single monophonic oscillator, not a timed arpeggiator.
- Step advance (CV source): on each rising edge of the Gate Input, the current step tone sounds for that gate and the index then advances by one (wrapping at the chord size) for the next gate — first gate plays the root. Works in both Mode positions (in Continuous mode the gate purely steps while the tone sustains). No advance while the gate is held, and no advance on edges received while Bypass is on or Learn is active.
- Step advance (MIDI source): each new note-on that becomes the current last-priority root advances the index after that note (first such note plays the root tone). Note-offs never advance it; they only retune the root by last-note priority. No advance while Learn is active.
- Step index state: runtime only, not saved in patches. Starts at 0 (root) on patch load and module reset, survives chord, root, and Output Mode changes, and is taken modulo the current chord size whenever the chord changes. Changing Output Mode never resets the index.
- Not sounding always means channel count 0 in every Output Mode (bypassed, learning, or gate condition failing in Gate trigger mode).

## Detune/Spread

- Displayed range is 0 to 100 cents total spread, default 0, with exponential taper. There is no CV for detune.
- The lowest voice is anchored exactly in tune.
- For `n > 1` notes, voice `i` (0-based, ascending order) is offset upward by `totalCents × i / (n - 1)` cents. The highest voice receives the full spread.
- For a single-note chord, detune has no effect.

## Presets (Rack Built-in Preset Menu)

Chord selection uses VCV Rack's built-in module Preset menu. There is no custom chord preset menu, and no custom Save/Load chord preset items.

- **Factory Presets** ship as `.vcvm` files in `presets/EasyCords/<category>/` inside the plugin package: one file per built-in chord type (27 total), grouped in Fifths, Triads, 7th Chords, Extended Chords, and Genre Presets subdirectory names. Rack sorts entries and strips leading numeric filename prefixes for display. Each factory preset file contains default parameter values plus module data with only `formatVersion`, `chordCategory`, `chordIndex`, and `usingUserChord: false`, so loading one selects that chord without changing Input Source, MIDI device/channel, or a learned user chord retained in memory.
- **User Presets** are created with Rack's own Save As in the Preset menu, which writes the full module state (params plus module JSON, including a learned user chord when active) as a `.vcvm` file under User Presets in the same menu. Rack handles loading, history, and file dialogs.
- Loading any preset applies inversion saved in that preset, clamped to the chord's dynamic maximum. It does not reset inversion to Root; only selecting a built-in chord through a factory preset file with Root inversion saved, or relearning, changes inversion away from a saved value by loading that preset's state. Factory presets save Root inversion.

## JSON Save/Load (Patch)

Parameter values are saved by Rack automatically. Custom state saved by the module:

- Current chord selection (built-in category/index, or user-chord active flag)
- Learned user chord intervals and note count, retained even while a built-in chord is selected
- Input Source
- MIDI device and channel, through the Rack MIDI port JSON helpers

On patch load: validate and clamp all custom values, set the inversion maximum for the loaded chord and clamp inversion, initialize Learn Off, clear capture and held-note stacks, and refresh the status field from module state. On reset: restore every locked default, clear the learned user chord, disconnect the MIDI device selection to None, set MIDI channel to 1, set Input Source to CV, and clear capture state.

## Context Menu

Menu order:

1. Input Source check list (CV / MIDI)
2. MIDI Device submenu (None, then available devices)
3. MIDI Channel submenu (Omni, Channels 1–16)
4. Reset module to defaults

Rack's built-in Preset menu (above these module items) provides Factory Presets and User Presets for chord selection. There are no custom chord preset menu items.

## Defaults

- Chord: House: Minor 9th stab (Genre Presets, first item)
- Root Note: C4 (MIDI 60)
- Input Source: CV
- MIDI Device: None. MIDI Channel: 1
- Mode: Gate trigger
- Learn: Off. No user chord captured
- Inversion: Root
- Detune: 0 cents
- Bypass: Off
- Output Mode: Polyphonic

## Accessibility (RackAccess)

- Standard Rack widgets, params, ports, and menus only for controls. The status display is a read-only `ui::TextField` subclass following Map23, not free-drawn canvas text.
- Explicit names throughout. Root Note displays note names, Inversion displays inversion names, Detune displays cents, and switches display Off/On or their named positions.
- Tab order: Chord Status text field, Root Note, Root CV Input, Mode, Gate Input, Learn, Inversion, Detune/Spread, Bypass, Output Mode, Chord Output.
- Chord type changes through Rack's built-in Preset menu (Factory Presets and User Presets). The current selection is mirrored in the tabbable status field.
- Learn state is a named toggle switch value plus status-field progress text. No speech announcements are promised beyond standard parameter and text-field reading.
- All parameters are MIDI-mappable via MIDI-Map and ConFlyp-compatible.
- No hidden menus for performance controls; Input Source, device, and channel are setup state.

## Not Included (Out of Scope)

- Output level control (pitch CV is output at unity)
- A physical MIDI input port
- Timed arpeggiation, strum, or randomize (Mono Step is gate-stepped chord tones, not a timed arpeggiator)
- Velocity per voice, sustain-pedal handling, or MIDI controller handling beyond note on/off and All Notes Off
- Audio output, gate output, or velocity output
- Naming learned chords beyond the generic User Chord status and its preset filename
