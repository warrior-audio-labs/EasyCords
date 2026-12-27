#include "plugin.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

static float sanitizeValue(float x) {
	return std::isfinite(x) ? x : 0.f;
}

static int clampInt(int v, int lo, int hi) {
	return v < lo ? lo : (v > hi ? hi : v);
}

// ---------------- Param quantities ----------------

static std::string trimString(const std::string& s) {
	size_t begin = 0;
	while (begin < s.size() && std::isspace((unsigned char) s[begin]))
		begin++;
	size_t end = s.size();
	while (end > begin && std::isspace((unsigned char) s[end - 1]))
		end--;
	return s.substr(begin, end - begin);
}

struct RootNoteQuantity : ParamQuantity {
	std::string getDisplayValueString() override {
		static const char* names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
		int midi = clampInt((int) std::round(sanitizeValue(getValue())), 0, 127);
		return string::f("%s%d", names[midi % 12], midi / 12 - 1);
	}

	// Parses display strings such as "C4", "F#3", "Bb2", "C-1", or a bare
	// MIDI note number, so typed exact entry works with note names.
	void setDisplayValueString(std::string s) override {
		std::string t = trimString(s);
		if (t.empty())
			return;

		// Bare MIDI number fallback.
		bool numeric = true;
		for (size_t i = 0; i < t.size(); i++) {
			if (i == 0 && t[i] == '-')
				continue;
			if (!std::isdigit((unsigned char) t[i])) {
				numeric = false;
				break;
			}
		}
		if (numeric && t.size() > (t[0] == '-' ? 1 : 0)) {
			setValue((float) clampInt(std::atoi(t.c_str()), 0, 127));
			return;
		}

		static const char letters[] = "CDEFGAB";
		static const int bases[7] = {0, 2, 4, 5, 7, 9, 11};
		char letter = (char) std::toupper((unsigned char) t[0]);
		int letterIndex = -1;
		for (int i = 0; i < 7; i++) {
			if (letters[i] == letter)
				letterIndex = i;
		}
		if (letterIndex < 0)
			return;

		size_t pos = 1;
		int accidental = 0;
		if (pos < t.size() && (t[pos] == '#' || t[pos] == 'b' || t[pos] == 'B')) {
			accidental = (t[pos] == '#') ? 1 : -1;
			pos++;
		}

		bool negativeOctave = false;
		if (pos < t.size() && t[pos] == '-') {
			negativeOctave = true;
			pos++;
		}
		if (pos >= t.size())
			return;
		int octave = 0;
		for (; pos < t.size(); pos++) {
			if (!std::isdigit((unsigned char) t[pos]))
				return;
			octave = octave * 10 + (t[pos] - '0');
			if (octave > 20)
				return;
		}
		if (negativeOctave)
			octave = -octave;

		int midi = (octave + 1) * 12 + bases[letterIndex] + accidental;
		setValue((float) clampInt(midi, 0, 127));
	}
};

struct InversionQuantity : ParamQuantity {
	std::string getDisplayValueString() override {
		static const char* labels[4] = {"Root", "1st inversion", "2nd inversion", "3rd inversion"};
		int v = clampInt((int) std::round(sanitizeValue(getValue())), 0, 3);
		return labels[v];
	}

	// Parses the displayed inversion labels, plus bare numbers, for typed
	// exact entry. The result is clamped to the current dynamic maximum.
	void setDisplayValueString(std::string s) override {
		std::string t = trimString(s);
		for (size_t i = 0; i < t.size(); i++)
			t[i] = (char) std::tolower((unsigned char) t[i]);

		int v = -1;
		if (t == "root" || t == "0")
			v = 0;
		else if (t == "1st inversion" || t == "1st" || t == "1")
			v = 1;
		else if (t == "2nd inversion" || t == "2nd" || t == "2")
			v = 2;
		else if (t == "3rd inversion" || t == "3rd" || t == "3")
			v = 3;
		if (v < 0)
			return;
		setValue(clamp((float) v, getMinValue(), getMaxValue()));
	}
};

struct DetuneQuantity : ParamQuantity {
	float getDisplayValue() override {
		float t = clamp(sanitizeValue(getValue()), 0.f, 1.f);
		return 100.f * t * t;
	}
	void setDisplayValue(float displayValue) override {
		float c = clamp(sanitizeValue(displayValue), 0.f, 100.f);
		setValue(std::sqrt(c / 100.f));
	}
	std::string getUnit() override {
		return " cents";
	}
	int getDisplayPrecision() override {
		return 0;
	}
};

// ---------------- Chord data ----------------

struct ChordEntry {
	const char* name;
	int category;
	int intervals[7];
	int count;
};

