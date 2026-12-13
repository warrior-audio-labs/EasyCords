# EasyCords - Implementation Plan

This plan implements `docs/Module_Specs.md` exactly. That document is the single source of truth for chord data, ranges, defaults, DSP, MIDI behaviour, and file formats.

## Phase 1: Project Scaffold

1. Create plugin project directory `EasyCords/`.
2. Create `src/plugin.hpp`, `src/plugin.cpp`, `src/EasyCords.cpp`.
3. Create `res/EasyCords.svg` (panel layout, Phase 5).
4. Create `Makefile` following FD16/Tropic Step conventions.
5. Create `plugin.json` (plugin slug `EasyCords`, Warrior Audio Labs).
6. Verify `make -j4 RACK_DIR="$HOME/Rack-SDK"` compiles with an empty module.

## Phase 2: Chord Data Tables and Param Quantities

Chord data:

1. Define a `ChordDef` table entry: display name, semitone intervals array, note count.
2. Define all 27 chord types in 5 categories exactly as listed in `Module_Specs.md`, including interval values.
3. Lookup by category and index returning the table entry. Categories are 0-based internally (Fifths 0, Triads 1, 7th Chords 2, Extended Chords 3, Genre Presets 4) with 1-based user-facing names in menus and status text.

Param quantities, following FD16 patterns:

- `RootNoteQuantity`: underlying value is MIDI note 0–127. Display string is note name and octave using C4 = 60 (for example `C4`, `F#3`).
- `InversionQuantity`: labels Root, 1st inversion, 2nd inversion, 3rd inversion. Maximum value is set dynamically to `min(activeNoteCount - 1, 3)` whenever the chord selection changes or loads.
- `DetuneQuantity`: underlying knob position 0–1 with exponential taper displayed as total cents 0–100 (`cents = 100 × position²`, inverse on setDisplayValue). This gives fine control at low cents.
- Switches configured with named labels: Mode (Gate trigger, Continuous), Learn (Off, On), Bypass (Off, On), Output Mode (Polyphonic, Mono Root, Mono Step).

## Phase 3: Parameter and Port Registration

Register per `Module_Specs.md`:

1. Params (7): `ROOT_NOTE_PARAM`, `MODE_PARAM`, `LEARN_PARAM`, `INVERSION_PARAM`, `DETUNE_PARAM`, `BYPASS_PARAM`, `OUTPUT_MODE_PARAM` (appended last; older patches without it default to Polyphonic).
2. Physical inputs (2): `ROOT_CV_INPUT`, `GATE_INPUT`. There is no physical MIDI input. MIDI uses a `rack::midi::Port` member in the module.
3. Output (1): `POLY_OUTPUT`.
4. Light (1): `GATE_LIGHT`.
5. No Output Level parameter exists, by lock.

## Phase 4: Module State and DSP

State:

- Chord selection: `chordCategory`, `chordIndex` for the built-in selection; `userIntervals[8]`, `userNoteCount`, `hasUserChord`, `usingUserChord`.
- `inputSource` (CV / MIDI, default CV).
- `rack::midi::Port midiPort`; channel filter value with 0 representing Omni internally, default Channel 1.
- Held-note stack: `heldOrder[128]`, `heldCount`. Capture set: `captured[128]`, `capturedDistinctCount`.
- `lastRootMidi` float, retained root for Continuous MIDI mode and the initial CV root source.
- `learnActive` derived from the Learn switch in MIDI mode; previous Learn switch value for edge detection.
- Gate `SchmittTrigger` for CV mode.
- Processed status text for the widget, described in Phase 5.

MIDI polling:

- Drain MIDI messages from `midiPort` at the start of each `process()` call using the SDK copy/pop or step API verified against the SDK's MIDI examples during implementation. Do not allocate message storage in the audio thread beyond the SDK port's own buffers.
- Accept messages only from the selected channel, or all channels when Omni is selected. Handle note-on (including velocity-0 note-on as note-off) and note-off. Ignore all other messages.

Held-note stack rules:

- Note-on: remove any existing entry for that pitch, push it on top, set `lastRootMidi` to that pitch.
- Note-off: remove that pitch from the stack. If the stack is non-empty, root follows the new top pitch. If empty, retain `lastRootMidi` for Continuous mode.
- Starting Learn clears the stack and capture set. Completing or cancelling Learn clears the stack again; completion sets `lastRootMidi` to the lowest captured pitch.

Learn processing:

- Detect Learn switch edges from the previous sampled switch value. In CV mode, force the Learn parameter to Off, cancel any capture, and keep `learnActive` false.
- Rising edge in MIDI mode: clear stack and capture set, set `learnActive=true`.
- While active: record distinct pitches into `captured[]` regardless of note-offs.
- Falling edge completes capture per `Module_Specs.md`: zero pitches cancels with no chord change; otherwise sort captured pitches ascending by scanning 0–127, keep the lowest eight, compute intervals relative to the lowest, set `hasUserChord=true`, `usingUserChord=true`, reset Inversion to Root, clear the stack, and set `lastRootMidi` to the lowest captured pitch.

Root and chord DSP per sample:

