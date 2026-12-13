# EasyCords - Accessibility Notes (RackAccess)

## Core Principles

- Standard VCV widgets, params, ports, and menus only for controls. No custom control widgets and no mouse-only interactions.
- The chord status display is a read-only `ui::TextField` subclass following Map23, so RackAccess can find, tab to, and read it. Free-drawn canvas text must not be used for status information.
- All params must be readable by VoiceOver via RackAccess.
- All params must be MIDI-mappable via standard Rack MIDI-Map and ConFlyp-compatible.
- Clear, specific names for every param, port, and menu item, with real-unit readouts wherever a meaningful unit exists.
- Contiguous functional groups in panel layout and RackAccess tab order.

## Control Naming Convention

Explicit names with named switch positions and real-unit values:

- `Current Chord` status text field, containing text such as `House: Minor 9th stab`, `Minor 7th`, or `User Chord (5 notes)`
- `Root Note` — displays note name and octave, such as `C4`
- `Root CV Input`
- `Mode` — labels Gate trigger / Continuous
- `Gate Input`
- `Learn` — labels Off / On
- `Inversion` — labels Root, 1st inversion, 2nd inversion, 3rd inversion, limited by chord size
- `Detune/Spread` — displays total cents, such as `25 cents`
- `Bypass` — labels Off / On
- `Output Mode` — labels Polyphonic / Mono Root / Mono Step
- `Chord Output`

## Tab Order Groups

Controls are added to the widget in this exact order:

1. **Chord Status** — read-only tabbable text field showing the current chord and Learn progress
2. **Root** — Root Note knob, Root CV Input
3. **Mode** — Gate trigger / Continuous selector
4. **Gate** — Gate Input, with Gate Light beside it
5. **Learn** — Off/On toggle switch
6. **Inversion** — inversion selector
7. **Detune** — Detune/Spread knob
8. **Bypass** — Bypass switch
9. **Output Mode** — Polyphonic / Mono Root / Mono Step switch
10. **Output** — Chord Output

There is no physical MIDI port and no Output Level control. MIDI settings live in the context menu as setup state.

## Chord Status and Learn Feedback

- The status text field is first in tab order, so the current chord can be read before adjusting any control.
- While Learn is active, the same field shows that Learn is active and how many distinct notes have been captured. Tabbing to the field reads the current count.
- The Learn switch itself reads Off or On directly through its standard parameter value. No spoken announcements are promised beyond standard parameter and text-field reading, because a module cannot push arbitrary VoiceOver speech.
- Learn operates only in MIDI mode. In CV mode it is forced Off, and switching Input Source to CV during Learn cancels the capture.

## Context Menu Accessibility

All context menu items are standard Rack menu items with clear names:

**Input and MIDI setup:**

- `Input Source` check list: CV / MIDI
- `MIDI Device` check list: None, then available devices refreshed each time the menu opens
- `MIDI Channel` check list: Omni, Channels 1–16

**Chord selection (Rack built-in Preset menu):**

- Factory Presets grouped by category subdirectory: Fifths, Triads, 7th Chords, Extended Chords, Genre Presets
- User Presets saved with Rack's Save As, in the same Preset menu
- There are no custom chord preset menu items in EasyCords' own context menu

**Module actions:**

- `Reset module to defaults`

Factory presets save Root inversion, so loading one selects its chord at Root inversion. User presets apply whatever inversion was saved in the module state.

## MIDI Learn Workflow Accessibility

1. Set Input Source to MIDI and select a device and channel in the context menu.
2. Toggle **Learn** On. VoiceOver reads the switch as On, and the status field shows Learn active with a captured-note count.
3. Play the chord notes on the selected MIDI device. Note-offs do not matter; distinct pitches accumulate.
4. Tab back to the status field any time to read the captured count.
5. Toggle **Learn** Off to complete capture. The status field then shows the User Chord name and note count, and Inversion returns to Root.

## MIDI and ConFlyp Compatibility

- All seven parameters are standard Rack params, automatically MIDI-mappable via MIDI-Map.
- ConFlyp can target any parameter by its clear name.
- Root CV and Gate inputs are standard Rack inputs: patchable and modulatable.
- MIDI device and channel are setup state in the context menu and patch JSON, not performance parameters.

## No Visual-Only Information

- No VU meters. There is no audio level to meter; the module outputs pitch CV at unity.
- The Gate Light is supplementary. Gate state is fully determined by the named Mode switch and the gate condition, which is also reflected in whether the Chord Output has channels (and in Mono Step mode, in which chord tone each gate trigger sounds).
- Output Mode is readable from its named switch, and the status field appends `[Mono Root]` or `[Mono Step]` to the chord name in those modes (unchanged plain chord name in Polyphonic mode).
- Chord name, Learn state, and captured count are all available through the status text field and switch values, never only through drawn text.

## What Is NOT Accessibility-Friendly (Avoided)

- Custom-drawn status text that RackAccess cannot read
- A momentary Learn button whose state exists only as a light or drawn text
- Mouse-only drag gestures or hidden modifier-key combinations
- Visual-only feedback without a corresponding named parameter or text field
- Numeric-only readouts for Root Note, Inversion, or Detune where note names, inversion names, and cents exist
- Hiding input controls in any mode. Inactive controls remain present, named, and in stable tab positions