// Categories: 0 Fifths, 1 Triads, 2 7th Chords, 3 Extended Chords, 4 Genre Presets
static const ChordEntry CHORDS[] = {
	{"Perfect fifth", 0, {0, 7}, 2},
	{"Major", 1, {0, 4, 7}, 3},
	{"Minor", 1, {0, 3, 7}, 3},
	{"Diminished", 1, {0, 3, 6}, 3},
	{"Augmented", 1, {0, 4, 8}, 3},
	{"Sus2", 1, {0, 2, 7}, 3},
	{"Sus4", 1, {0, 5, 7}, 3},
	{"Major 7th", 2, {0, 4, 7, 11}, 4},
	{"Minor 7th", 2, {0, 3, 7, 10}, 4},
	{"Dominant 7th", 2, {0, 4, 7, 10}, 4},
	{"Diminished 7th", 2, {0, 3, 6, 9}, 4},
	{"Half-diminished 7th", 2, {0, 3, 6, 10}, 4},
	{"Major 9th", 3, {0, 4, 7, 11, 14}, 5},
	{"Minor 9th", 3, {0, 3, 7, 10, 14}, 5},
	{"Dominant 9th", 3, {0, 4, 7, 10, 14}, 5},
	{"Major 11th", 3, {0, 4, 7, 11, 14, 17}, 6},
	{"Minor 11th", 3, {0, 3, 7, 10, 14, 17}, 6},
	{"Dominant 11th", 3, {0, 4, 7, 10, 14, 17}, 6},
	{"Major 13th", 3, {0, 4, 7, 11, 14, 17, 21}, 7},
	{"Minor 13th", 3, {0, 3, 7, 10, 14, 17, 21}, 7},
	{"Dominant 13th", 3, {0, 4, 7, 10, 14, 17, 21}, 7},
	{"House: Minor 9th stab", 4, {0, 3, 7, 10, 14}, 5},
	{"Jazz: Dominant 13th", 4, {0, 4, 7, 10, 14, 17, 21}, 7},
	{"Dub: Minor 7th", 4, {0, 3, 7, 10}, 4},
	{"Garage: Major 9th", 4, {0, 4, 7, 11, 14}, 5},
	{"Dub Techno: Minor 11th", 4, {0, 3, 7, 10, 14, 17}, 6},
	{"Reggae: Dominant 7th", 4, {0, 4, 7, 10}, 4},
};
static const int CHORD_TOTAL = (int)(sizeof(CHORDS) / sizeof(CHORDS[0]));

static int categoryCount(int category) {
	int n = 0;
	for (int i = 0; i < CHORD_TOTAL; i++) {
		if (CHORDS[i].category == category)
			n++;
	}
	return n;
}

static const ChordEntry* chordEntry(int category, int index) {
	int seen = 0;
	for (int i = 0; i < CHORD_TOTAL; i++) {
		if (CHORDS[i].category != category)
			continue;
		if (seen == index)
			return &CHORDS[i];
		seen++;
	}
	return NULL;
}

// ---------------- Module ----------------

struct EasyCords : Module {
	enum ParamId {
		ROOT_NOTE_PARAM,
		MODE_PARAM,
		LEARN_PARAM,
		INVERSION_PARAM,
		DETUNE_PARAM,
		BYPASS_PARAM,
		OUTPUT_MODE_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		ROOT_CV_INPUT,
		GATE_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		POLY_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		GATE_LIGHT,
		LIGHTS_LEN
	};
	enum InputSource {
		SOURCE_CV = 0,
		SOURCE_MIDI = 1
	};

	// Chord selection state
	int chordCategory = 4;
	int chordIndex = 0;
	int userIntervals[8] = {};
	int userNoteCount = 0;
	bool hasUserChord = false;
	bool usingUserChord = false;

	// Input source and MIDI state
	int inputSource = SOURCE_CV;
	midi::InputQueue midiPort;
	int heldOrder[128] = {};
	bool held[128] = {};
	int heldCount = 0;
	bool captured[128] = {};
	int capturedCount = 0;
	float lastRootMidi = 60.f;
	bool learnActive = false;
	bool prevLearnSwitch = false;

	dsp::SchmittTrigger gateTrigger;

	// Mono Step output state (runtime only, never saved).
	int outputStepIndex = 0;
	bool prevGateHigh = false;
	int pendingMidiStepAdvances = 0;