1. Determine input source behaviour:
   - CV: root = clamp(Root Note knob + channel-1 Root CV voltage × 12, 0, 127), unpatched CV reads 0. Schmitt gate state from Gate Input channel 1.
   - MIDI: root from the held stack top, or `lastRootMidi` when the stack is empty. Gate condition for Gate trigger mode is `heldCount > 0`.
2. Determine sounding state: Bypass Off, Learn inactive, and (Mode Continuous or gate condition passes).
3. If not sounding, set poly output channel count to 0 and skip chord generation.
4. If sounding, get active intervals, apply rotation for the current inversion (clamped to the dynamic maximum; rotated intervals are sorted ascending, which matters for extended chords), add root, clamp each note to 0–127 allowing duplicates.
5. Apply detune: for `n > 1`, voice `i` offset cents = `totalCents × i / (n - 1)`, added as cents/100 to that voice's MIDI value. Clamp the detuned MIDI value to 0–127.
6. Convert each voice to volts `(midiValue - 60) / 12`, sanitize, write voices in ascending order, and set output channel count to the active note count.
7. Gate Light: brightness 1 while the gate condition passes in Gate trigger mode, else 0. It is off in Continuous mode.

Status text:

- `getStatusText()` on the module returns the current chord name and, while learning, the captured count. It is called only from the widget `step()`, never from `process()`.
- Active user chord text is `User Chord (N notes)` with correct singular/plural wording. Built-in text is the exact chord display name. In Mono Root/Mono Step output modes the chord-name text (built-in or user) carries the suffix ` [Mono Root]` / ` [Mono Step]`; Polyphonic text is unchanged.

## Phase 5: Widget and Panel Layout

1. `EasyCordsWidget` with screws at four corners.
2. Status display: subclass `ui::TextField` following Map23's `ReadOnlyTextField` exactly (locked text, `step()` reasserts locked text, text input ignored without consuming navigation). Placeholder `Current Chord`. The widget stores the field pointer and, in the widget `step()`, calls `setLockedText(module->getStatusText())` only when the text has changed.
3. Widget add order is the tab order: Chord Status field, Root Note, Root CV Input, Mode, Gate Input, Gate Light beside the gate input, Learn, Inversion, Detune/Spread, Bypass, Output Mode, Chord Output.
4. Panel: single column targeting approximately 20 HP, standard control sizes, status field wide enough for the longest chord name plus Learn progress text. SVG coordinates must match code positions. Record the final exact HP in `Module_Specs.md` after drawing.
5. No physical MIDI jack is drawn or added. No Output Level control exists.

## Phase 6: Context Menu

Standard Rack menu items in this order:

1. Input Source check list: CV, MIDI. Switching to CV cancels any Learn capture and forces the Learn parameter Off through the normal process guard.
2. MIDI Device submenu: None, then device names available when the submenu opens, from the SDK MIDI device enumeration. Selecting a device sets it on `midiPort`; selecting None disconnects it. Rebuild this submenu contents every time it opens; never cache device names.
3. MIDI Channel submenu: Omni, Channels 1–16. Check-mark reflects the port channel filter.
4. Reset module to defaults

Chord selection uses Rack's built-in Preset menu. There are no custom chord preset menu items: factory presets ship as `.vcvm` files (Phase 7) and user presets are saved with Rack's Save As.

Verify exact Rack MIDI SDK device enumeration and selection APIs against the SDK headers/examples in Phase 1 of implementation and use those calls; do not invent port APIs.

## Phase 7: JSON, Presets, and Reset

Patch JSON (`dataToJson` / `dataFromJson`):

- Custom keys: chord category, chord index, user-chord active flag, has-user-chord flag, user intervals array, user note count, input source.
- MIDI device and channel persisted with `midiPort.dataToJson()` / `fromJson()` helpers from the SDK.
- On load: clamp category/index/intervals/counts, derive inversion maximum from the active chord, clamp the Inversion parameter to that maximum, force Learn Off, clear held and capture stacks, and refresh status text via the widget.
- `onReset()`: set all parameters to locked defaults, selection to House: Minor 9th stab, clear user chord, Input Source CV, MIDI device None and channel 1, Learn Off, capture/held stacks cleared, last root C4.

Rack factory and user presets (`.vcvm`):

- Ship 27 factory preset files in `presets/EasyCords/<category>/`, one per built-in chord, with numeric filename prefixes for sort order (Rack strips the prefix for display). Each file is standard Rack module JSON (`plugin`, `model`, `version`, `params`, `data`) with default parameter values and module data containing only format version, chord category/index, and `usingUserChord: false`. Input Source, MIDI device/channel, and any learned user chord in memory are intentionally omitted so loading a factory preset only changes chord selection and panel defaults.
- User presets are saved by Rack's own Save As in its Preset menu as the complete module state. No custom preset save/load code, dialogs, or menu items exist in the module.
- Loading a preset goes through Rack's normal module load (params then `dataFromJson`), which clamps the inversion to the loaded chord's maximum. Factory presets save Root inversion.

## Phase 8: Debug and Stability Sweep

