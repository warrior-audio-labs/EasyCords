# EasyCords - Project Goals and Constraints

## Goals

1. **RackAccess compatibility is first and foremost.** Every design decision must work with VoiceOver and standard Rack keyboard navigation.
2. **Accessibility, stability, reliability, and cross-machine compatibility** are required for every feature.
3. **Do not make changes that reduce accessibility, stability, or cross-machine compatibility.**
4. **Standard VCV widgets, params, ports, menus only** for controls. The chord status display is a read-only `ui::TextField` following the Map23 pattern so VoiceOver can read it. No free-drawn canvas text as the only status.
5. **Give params, ports, and menu items clear, specific names**, with real-unit readouts wherever a meaningful unit exists.
6. **Group related controls sensibly.** Keep functional groups contiguous in both panel layout and RackAccess tab order.
7. **Each module is a separate VCV plugin/module package.** EasyCords is its own package (Warrior Audio Labs, EasyCords).
8. **Test builds: no build number in filename.** Do not package/install without user permission.
9. **No build is in progress until the user requests it.** These documents are the locked build specification.

## Constraints

- **No mouse-only or hidden-gesture-only interactions** for important actions.
- **No custom control widgets.** Use CKSS, RoundBlackKnob, RoundBlackSnapKnob, PJ301MPort, and the read-only TextField status display.
- **All params must be MIDI-mappable** via standard Rack MIDI-Map and ConFlyp-compatible.
- **JSON save/load** for all persistent settings, plus versioned single-pair chord preset files.
- **Reset behavior** must restore locked defaults consistently.
- **No audio-thread allocations.** MIDI note stacks and capture buffers are fixed-size state.
- **Selected-chord state is exclusive.** The active chord is either one built-in type or the learned user chord.
- **Polyphonic pitch output.** While sounding, channel count equals chord note count. When bypassed, gated off, or learning, channel count is 0. Pitch voltage reference is C4 = 0 V.

## Architecture Summary

- Input Source (CV / MIDI) is a whole-instance context-menu state, default CV.
- CV mode: Root Note knob plus 1V/oct Root CV at 12 semitones per volt, Gate Input, and Gate trigger/Continuous mode.
- MIDI mode: Rack MIDI device port with Device (None/available) and Channel (Omni/1–16, default 1) context-menu settings, last-note-priority held-note stack, and the same Mode gate semantics using held notes.
- Learn is an on-panel Off/On toggle switch, MIDI mode only, forced Off in CV mode. Capture accumulates distinct pitches ignoring note-offs and captures the lowest eight relative to the lowest pitch.
- Chord generation rotates intervals for inversion (maximum limited by chord size, capped at 3rd), clamps notes to MIDI 0–127 with duplicates allowed, applies root-anchored detune spread in cents, and outputs pitch CV at unity.
- There is no Output Level parameter, no physical MIDI port, and no gate/velocity/audio output.

## What EasyCords Is Not

- Not a full harmony engine or arpeggiator
- Not a replacement for complex quantizers or chord memorizers
- Not a stereo mixer, effects module, or audio-level controller. It outputs pitch CV only; loudness belongs downstream.
- Not a module with a panel chord selector. Chord selection is context-menu state, mirrored in the tabbable status field and check-marked in the menu.

## Alignment with Tropic Step / Tropic Raine Paradigm

EasyCords follows the accessible editing paradigm established in Tropic Step and Tropic Raine:

- Essential controls on-panel for quick access
- Chord type selection via context menu, grouped by category
- Current state readable through standard controls and a tabbable read-only text field
- Clear param names and real-unit values for VoiceOver
- Contiguous tab groups
- Standard VCV widgets only

## Alignment with Map23 Status Pattern

Map23 already uses tabbable read-only `ui::TextField` status fields that RackAccess can find and read. EasyCords adopts that pattern for the current chord name and Learn progress, rather than relying on drawn text or promised spoken announcements that a module cannot produce directly.

## Polyphonic Voice Behavior

- While sounding, voices are the active chord notes in ascending order after inversion.
- Channel count is exactly the chord note count, from 1 for a single-note learned chord to a maximum of 8 learned pitches, and 7 for the largest built-ins.
- When bypassed, gated off, or learning, channel count is 0.
- Detune offsets are per voice in ascending order, root-anchored, up to 100 cents total spread.