	EasyCords() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		auto* rootQ = configParam<RootNoteQuantity>(ROOT_NOTE_PARAM, 0.f, 127.f, 60.f, "Root Note");
		rootQ->snapEnabled = true;
		configSwitch(MODE_PARAM, 0.f, 1.f, 0.f, "Mode", {"Gate trigger", "Continuous"});
		configSwitch(LEARN_PARAM, 0.f, 1.f, 0.f, "Learn", {"Off", "On"});
		auto* invQ = configParam<InversionQuantity>(INVERSION_PARAM, 0.f, 3.f, 0.f, "Inversion");
		invQ->snapEnabled = true;
		configParam<DetuneQuantity>(DETUNE_PARAM, 0.f, 1.f, 0.f, "Detune/Spread");
		configSwitch(BYPASS_PARAM, 0.f, 1.f, 0.f, "Bypass", {"Off", "On"});
		configSwitch(OUTPUT_MODE_PARAM, 0.f, 2.f, 0.f, "Output Mode", {"Polyphonic", "Mono Root", "Mono Step"});

		configInput(ROOT_CV_INPUT, "Root CV Input");
		configInput(GATE_INPUT, "Gate Input");
		configOutput(POLY_OUTPUT, "Chord Output");
		configLight(GATE_LIGHT, "Gate Light");