- No audio-thread allocations. MIDI messages are drained without keeping allocating containers in module state.
- Every parameter, CV result, preset value, and JSON value clamped before use.
- Held-note and capture arrays are fixed at 128 entries. Note stack operations are bounded scans with no allocation.
- Output sanitized every sample; channel count is set explicitly every sample in both sounding and non-sounding states.
- Root CV NaN/Inf inputs sanitize to 0 offset before use.
- Learn edge handling cannot stuck-capture: source switches and CV mode force Learn Off and clear capture.
- JSON and preset loads cannot crash on missing, mistyped, or out-of-range fields.
- Inversion maximum is recalculated on chord change, preset load, patch load, and reset before the parameter is next read for DSP.

## Phase 9: Accessibility Review

- Status field is a real `ui::TextField` subclass, tabbable, first in tab order, with locked text. Verify RackAccess lists it as a text field.
- Learn is a named Off/On switch. Its state is readable directly from the switch value, and progress detail is in the status field.
- Root Note displays note names, Inversion displays named positions with a chord-dependent maximum, Detune displays cents, and Mode displays Gate trigger/Continuous.
- Context-menu check lists show Input Source, MIDI device/channel, and chord selection.
- Panel layout groups controls in tab order down a single column. No control is hidden in any mode; inactive MIDI/CV controls remain present, named, and saved.
- All parameters are standard Rack params for MIDI-Map and ConFlyp.

## Phase 10: Compile and Test Build

1. `make -j4 RACK_DIR="$HOME/Rack-SDK"` - verify clean compile.
2. `make dist RACK_DIR="$HOME/Rack-SDK"` - create test build.
3. Package and install only with user permission. No build number in test-build filenames.

## Estimated Counts

- Parameters: 7 (Root Note, Mode, Learn, Inversion, Detune, Bypass, Output Mode)
- Physical inputs: 2 (Root CV, Gate). MIDI is a device port, not a physical input.
- Outputs: 1 (Chord Output; channel count depends on Output Mode). Lights: 1 (Gate).

## Files to Create

- `EasyCords/src/EasyCords.cpp` - module logic + widget
- `EasyCords/src/plugin.cpp` - plugin entry
- `EasyCords/src/plugin.hpp` - plugin header
- `EasyCords/res/EasyCords.svg` - panel layout
- `EasyCords/Makefile` - build file
- `EasyCords/plugin.json` - plugin manifest
- `EasyCords/presets/EasyCords/<category>/*.vcvm` - 27 Rack factory preset files

## Testing Checklist

- [ ] Module loads in VCV Rack without errors with defaults: House Minor 9th stab, C4, CV, Gate trigger, Learn Off, Root inversion, 0 cents, Bypass Off, Output Mode Polyphonic
- [ ] All 27 chord types produce the specified intervals in ascending voice order
- [ ] Root CV transposes at 12 semitones per volt, including negative CV, channel 1 only, no rounding, clamped 0–127
- [ ] Gate trigger mode with CV sounds only at or above 1 V; Continuous sounds regardless of gate
- [ ] MIDI playback follows last-note priority, held-stack release behaviour, Continuous latch, and Gate trigger held-note gating; Omni and single channel both work
- [ ] Changing Input Source, MIDI device, or MIDI channel clears held notes and cancels Learn; All Notes Off clears held notes; a disconnected device cannot leave stuck notes
- [ ] Root Note knob and Root CV are inactive in MIDI mode and resume in CV mode; Gate Input is inactive in MIDI mode
- [ ] Learn accumulates distinct pitches ignoring note-offs, preserves octave doublings, keeps lowest eight relative to the lowest pitch, allows one note, cancels on zero notes, suppresses output while active, and resets inversion
- [ ] User Chord item appears after capture, can be reselected after choosing a built-in, and is check-marked only while active
- [ ] Learn in CV mode is forced Off; switching to CV during Learn discards the capture
- [ ] Inversion rotation is correct for fifth, triad, 7th, extended, genre, and learned chords, with the dynamic maximum enforced
- [ ] Detune anchors the lowest voice and spreads upward to the specified total cents at 100% for chords of several sizes
- [ ] Bypass, gated-off, and Learn states set output channel count to 0 in every Output Mode; sounding states set channel count to the active note count (Polyphonic) or 1 (Mono Root/Mono Step); Mono Step advances only on gate rising edges and new-root note-ons, never on note-offs, held gates, bypass, or Learn
- [ ] Notes clamp to MIDI 127 with duplicates allowed at high roots
- [ ] Context menu Input Source, MIDI Device (None and available devices, rebuilt on open), and MIDI Channel (Omni and 1–16) all work and persist in patch JSON
- [ ] Rack Preset menu shows all 27 factory presets grouped by category, loading one selects only its chord (Input Source, MIDI settings, and any learned chord in memory unchanged), and Rack Save As user presets round-trip the full module state
- [ ] Patch JSON restores selection, learned chord, input source, and MIDI settings; reset restores all locked defaults
- [ ] RackAccess tabs in the locked order, reads the status text field, reads note-name roots and named switch positions, and reads Learn Off/On directly
- [ ] MIDI-Map can map all seven parameters and ConFlyp can target all parameters by name