		midiPort.setDeviceId(-1);
		midiPort.setChannel(0);
		updateInversionMax();
	}

	int getActiveNoteCount() const {
		if (usingUserChord && hasUserChord)
			return clampInt(userNoteCount, 1, 8);
		const ChordEntry* e = chordEntry(chordCategory, chordIndex);
		return e ? e->count : 1;
	}

	int getMaxInversion() const {
		int n = getActiveNoteCount();
		int mx = n - 1;
		if (mx > 3)
			mx = 3;
		if (mx < 0)
			mx = 0;
		return mx;
	}

	void updateInversionMax() {
		int mx = getMaxInversion();
		for (auto* q : paramQuantities) {
			if (auto* pq = dynamic_cast<engine::ParamQuantity*>(q)) {
				if (pq->paramId == INVERSION_PARAM)
					pq->maxValue = (float) mx;
			}
		}
		float v = sanitizeValue(params[INVERSION_PARAM].getValue());
		params[INVERSION_PARAM].setValue(clamp(v, 0.f, (float) mx));
	}

	void selectBuiltIn(int category, int index, bool resetInversion) {
		chordCategory = clampInt(category, 0, 4);
		int cnt = categoryCount(chordCategory);
		chordIndex = clampInt(index, 0, cnt > 0 ? cnt - 1 : 0);
		usingUserChord = false;
		updateInversionMax();
		if (resetInversion)
			params[INVERSION_PARAM].setValue(0.f);
	}

	void selectUserChord() {
		if (!hasUserChord || userNoteCount < 1)
			return;
		usingUserChord = true;
		params[INVERSION_PARAM].setValue(0.f);
		updateInversionMax();
	}

	float getDetuneCents() {
		float t = clamp(sanitizeValue(params[DETUNE_PARAM].getValue()), 0.f, 1.f);
		return 100.f * t * t;
	}

	std::string getStatusText() {
		if (learnActive) {
			return string::f("Learn active: %d note%s captured", capturedCount, capturedCount == 1 ? "" : "s");
		}
		std::string base;
		if (usingUserChord && hasUserChord) {
			int n = clampInt(userNoteCount, 1, 8);
			base = string::f("User Chord (%d note%s)", n, n == 1 ? "" : "s");
		}
		else {
			const ChordEntry* e = chordEntry(chordCategory, chordIndex);
			base = e ? e->name : "Major";
		}
		int outputMode = clampInt((int) std::round(sanitizeValue(params[OUTPUT_MODE_PARAM].getValue())), 0, 2);
		if (outputMode == 1)
			return base + " [Mono Root]";
		if (outputMode == 2)
			return base + " [Mono Step]";
		return base;
	}

	void clearHeldStack() {
		for (int i = 0; i < 128; i++)
			held[i] = false;
		heldCount = 0;
	}

	void clearCapture() {
		for (int i = 0; i < 128; i++)
			captured[i] = false;
		capturedCount = 0;
	}

	void removeHeldPitch(int pitch) {
		if (pitch < 0 || pitch > 127 || !held[pitch])
			return;
		held[pitch] = false;
		for (int i = 0; i < heldCount; i++) {
			if (heldOrder[i] == pitch) {
				for (int j = i + 1; j < heldCount; j++)
					heldOrder[j - 1] = heldOrder[j];
				heldCount--;
				break;
			}
		}
	}

	void handleMidiNoteOn(int pitch) {
		if (pitch < 0 || pitch > 127)
			return;
		if (learnActive) {
			if (!captured[pitch]) {
				captured[pitch] = true;
				capturedCount++;
			}
			return;
		}
		removeHeldPitch(pitch);
		if (heldCount < 128) {
			heldOrder[heldCount++] = pitch;
			held[pitch] = true;
		}
		lastRootMidi = (float) pitch;
		// This note-on is now the last-priority root: count one Mono Step advance.
		pendingMidiStepAdvances++;
	}

	void handleMidiNoteOff(int pitch) {
		if (learnActive)
			return;
		removeHeldPitch(pitch);
		if (heldCount > 0)
			lastRootMidi = (float) heldOrder[heldCount - 1];
	}

	void startLearn() {
		clearHeldStack();
		clearCapture();
		learnActive = true;
	}

	void cancelLearn() {
		learnActive = false;
		clearCapture();
		clearHeldStack();
	}

	// Clears held notes and any Learn capture, and returns the Learn switch
	// to Off. Used whenever the MIDI source configuration changes, so notes
	// held under the old configuration can never stick or be captured.
	void clearMidiNoteState() {
		cancelLearn();
		params[LEARN_PARAM].setValue(0.f);
		prevLearnSwitch = false;
	}

	void setMidiDevice(int deviceId) {
		midiPort.setDeviceId(deviceId);
		clearMidiNoteState();
	}

	void setMidiChannel(int channel) {
		midiPort.setChannel(channel);
		clearMidiNoteState();
	}

	void finishLearn() {
		if (capturedCount < 1) {
			cancelLearn();
			return;
		}
		int kept[8] = {};
		int keptCount = 0;
		int lowest = 0;
		for (int p = 0; p < 128 && keptCount < 8; p++) {
			if (captured[p]) {
				if (keptCount == 0)
					lowest = p;
				kept[keptCount++] = p - lowest;
			}
		}
		for (int i = 0; i < 8; i++)
			userIntervals[i] = i < keptCount ? kept[i] : 0;
		userNoteCount = keptCount;
		hasUserChord = true;
		learnActive = false;
		clearCapture();
		clearHeldStack();
		lastRootMidi = (float) lowest;
		selectUserChord();
	}

	void setInputSource(int source) {
		inputSource = (source == SOURCE_MIDI) ? SOURCE_MIDI : SOURCE_CV;
		clearMidiNoteState();
	}

	void resetToDefaults() {
		params[ROOT_NOTE_PARAM].setValue(60.f);
		params[MODE_PARAM].setValue(0.f);
		params[LEARN_PARAM].setValue(0.f);
		params[INVERSION_PARAM].setValue(0.f);
		params[DETUNE_PARAM].setValue(0.f);
		params[BYPASS_PARAM].setValue(0.f);
		params[OUTPUT_MODE_PARAM].setValue(0.f);

		chordCategory = 4;
		chordIndex = 0;
		usingUserChord = false;
		hasUserChord = false;
		userNoteCount = 0;
		for (int i = 0; i < 8; i++)
			userIntervals[i] = 0;

		inputSource = SOURCE_CV;
		midiPort.setDeviceId(-1);
		midiPort.setChannel(0);

		learnActive = false;
		prevLearnSwitch = false;
		clearCapture();
		clearHeldStack();
		lastRootMidi = 60.f;
		gateTrigger.reset();
		outputStepIndex = 0;
		prevGateHigh = false;
		pendingMidiStepAdvances = 0;
		updateInversionMax();
	}

	void sanitizeUserIntervals() {
		// Sort ascending and remove duplicates in place, then fix the count.
		int n = clampInt(userNoteCount, 0, 8);
		for (int i = 0; i < n; i++) {
			userIntervals[i] = clampInt(userIntervals[i], 0, 127);
			for (int j = i + 1; j < n; j++) {
				if (userIntervals[j] < userIntervals[i]) {
					int tmp = userIntervals[i];
					userIntervals[i] = userIntervals[j];
					userIntervals[j] = tmp;
				}
			}
		}
		int out = 0;
		for (int i = 0; i < n; i++) {
			if (out == 0 || userIntervals[i] != userIntervals[out - 1])
				userIntervals[out++] = userIntervals[i];
		}
		userNoteCount = out;
		// Normalize so the lowest interval is the root (0), even if a
		// hand-edited patch or preset file stored absolute pitches.
		if (out > 0) {
			int base = userIntervals[0];
			for (int i = 0; i < out; i++)
				userIntervals[i] -= base;
		}
		for (int i = out; i < 8; i++)
			userIntervals[i] = 0;
		if (userNoteCount < 1) {
			hasUserChord = false;
			usingUserChord = false;
		}
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "formatVersion", json_integer(1));
		json_object_set_new(rootJ, "chordCategory", json_integer(chordCategory));
		json_object_set_new(rootJ, "chordIndex", json_integer(chordIndex));
		json_object_set_new(rootJ, "usingUserChord", json_boolean(usingUserChord));
		json_object_set_new(rootJ, "hasUserChord", json_boolean(hasUserChord));
		json_object_set_new(rootJ, "userNoteCount", json_integer(userNoteCount));
		json_t* intervalsJ = json_array();
		for (int i = 0; i < clampInt(userNoteCount, 0, 8); i++)
			json_array_append_new(intervalsJ, json_integer(userIntervals[i]));
		json_object_set_new(rootJ, "userIntervals", intervalsJ);
		json_object_set_new(rootJ, "inputSource", json_integer(inputSource));
		json_object_set_new(rootJ, "midiPort", midiPort.toJson());
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		if (!rootJ)
			return;

		auto getInt = [&](const char* key, int fallback) -> int {
			json_t* v = json_object_get(rootJ, key);
			if (v && json_is_number(v))
				return (int) std::round(json_number_value(v));
			return fallback;
		};
		auto getBool = [&](const char* key, bool fallback) -> bool {
			json_t* v = json_object_get(rootJ, key);
			if (v && json_is_boolean(v))
				return json_is_true(v);
			return fallback;
		};

		chordCategory = clampInt(getInt("chordCategory", chordCategory), 0, 4);
		{
			int cnt = categoryCount(chordCategory);
			chordIndex = clampInt(getInt("chordIndex", chordIndex), 0, cnt > 0 ? cnt - 1 : 0);
		}
		hasUserChord = getBool("hasUserChord", hasUserChord);
		usingUserChord = getBool("usingUserChord", usingUserChord);
		userNoteCount = clampInt(getInt("userNoteCount", userNoteCount), 0, 8);

		json_t* intervalsJ = json_object_get(rootJ, "userIntervals");
		if (intervalsJ && json_is_array(intervalsJ)) {
			size_t n = json_array_size(intervalsJ);
			if (userNoteCount < 1 || (int) n < userNoteCount)
				userNoteCount = clampInt((int) n, 0, 8);
			size_t m = std::min((size_t) clampInt(userNoteCount, 0, 8), n);
			for (size_t i = 0; i < m; i++) {
				json_t* v = json_array_get(intervalsJ, i);
				userIntervals[i] = (v && json_is_number(v)) ? clampInt((int) std::round(json_number_value(v)), 0, 127) : 0;
			}
		}
		sanitizeUserIntervals();
		if (!hasUserChord)
			usingUserChord = false;

		inputSource = clampInt(getInt("inputSource", inputSource), 0, 1);
		json_t* midiJ = json_object_get(rootJ, "midiPort");
		if (midiJ && json_is_object(midiJ)) {
			std::string savedDeviceName;
			json_t* deviceNameJ = json_object_get(midiJ, "deviceName");
			if (deviceNameJ && json_is_string(deviceNameJ))
				savedDeviceName = json_string_value(deviceNameJ);
			midiPort.fromJson(midiJ);
			// Port::fromJson selects the driver default device when the saved
			// device is absent or unavailable. Preserve None in those cases.
			int currentId = midiPort.getDeviceId();
			std::string currentName = currentId >= 0 ? midiPort.getDeviceName(currentId) : "";
			if (savedDeviceName.empty() || currentName != savedDeviceName)
				midiPort.setDeviceId(-1);
		}

		learnActive = false;
		prevLearnSwitch = false;
		params[LEARN_PARAM].setValue(0.f);
		clearCapture();
		clearHeldStack();
		lastRootMidi = clamp(params[ROOT_NOTE_PARAM].getValue(), 0.f, 127.f);
		outputStepIndex = 0;
		prevGateHigh = false;
		pendingMidiStepAdvances = 0;
		updateInversionMax();
	}

	void onReset() override {
		Module::onReset();
		resetToDefaults();
	}


	void process(const ProcessArgs& args) override {
		// --- Learn switch handling (before MIDI so capture state is current) ---
		bool learnSwitch = params[LEARN_PARAM].getValue() > 0.5f;
		if (inputSource == SOURCE_CV) {
			if (learnActive)
				cancelLearn();
			if (learnSwitch) {
				params[LEARN_PARAM].setValue(0.f);
				learnSwitch = false;
			}
			prevLearnSwitch = false;
		}
		else {
			if (learnSwitch && !prevLearnSwitch)
				startLearn();
			else if (!learnSwitch && prevLearnSwitch)
				finishLearn();
			prevLearnSwitch = learnSwitch;
		}

		// --- MIDI input ---
		{
			// If the selected device has disappeared, note-offs will never
			// arrive. Clear held and captured notes so nothing sticks.
			if (inputSource == SOURCE_MIDI && midiPort.getDeviceId() >= 0 && !midiPort.getDevice() && (heldCount > 0 || learnActive))
				clearMidiNoteState();

			midi::Message msg;
			while (midiPort.tryPop(&msg, args.frame)) {
				if (inputSource != SOURCE_MIDI)
					continue;
				int portChannel = midiPort.getChannel();
				if (portChannel != -1 && msg.getChannel() != (uint8_t) portChannel)
					continue;
				int status = msg.getStatus();
				int note = msg.getNote();
				if (status == 0x9 && msg.getValue() > 0)
					handleMidiNoteOn(note);
				else if (status == 0x8 || (status == 0x9 && msg.getValue() == 0))
					handleMidiNoteOff(note);
				else if (status == 0xB && (msg.getNote() == 120 || msg.getNote() == 123)) {
					// All Sound Off / All Notes Off: release held playback
					// notes without disturbing an active Learn capture.
					if (!learnActive)
						clearHeldStack();
				}
			}
		}

		bool continuousMode = params[MODE_PARAM].getValue() > 0.5f;
		bool bypass = params[BYPASS_PARAM].getValue() > 0.5f;

		// --- Root and gate by input source ---
		float rootMidi;
		bool gatePass;
		if (inputSource == SOURCE_CV) {
			float cvVolts = sanitizeValue(inputs[ROOT_CV_INPUT].getVoltage(0));
			float knob = clamp(sanitizeValue(params[ROOT_NOTE_PARAM].getValue()), 0.f, 127.f);
			rootMidi = clamp(knob + cvVolts * 12.f, 0.f, 127.f);
			lastRootMidi = rootMidi;
			gateTrigger.processEvent(sanitizeValue(inputs[GATE_INPUT].getVoltage(0)), 0.f, 1.f);
			gatePass = gateTrigger.isHigh();
		}
		else {
			rootMidi = (heldCount > 0 && !learnActive) ? (float) heldOrder[heldCount - 1] : lastRootMidi;
			rootMidi = clamp(sanitizeValue(rootMidi), 0.f, 127.f);
			gatePass = heldCount > 0;
		}

		// --- Output Mode and Mono Step advance detection ---
		int outputMode = clampInt((int) std::round(sanitizeValue(params[OUTPUT_MODE_PARAM].getValue())), 0, 2);
		int stepAdvances = 0;
		if (inputSource == SOURCE_CV) {
			bool gateRising = gatePass && !prevGateHigh;
			prevGateHigh = gatePass;
			if (outputMode == 2 && gateRising && !bypass && !learnActive)
				stepAdvances = 1;
		}
		else {
			if (outputMode == 2 && !bypass && !learnActive)
				stepAdvances = pendingMidiStepAdvances;
		}
		pendingMidiStepAdvances = 0;

		lights[GATE_LIGHT].setBrightness((!continuousMode && gatePass) ? 1.f : 0.f);

		bool sounding = !bypass && !learnActive && (continuousMode || gatePass);
		if (!sounding) {
			outputs[POLY_OUTPUT].setChannels(0);
			return;
		}

		// --- Chord generation ---
		int intervals[8] = {};
		int n = 0;
		if (usingUserChord && hasUserChord) {
			n = clampInt(userNoteCount, 1, 8);
			for (int i = 0; i < n; i++)
				intervals[i] = userIntervals[i];
		}
		else {
			const ChordEntry* e = chordEntry(chordCategory, chordIndex);
			if (!e) {
				outputs[POLY_OUTPUT].setChannels(0);
				return;
			}
			n = e->count;
			for (int i = 0; i < n; i++)
				intervals[i] = e->intervals[i];
		}

		if (n > 0)
			outputStepIndex %= n;

		int maxInv = std::min(3, std::max(0, n - 1));
		int inv = clampInt((int) std::round(sanitizeValue(params[INVERSION_PARAM].getValue())), 0, maxInv);
		float totalCents = getDetuneCents();

		// Rotate by moving the first inv intervals up an octave, then sort
		// ascending. Sorting matters for extended chords, whose intervals
		// already exceed one octave and would otherwise be out of order.
		// Root position (inv == 0) is unchanged.
		int rotated[8] = {};
		for (int i = 0; i < n; i++) {
			int src = inv + i;
			rotated[i] = intervals[src % n] + (src >= n ? 12 : 0);
		}
		for (int i = 0; i < n; i++) {
			for (int j = i + 1; j < n; j++) {
				if (rotated[j] < rotated[i]) {
					int tmp = rotated[i];
					rotated[i] = rotated[j];
					rotated[j] = tmp;
				}
			}
		}

		auto voiceVolts = [&](int i) -> float {
			int interval = rotated[i];
			float midiValue = clamp(rootMidi + (float) interval, 0.f, 127.f);
			float centsOffset = (n > 1) ? totalCents * (float) i / (float) (n - 1) : 0.f;
			midiValue = clamp(midiValue + centsOffset / 100.f, 0.f, 127.f);
			return sanitizeValue((midiValue - 60.f) / 12.f);
		};

		if (outputMode == 0) {
			for (int i = 0; i < n; i++)
				outputs[POLY_OUTPUT].setVoltage(voiceVolts(i), i);
			outputs[POLY_OUTPUT].setChannels(n);
		}
		else if (outputMode == 1) {
			outputs[POLY_OUTPUT].setVoltage(voiceVolts(0), 0);
			outputs[POLY_OUTPUT].setChannels(1);
		}
		else {
			int idx = outputStepIndex;
			outputs[POLY_OUTPUT].setVoltage(voiceVolts(idx), 0);
			outputs[POLY_OUTPUT].setChannels(1);
			if (stepAdvances > 0 && n > 0)
				outputStepIndex = (idx + stepAdvances) % n;
		}
	}
};

// ---------------- Widget ----------------

struct ReadOnlyTextField : ui::TextField {
	std::string lockedText;

	void setLockedText(const std::string& s) {
		if (lockedText == s)
			return;
		lockedText = s;
		setText(s);
	}

	void step() override {
		if (text != lockedText)
			setText(lockedText);
		ui::TextField::step();
	}

	void onSelectText(const SelectTextEvent& e) override {
		(void) e;
	}

	// Read-only status display: never become Rack's selected widget, because
	// while a ui::TextField is selected RackAccess disables its keyboard
	// commands, including Command+Enter for the module menu.
	void onButton(const ButtonEvent& e) override {
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			// Consuming with a NULL target makes EventState clear selectedWidget.
			e.consume(NULL);
			return;
		}
		if (e.button == GLFW_MOUSE_BUTTON_RIGHT && e.action == GLFW_PRESS) {
			// Right-clicking a read-only status display opens the module menu.
			if (ModuleWidget* mw = getAncestorOfType<ModuleWidget>()) {
				if (mw->module) {
					mw->createContextMenu();
					e.consume(this);
					return;
				}
			}
		}
		ui::TextField::onButton(e);
	}

	void onSelectKey(const SelectKeyEvent& e) override {
		// If this field was selected earlier, restore the module menu shortcut.
		bool menuKey = e.isKeyCommand(GLFW_KEY_ENTER, RACK_MOD_CTRL)
			|| e.isKeyCommand(GLFW_KEY_KP_ENTER, RACK_MOD_CTRL);
#if defined ARCH_MAC
		menuKey = menuKey || e.isKeyCommand(GLFW_KEY_ENTER, GLFW_MOD_CONTROL)
			|| e.isKeyCommand(GLFW_KEY_KP_ENTER, GLFW_MOD_CONTROL);
#endif
		if (e.action == GLFW_PRESS && menuKey) {
			APP->event->setSelectedWidget(NULL);
			if (ModuleWidget* mw = getAncestorOfType<ModuleWidget>())
				mw->createContextMenu();
			e.consume(this);
			return;
		}
		ui::TextField::onSelectKey(e);
	}
};


struct EasyCordsWidget : ModuleWidget {
	ReadOnlyTextField* statusField = NULL;
	EasyCords* easyModule = NULL;

	EasyCordsWidget(EasyCords* module) {
		setModule(module);
		easyModule = module;
		setPanel(createPanel(asset::plugin(pluginInstance, "res/EasyCords.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		float cx = box.size.x / 2.f;

		// 1. Chord status (tabbable read-only text field)
		statusField = createWidget<ReadOnlyTextField>(Vec(12.f, 16.f));
		statusField->box.size = Vec(box.size.x - 24.f, 22.f);
		statusField->placeholder = "Current Chord";
		if (module) {
			statusField->setLockedText(module->getStatusText());
		}
		else {
			statusField->setLockedText("House: Minor 9th stab");
		}
		addChild(statusField);

		// 2. Root group
		addOutput(createOutputCentered<PJ301MPort>(Vec(cx, 62.f), module, EasyCords::POLY_OUTPUT));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(cx, 92.f), module, EasyCords::ROOT_NOTE_PARAM));
		addInput(createInputCentered<PJ301MPort>(Vec(cx, 122.f), module, EasyCords::ROOT_CV_INPUT));

		// 3. Mode
		addParam(createParamCentered<CKSS>(Vec(cx, 152.f), module, EasyCords::MODE_PARAM));

		// 4. Gate group
		addInput(createInputCentered<PJ301MPort>(Vec(cx, 182.f), module, EasyCords::GATE_INPUT));
		addChild(createLightCentered<SmallLight<RedLight>>(Vec(cx + 32.f, 182.f), module, EasyCords::GATE_LIGHT));

		// 5. Learn
		addParam(createParamCentered<CKSS>(Vec(cx, 212.f), module, EasyCords::LEARN_PARAM));

		// 6. Inversion
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(cx, 242.f), module, EasyCords::INVERSION_PARAM));

		// 7. Detune
		addParam(createParamCentered<RoundBlackKnob>(Vec(cx, 272.f), module, EasyCords::DETUNE_PARAM));

		// 8. Bypass
		addParam(createParamCentered<CKSS>(Vec(cx, 302.f), module, EasyCords::BYPASS_PARAM));

		// 9. Output Mode
		addParam(createParamCentered<CKSSThree>(Vec(cx, 332.f), module, EasyCords::OUTPUT_MODE_PARAM));

		// 10. Output
	}

	void step() override {
		ModuleWidget::step();
		if (statusField && easyModule) {
			std::string s = easyModule->getStatusText();
			if (s != statusField->lockedText)
				statusField->setLockedText(s);
		}
	}

	void withHistory(EasyCords* module, std::function<void()> fn) {
		json_t* oldJ = module->toJson();
		fn();
		history::ModuleChange* h = new history::ModuleChange;
		h->moduleId = module->id;
		h->oldModuleJ = oldJ;
		h->newModuleJ = module->toJson();
		APP->history->push(h);
	}

	void appendContextMenu(Menu* menu) override {
		EasyCords* module = getModule<EasyCords>();
		if (!module)
			return;

		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Input Source"));
		menu->addChild(createCheckMenuItem("CV", "", [=]() { return module->inputSource == EasyCords::SOURCE_CV; }, [=]() {
			withHistory(module, [=]() { module->setInputSource(EasyCords::SOURCE_CV); });
		}));
		menu->addChild(createCheckMenuItem("MIDI", "", [=]() { return module->inputSource == EasyCords::SOURCE_MIDI; }, [=]() {
			withHistory(module, [=]() { module->setInputSource(EasyCords::SOURCE_MIDI); });
		}));

		menu->addChild(createSubmenuItem("MIDI Device", "", [=](Menu* deviceMenu) {
			deviceMenu->addChild(createCheckMenuItem("None", "", [=]() { return module->midiPort.getDeviceId() < 0; }, [=]() {
				withHistory(module, [=]() { module->setMidiDevice(-1); });
			}));
			std::vector<int> deviceIds = module->midiPort.getDeviceIds();
			for (size_t i = 0; i < deviceIds.size(); i++) {
				int deviceId = deviceIds[i];
				std::string deviceName = module->midiPort.getDeviceName(deviceId);
				if (deviceName.empty())
					deviceName = string::f("Device %d", deviceId + 1);
				deviceMenu->addChild(createCheckMenuItem(deviceName.c_str(), "", [=]() { return module->midiPort.getDeviceId() == deviceId; }, [=]() {
					withHistory(module, [=]() { module->setMidiDevice(deviceId); });
				}));
			}
		}));

		menu->addChild(createSubmenuItem("MIDI Channel", "", [=](Menu* channelMenu) {
			channelMenu->addChild(createCheckMenuItem("Omni", "", [=]() { return module->midiPort.getChannel() < 0; }, [=]() {
				withHistory(module, [=]() { module->setMidiChannel(-1); });
			}));
			for (int ch = 1; ch <= 16; ch++) {
				int sdkChannel = ch - 1;
				std::string label = string::f("Channel %d", ch);
				channelMenu->addChild(createCheckMenuItem(label.c_str(), "", [=]() { return module->midiPort.getChannel() == sdkChannel; }, [=]() {
					withHistory(module, [=]() { module->setMidiChannel(sdkChannel); });
				}));
			}
		}));

		menu->addChild(new MenuSeparator);
		// Chord selection uses Rack's built-in Preset menu: factory presets
		// ship in presets/EasyCords/<category>/*.vcvm and appear under
		// Factory Presets there. User presets saved with Rack's Save As
		// appear under User Presets in the same menu.
		menu->addChild(createMenuItem("Reset module to defaults", "", [=]() {
			withHistory(module, [=]() { module->resetToDefaults(); });
		}));
	}
};

Model* modelEasyCords = createModel<EasyCords, EasyCordsWidget>("EasyCords");
