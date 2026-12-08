#include <cstring>

#include "RecNRun.h"
#include "Tags.h"

namespace {

const TJBox_Float64 kPPQPerCrotchet = 15360.0;
const int kBatchFrames = 64;
// How long KEEP stays lit, and unlit, while it flashes.
const TJBox_Float64 kKeepFlashSeconds = 0.25;
const int kBarsPerPattern = 4;
// A play position further than this from where the previous batch ended is a
// jump (a semiquaver, as in Launchnik).
const TJBox_Float64 kJumpTolerance = 3840.0;

// Writes "<prefix><n>_part_<k>" (n and k from 1) to oName.
void MakePartName(const char iPrefix[], int iPattern, int iPart, char oName[]) {
	const char* prefix = iPrefix;
	const char middle[] = "_part_";
	int at = 0;
	for (int i = 0; prefix[i] != 0; ++i) {
		oName[at++] = prefix[i];
	}
	oName[at++] = static_cast<char>('0' + iPattern);
	for (int i = 0; middle[i] != 0; ++i) {
		oName[at++] = middle[i];
	}
	oName[at++] = static_cast<char>('0' + iPart);
	oName[at] = 0;
}

// The display's realtime strings, in the order of CRecNRun's.
const char* const kDisplayPropertyNames[CRecNRun::kDisplayStringCount] = {
	"display_notes_1", "display_notes_2", "display_notes_3", "display_notes_4", "display_notes_5",
	"display_controllers_1", "display_controllers_2", "display_length", "display_duration",
};

// Writes iValue (not negative) as decimal digits to oDigits, which has room
// for 16; returns how many.
int WriteDigits(long long iValue, char oDigits[]) {
	char reversed[16];
	int count = 0;
	do {
		reversed[count++] = static_cast<char>('0' + iValue % 10);
		iValue /= 10;
	} while (iValue > 0 && count < 16);
	for (int i = 0; i < count; ++i) {
		oDigits[i] = reversed[count - 1 - i];
	}
	return count;
}

// The part iPart of a text, as the realtime strings show it.
void TextPart(const char iText[], int iLength, int iPart, const char*& oPart, int& oSize) {
	const int start = iPart * CRecNRun::kPartSize;
	int size = iLength - start;
	if (size < 0) {
		size = 0;
	}
	if (size > CRecNRun::kPartSize) {
		size = CRecNRun::kPartSize;
	}
	oPart = iText + (size > 0 ? start : 0);
	oSize = size;
}

// The live inputs: gate, note, control.
const char* const kLiveInputPaths[3] = {
	"/cv_inputs/live_gate", "/cv_inputs/live_note", "/cv_inputs/live_control",
};

// The controller outputs, in the order of CControllers::EController.
const char* const kControllerOutputPaths[CControllers::kControllerCount] = {
	"/cv_outputs/pitch_bend", "/cv_outputs/mod_wheel", "/cv_outputs/channel_aftertouch",
	"/cv_outputs/control_1", "/cv_outputs/control_2", "/cv_outputs/control_3", "/cv_outputs/control_4",
	"/cv_outputs/control_5", "/cv_outputs/control_6", "/cv_outputs/control_7", "/cv_outputs/control_8",
	"/cv_outputs/switch_1", "/cv_outputs/switch_2", "/cv_outputs/switch_3", "/cv_outputs/switch_4",
	"/cv_outputs/switch_5", "/cv_outputs/switch_6", "/cv_outputs/switch_7", "/cv_outputs/switch_8",
	"/cv_outputs/sustain", "/cv_outputs/expression", "/cv_outputs/foot_switch",
};

int ClampFrame(TJBox_Float64 iFrame) {
	if (iFrame < 0.0) {
		return 0;
	}
	if (iFrame > kBatchFrames - 1) {
		return kBatchFrames - 1;
	}
	return static_cast<int>(iFrame);
}

} // namespace

CRecNRun::CRecNRun(TJBox_Float64 iSampleRate) : fSampleRate(iSampleRate) {
	fCustomProperties = JBox_GetMotherboardObjectRef("/custom_properties");
	fTransport = JBox_GetMotherboardObjectRef("/transport");
	fEnvironment = JBox_GetMotherboardObjectRef("/environment");
	fNoteStates = JBox_GetMotherboardObjectRef("/note_states");
	char path[] = "/patterns/0";
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		path[10] = static_cast<char>('0' + pattern);
		fPatternObjects[pattern] = JBox_GetMotherboardObjectRef(path);
		for (int part = 0; part < kPartCount; ++part) {
			char name[32];
			MakePartName("pattern_", pattern + 1, part + 1, name);
			fPartProperties[pattern][part] = JBox_MakePropertyRef(fCustomProperties, name);
		}
		for (int part = 0; part < kControllerPartCount; ++part) {
			char name[32];
			MakePartName("controllers_", pattern + 1, part + 1, name);
			fControllerPartProperties[pattern][part] = JBox_MakePropertyRef(fCustomProperties, name);
		}
	}
	for (int string = 0; string < kDisplayStringCount; ++string) {
		fDisplayProperties[string] = JBox_MakePropertyRef(fCustomProperties, kDisplayPropertyNames[string]);
		// Not a length any string can have, so the first batch writes them.
		fShownDisplayLength[string] = -1;
	}
	for (int input = 0; input < 3; ++input) {
		fLiveInputs[input] = JBox_GetMotherboardObjectRef(kLiveInputPaths[input]);
	}
	fPatternInput = JBox_GetMotherboardObjectRef("/cv_inputs/pattern");
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		fControllerOutputs[controller] = JBox_GetMotherboardObjectRef(kControllerOutputPaths[controller]);
		// Not a value any output can have, so the first batch writes them.
		fWrittenControllerOutputs[controller] = -2.0;
	}
	// 30 ms, to stay clear of the host's 25.
	fBatchesBetweenWrites = static_cast<int>(0.03 * fSampleRate / kBatchFrames) + 1;
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		for (int part = 0; part < kPartCount; ++part) {
			fBatchesSinceWrite[pattern][part] = fBatchesBetweenWrites;
		}
		for (int part = 0; part < kControllerPartCount; ++part) {
			fBatchesSinceControllerWrite[pattern][part] = fBatchesBetweenWrites;
		}
	}
	for (int string = 0; string < kDisplayStringCount; ++string) {
		fBatchesSinceDisplayWrite[string] = fBatchesBetweenWrites;
	}
}

void CRecNRun::RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	fIncomingCount = 0;
	fSounding.StartBatch();
	// The first batch brings the starting value of every property as a
	// change, among them the Run request counter and RUN, which are not real
	// requests or presses. So the state is loaded instead, and only the notes
	// are taken.
	if (!fLoaded) {
		LoadEverything();
		fLoaded = true;
		for (TJBox_UInt32 i = 0; i < iDiffCount; ++i) {
			if (iPropertyDiffs[i].fObjectRef == fNoteStates) {
				HandleDiff(iPropertyDiffs[i]);
			}
		}
	}
	else {
		for (TJBox_UInt32 i = 0; i < iDiffCount; ++i) {
			HandleDiff(iPropertyDiffs[i]);
		}
	}
	ReceiveLiveInputs();
	Render();
	FlushOutput();
	PublishPatterns();
	UpdateControllerTexts();
	PublishControllers();
	PublishDisplay();
	UpdateDisplayPosition();
	UpdateUnkept();
	UpdatePatternLengths();
	UpdateLights();
	WriteControllerOutputs();
}

// Notes on the live inputs join those of a keyboard, at the start of the
// batch; controllers go to CControllers.
void CRecNRun::ReceiveLiveInputs() {
	bool connected[3];
	float values[3];
	for (int input = 0; input < 3; ++input) {
		connected[input] = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fLiveInputs[input], kJBox_CVInputConnected));
		values[input] = static_cast<float>(JBox_LoadMOMPropertyAsNumber(fLiveInputs[input], kJBox_CVInputValue));
	}
	fLiveInput.Receive(connected[0], values[0], connected[1], values[1], connected[2], values[2]);
	fRecordMessage = fLiveInput.RecordMessage();
	for (int i = 0; i < fLiveInput.NoteCount() && fIncomingCount < kMaxIncoming; ++i) {
		TJBox_NoteEvent& event = fIncoming[fIncomingCount++];
		event.fNoteNumber = fLiveInput.Note(i).fNoteNumber;
		event.fVelocity = fLiveInput.Note(i).fVelocity;
		event.fAtFrameIndex = 0;
	}
	for (int i = 0; i < fLiveInput.ControllerChangeCount(); ++i) {
		fControllers.SetLive(fLiveInput.ControllerChange(i).fController, fLiveInput.ControllerChange(i).fValue);
	}
}

void CRecNRun::WriteControllerOutputs() {
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		const double value = fControllers.GetOutput(controller);
		if (value != fWrittenControllerOutputs[controller]) {
			fWrittenControllerOutputs[controller] = value;
			JBox_StoreMOMPropertyAsNumber(fControllerOutputs[controller], kJBox_CVOutputValue, value);
		}
	}
}

// A pattern whose controllers changed is shown again.
void CRecNRun::UpdateControllerTexts() {
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		if (!fControllers.TakeChanged(pattern)) {
			continue;
		}
		fControllerTextLength[pattern] = fControllers.Encode(pattern, fControllerText[pattern]);
		for (int part = 0; part < kControllerPartCount; ++part) {
			fControllerPartDirty[pattern][part] = true;
		}
	}
}

void CRecNRun::PublishControllers() {
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		for (int part = 0; part < kControllerPartCount; ++part) {
			if (fBatchesSinceControllerWrite[pattern][part] < fBatchesBetweenWrites) {
				++fBatchesSinceControllerWrite[pattern][part];
			}
			if (!fControllerPartDirty[pattern][part] || fBatchesSinceControllerWrite[pattern][part] < fBatchesBetweenWrites) {
				continue;
			}
			const int start = part * kPartSize;
			int size = fControllerTextLength[pattern] - start;
			if (size < 0) {
				size = 0;
			}
			if (size > kPartSize) {
				size = kPartSize;
			}
			const char* text = fControllerText[pattern] + (size > 0 ? start : 0);
			JBox_SetRTStringData(fControllerPartProperties[pattern][part], static_cast<TJBox_SizeT>(size), reinterpret_cast<const TJBox_UInt8*>(text));
			std::memcpy(fShownControllerPart[pattern][part], text, static_cast<size_t>(size));
			fShownControllerPartLength[pattern][part] = size;
			fControllerPartDirty[pattern][part] = false;
			fBatchesSinceControllerWrite[pattern][part] = 0;
		}
	}
}

// A keep copies what the parts show, which may lag a little behind what is
// held here; anything else is an undo or a patch, which replaces what is held.
void CRecNRun::LoadKeptControllers(int iPattern, TJBox_Value iValue) {
	int length = static_cast<int>(JBox_GetStringLength(iValue));
	if (length > CControllers::kMaxTextLength) {
		length = CControllers::kMaxTextLength;
	}
	JBox_GetSubstring(iValue, 0, static_cast<TJBox_SizeT>(length), fControllerScratch);
	char* kept = fKeptControllerText[iPattern];

	if (fLoaded) {
		bool isShown = true;
		int at = 0;
		for (int part = 0; part < kControllerPartCount && isShown; ++part) {
			const int size = fShownControllerPartLength[iPattern][part];
			isShown = at + size <= length && std::memcmp(fControllerScratch + at, fShownControllerPart[iPattern][part], static_cast<size_t>(size)) == 0;
			at += size;
		}
		isShown = isShown && at == length;
		const bool isHeld = length == fControllerTextLength[iPattern] && std::memcmp(fControllerScratch, fControllerText[iPattern], static_cast<size_t>(length)) == 0;
		if (isShown || isHeld) {
			std::memcpy(kept, fControllerScratch, static_cast<size_t>(length));
			fKeptControllerTextLength[iPattern] = length;
			return;
		}
	}

	fControllers.Load(iPattern, fControllerScratch, length);
	UpdateControllerTexts();
	std::memcpy(kept, fControllerText[iPattern], static_cast<size_t>(fControllerTextLength[iPattern]));
	fKeptControllerTextLength[iPattern] = fControllerTextLength[iPattern];
}

void CRecNRun::LoadEverything() {
	fOn = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fCustomProperties, kOnTag));
	// Never saved, so a song never opens while recording.
	fRec = false;
	fBypassed = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fEnvironment, kJBox_EnvironmentPlayerBypassed));
	fTransportPlaying = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fTransport, kJBox_TransportPlaying));
	fRunning = CanRun() && fTransportPlaying;
	fPatternIndex = static_cast<TJBox_Int32>(JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportPatternIndex));
	fPatternClicks = static_cast<int>(JBox_LoadMOMPropertyAsNumber(fCustomProperties, kPatternClicksTag));
	const CPatternSelection::TReason reason = {
		static_cast<int>(fPatternIndex),
		JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportPatternStartPos),
		fPatternClicks,
	};
	fSelection.Load(reason,
		JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fPatternInput, kJBox_CVInputConnected)),
		JBox_LoadMOMPropertyAsNumber(fPatternInput, kJBox_CVInputValue),
		JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportPlayPos));
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		LoadKeptPattern(pattern, JBox_LoadMOMPropertyByTag(fCustomProperties, kFirstKeptPatternTag + pattern));
		LoadKeptControllers(pattern, JBox_LoadMOMPropertyByTag(fCustomProperties, kFirstKeptControllersTag + pattern));
	}
}

void CRecNRun::HandleDiff(const TJBox_PropertyDiff& iDiff) {
	// Notes are taken in now and handled in Render(), in the order of their
	// frames. A player bypassed by the host receives no notes at all.
	if (iDiff.fObjectRef == fNoteStates) {
		if (fIncomingCount < kMaxIncoming) {
			fIncoming[fIncomingCount++] = JBox_AsNoteEvent(&iDiff);
		}
		return;
	}
	if (iDiff.fObjectRef == fCustomProperties) {
		const TJBox_Tag tag = iDiff.fPropertyTag;
		// Switched off, the player stops; switched on again, it runs if
		// Reason is playing.
		if (tag == kOnTag) {
			fOn = JBox_GetBoolean(iDiff.fCurrentValue);
			fRunning = CanRun() && fTransportPlaying;
		}
		// Each press of REC switches it on, or, if it is on or armed, off,
		// whether the button or Launchnik switched it on. While the device
		// is off or bypassed, REC is inactive and keeps its state.
		else if (tag == kRecTag) {
			if (CanRun()) {
				if (fRec || fLaunchnikRec != kLaunchnikRecOff) {
					fRec = false;
					fLaunchnikRec = kLaunchnikRecOff;
				}
				else {
					fRec = true;
				}
			}
		}
		else if (tag == kPatternClicksTag) {
			fPatternClicks = static_cast<int>(JBox_GetNumber(iDiff.fCurrentValue));
		}
		// Each press of RUN starts or pauses the player on its own.
		else if (tag == kRunTag) {
			if (CanRun()) {
				fRunning = !fRunning;
			}
		}
		else if (tag >= kFirstKeptPatternTag && tag < kFirstKeptPatternTag + kPatternCount) {
			LoadKeptPattern(static_cast<int>(tag - kFirstKeptPatternTag), iDiff.fCurrentValue);
		}
		else if (tag >= kFirstKeptControllersTag && tag < kFirstKeptControllersTag + kPatternCount) {
			LoadKeptControllers(static_cast<int>(tag - kFirstKeptControllersTag), iDiff.fCurrentValue);
		}
		// Controls and switches through Remote, like those on the live inputs.
		else if (tag >= kFirstControlTag && tag < kFirstControlTag + CControllers::kControlCount) {
			fControllers.SetLive(CControllers::kFirstControl + static_cast<int>(tag - kFirstControlTag), static_cast<int>(JBox_GetNumber(iDiff.fCurrentValue)));
		}
		else if (tag >= kFirstSwitchTag && tag < kFirstSwitchTag + CControllers::kSwitchCount) {
			fControllers.SetLive(CControllers::kFirstSwitch + static_cast<int>(tag - kFirstSwitchTag), JBox_GetBoolean(iDiff.fCurrentValue) ? 127 : 0);
		}
		return;
	}
	// Bypassed, the player stops and ignores Run requests; no longer
	// bypassed, it runs if Reason is playing.
	if (iDiff.fObjectRef == fEnvironment && iDiff.fPropertyTag == kJBox_EnvironmentPlayerBypassed) {
		fBypassed = JBox_GetBoolean(iDiff.fCurrentValue);
		fRunning = CanRun() && fTransportPlaying;
		return;
	}
	if (iDiff.fObjectRef != fTransport) {
		return;
	}
	switch (iDiff.fPropertyTag) {
		case kJBox_TransportPatternIndex:
			fPatternIndex = static_cast<TJBox_Int32>(JBox_GetNumber(iDiff.fCurrentValue));
			break;
		// The player starts and stops with Reason's transport. Reason sends
		// no Run request when its transport starts, and a Stop request only
		// when stop is pressed while already stopped (seen in Recon).
		case kJBox_TransportPlaying:
			fTransportPlaying = JBox_GetBoolean(iDiff.fCurrentValue);
			fRunning = CanRun() && fTransportPlaying;
			break;
		// Run requests come, for instance, from the Combinator's Run Pattern
		// Devices button.
		case kJBox_TransportRequestRun:
			fRunning = CanRun();
			break;
		case kJBox_TransportRequestStop:
			fRunning = false;
			break;
	}
}

void CRecNRun::LoadKeptPattern(int iPattern, TJBox_Value iValue) {
	int length = static_cast<int>(JBox_GetStringLength(iValue));
	if (length > CPattern::kMaxTextLength) {
		length = CPattern::kMaxTextLength;
	}
	JBox_GetSubstring(iValue, 0, static_cast<TJBox_SizeT>(length), fScratch);
	CPattern& pattern = fPatterns[iPattern];

	// A keep: what was copied is what this pattern held when the panel last
	// saw it, so it holds no less now. The parts may lag a little behind, so
	// the copy may be shorter than the pattern, leaving the rest unkept.
	if (fLoaded && length >= fKeptLength[iPattern] && pattern.StartsWith(fScratch, length)) {
		fKeptLength[iPattern] = length;
		return;
	}

	// An undo, or a patch being loaded (or the song being opened): the
	// pattern becomes what is kept, and notes not yet kept are dropped,
	// along with those being recorded into it.
	if (iPattern == fRecordingPattern) {
		DropRecordings();
	}
	if (iPattern == fPreviousPattern) {
		fSounding.EndPatternNotes();
	}
	pattern.Load(fScratch, length);
	fKeptLength[iPattern] = pattern.TextLength();
	for (int part = 0; part < kPartCount; ++part) {
		fPartDirty[iPattern][part] = true;
	}
}

void CRecNRun::Render() {
	const TJBox_Float64 tempo = JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTempo);
	const TJBox_Float64 ticksPerFrame = (tempo / 60.0) * kPPQPerCrotchet / fSampleRate;
	const TJBox_Float64 batchTicks = kBatchFrames * ticksPerFrame;
	const TJBox_Float64 playPos = JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportPlayPos);
	const bool followingTransport = fTransportPlaying;
	fInputChosen = false;
	UpdateSelection(playPos);
	HandleRecordMessage(playPos);
	const TJBox_Float64 patternStart = fSelection.Start();
	const int pattern = SelectedPattern();
	fLength = PatternLength();

	// Playback carries on from the previous batch unless the device has just
	// started running, Reason's transport started or jumped, or the pattern
	// or its pattern clip changed. Otherwise the pattern's notes end, and so
	// does recording of notes still held.
	bool carryOn = fRunning && fWasRunning && followingTransport == fWasFollowingTransport &&
		pattern == fPreviousPattern && patternStart == fPreviousPatternStart && !fInputChosen;
	if (carryOn && followingTransport) {
		const TJBox_Float64 distance = playPos - (fPreviousPlayPos + fPreviousBatchTicks);
		carryOn = distance <= kJumpTolerance && distance >= -kJumpTolerance;
	}
	if (!carryOn) {
		fSounding.EndPatternNotes();
		FinishRecordings();
	}
	if (!IsRecording()) {
		FinishRecordings();
	}

	// Started with RUN while Reason is stopped, the pattern plays from its
	// first bar.
	if (fRunning && !followingTransport && (!fWasRunning || fWasFollowingTransport)) {
		fOwnPosition = 0.0;
	}
	fPosition = followingTransport ? playPos - patternStart : fOwnPosition;

	if (fLiveInput.DuplicateSource() >= 0) {
		CopyPattern(fLiveInput.DuplicateSource(), fLiveInput.DuplicateDestination(), pattern);
	}
	if (fLiveInput.PatternToClear() >= 0) {
		ClearPattern(fLiveInput.PatternToClear(), pattern);
	}
	if (fLiveInput.PatternToQuantise() >= 0) {
		QuantisePattern(fLiveInput.PatternToQuantise(), pattern);
	}

	// The controllers come before the notes, so that a key let go of as the
	// pedal comes down is held. A bypassed player holds nothing.
	const TJBox_Float64 controllerPosition = PatternPosition(0.0);
	fControllers.Advance(fRunning, IsRecording(), pattern, controllerPosition < 0.0 ? 0.0 : controllerPosition, fLength, !carryOn);
	fSounding.SetSustain(!fBypassed && fControllers.GetOutputValue(CControllers::kSustain) > 0);

	// Incoming notes in the order of their frames (insertion sort keeps the
	// order of notes on the same frame).
	for (int i = 1; i < fIncomingCount; ++i) {
		const TJBox_NoteEvent note = fIncoming[i];
		int j = i - 1;
		while (j >= 0 && fIncoming[j].fAtFrameIndex > note.fAtFrameIndex) {
			fIncoming[j + 1] = fIncoming[j];
			--j;
		}
		fIncoming[j + 1] = note;
	}
	for (int i = 0; i < fIncomingCount; ++i) {
		HandleIncomingNote(fIncoming[i], ticksPerFrame);
	}
	HandleEarlyNotes(batchTicks, carryOn);

	if (fRunning && pattern >= 0 && fLength > 0) {
		PlayPattern(ticksPerFrame);
	}

	fElapsed += batchTicks;
	if (fRunning && !followingTransport) {
		fOwnPosition += batchTicks;
	}
	fWasRunning = fRunning;
	fWasFollowingTransport = followingTransport;
	fPreviousPlayPos = playPos;
	fPreviousBatchTicks = batchTicks;
	fPreviousPatternStart = patternStart;
	fPreviousPattern = pattern;
}

// Makes iDestination an exact copy of iSource, notes and controllers, what is
// not yet kept included. If the destination is the selected pattern,
// iSelected, the notes it sounds end and the copy plays on from the same
// place; keys held while recording into it start their notes afresh in the
// copy. What is kept of the destination is still kept as far as it is the
// start of the copy; KEEP flashes for the rest.
void CRecNRun::CopyPattern(int iSource, int iDestination, int iSelected) {
	if (iSource < 0 || iSource >= kPatternCount || iDestination < 0 || iDestination >= kPatternCount || iSource == iDestination) {
		return;
	}
	BeforeReplacing(iDestination, iSelected);
	fPatterns[iDestination].Load(fPatterns[iSource].Text(), fPatterns[iSource].TextLength());
	const int length = fControllers.Encode(iSource, fControllerText[iDestination]);
	fControllers.Load(iDestination, fControllerText[iDestination], length);
	AfterReplacing(iDestination);
}

// Empties iPattern, notes and controllers, what is not yet kept included, in
// the same way: KEEP flashes unless the kept pattern was empty already.
void CRecNRun::ClearPattern(int iPattern, int iSelected) {
	if (iPattern < 0 || iPattern >= kPatternCount) {
		return;
	}
	BeforeReplacing(iPattern, iSelected);
	fPatterns[iPattern].Clear();
	fControllers.Clear(iPattern);
	AfterReplacing(iPattern);
}

// Moves the notes of iPattern, and its presses of the sustain pedal, onto the
// nearest semiquaver, what is not yet kept included (see CPattern::Quantise()
// and CControllers::QuantiseSustain()). If it is the selected pattern,
// iSelected, the notes it sounds end and the quantised pattern plays on from
// the same place. Unlike a copy or a clear, notes being recorded into it go
// on as they are: they are recorded where they were played, once they end.
// KEEP flashes unless nothing moved.
void CRecNRun::QuantisePattern(int iPattern, int iSelected) {
	if (iPattern < 0 || iPattern >= kPatternCount || fLength <= 0) {
		return;
	}
	if (iPattern == iSelected || iPattern == fPreviousPattern) {
		fSounding.EndPatternNotes();
	}
	const TJBox_Int32 semiquaver = static_cast<TJBox_Int32>(kPPQPerCrotchet / 4.0);
	fPatterns[iPattern].Quantise(semiquaver, fLength);
	fControllers.QuantiseSustain(iPattern, fLength, semiquaver);
	AfterReplacing(iPattern);
}

void CRecNRun::BeforeReplacing(int iPattern, int iSelected) {
	if (iPattern == iSelected || iPattern == fPreviousPattern) {
		fSounding.EndPatternNotes();
	}
	if (iPattern == fRecordingPattern) {
		TJBox_Int32 start = static_cast<TJBox_Int32>(PatternPosition(0.0));
		if (start < 0) {
			start = 0;
		}
		if (start >= fLength) {
			start = fLength > 0 ? fLength - 1 : 0;
		}
		for (int note = 0; note < 128; ++note) {
			if (fRecordingNote[note]) {
				fRecordingStart[note] = start;
				fRecordingStartTime[note] = fElapsed;
			}
		}
	}
}

void CRecNRun::AfterReplacing(int iPattern) {
	// The notes. The kept pattern is not the start of what is held any
	// more, unless it is the start of the new notes.
	const TJBox_Value kept = JBox_LoadMOMPropertyByTag(fCustomProperties, kFirstKeptPatternTag + iPattern);
	int keptLength = static_cast<int>(JBox_GetStringLength(kept));
	if (keptLength > CPattern::kMaxTextLength) {
		keptLength = CPattern::kMaxTextLength;
	}
	JBox_GetSubstring(kept, 0, static_cast<TJBox_SizeT>(keptLength), fScratch);
	fKeptLength[iPattern] = fPatterns[iPattern].StartsWith(fScratch, keptLength) ? keptLength : -1;
	for (int part = 0; part < kPartCount; ++part) {
		fPartDirty[iPattern][part] = true;
	}

	// The controllers, which UpdateUnkept() compares with what is kept.
	fControllerTextLength[iPattern] = fControllers.Encode(iPattern, fControllerText[iPattern]);
	for (int part = 0; part < kControllerPartCount; ++part) {
		fControllerPartDirty[iPattern][part] = true;
	}
}

void CRecNRun::HandleIncomingNote(const TJBox_NoteEvent& iNote, TJBox_Float64 iTicksPerFrame) {
	const int noteNumber = iNote.fNoteNumber;
	const int frame = iNote.fAtFrameIndex;
	const TJBox_Float64 offset = frame * iTicksPerFrame;
	const TJBox_Float64 time = fElapsed + offset;

	if (iNote.fVelocity == 0) {
		fSounding.KeyUp(noteNumber, frame);
		if (fEarlyNotes.Release(noteNumber, time)) {
			return;
		}
		if (fRecordingNote[noteNumber]) {
			FinishRecording(noteNumber, time);
		}
		return;
	}

	// A played note wins over the same note of the pattern.
	if (fRecordingNote[noteNumber]) {
		FinishRecording(noteNumber, time);
	}
	fSounding.KeyDown(noteNumber, iNote.fVelocity, frame);
	if (!HoldsEarlyNotes()) {
		return;
	}

	const int pattern = SelectedPattern();
	const bool recording = IsRecording() && !fPatterns[pattern].IsFull();
	TJBox_Int32 start = 0;
	if (recording) {
		start = static_cast<TJBox_Int32>(PatternPosition(offset));
		if (start < 0) {
			start = 0;
		}
		if (start >= fLength) {
			start = fLength - 1;
		}
	}
	// With REC on or armed, the note waits in case the pattern's first bar comes
	// within a demisemiquaver; only if it cannot wait is it recorded now.
	if (fEarlyNotes.Strike(noteNumber, iNote.fVelocity, time, recording ? pattern : -1, start)) {
		return;
	}
	if (recording) {
		StartRecording(noteNumber, iNote.fVelocity, start, time, pattern);
	}
}

void CRecNRun::StartRecording(int iNoteNumber, int iVelocity, TJBox_Int32 iStart, TJBox_Float64 iStartTime, int iPattern) {
	if (fRecordingPattern != iPattern) {
		FinishRecordings();
		fRecordingPattern = iPattern;
	}
	fRecordingNote[iNoteNumber] = true;
	fRecordingStart[iNoteNumber] = iStart;
	fRecordingStartTime[iNoteNumber] = iStartTime;
	fRecordingVelocity[iNoteNumber] = static_cast<TJBox_UInt8>(iVelocity);
}

// The early notes: those struck up to a demisemiquaver before the selected
// pattern's first bar, if it comes in this batch, are nudged onto it; those
// that can no longer be are recorded where they were played, if they were
// struck while recording.
void CRecNRun::HandleEarlyNotes(TJBox_Float64 iBatchTicks, bool iCarryOn) {
	const int pattern = SelectedPattern();
	if (IsRecording()) {
		// How far into this batch the first bar comes. Just started a hair
		// past it (a clip launched through the pattern input, on the grid),
		// it came a little before.
		const TJBox_Float64 from = PatternPosition(0.0);
		TJBox_Float64 distance = fLength - from;
		if (from <= 0.0 || (!iCarryOn && from < CEarlyNotes::kWindow)) {
			distance = -from;
		}
		if (distance < iBatchTicks) {
			const TJBox_Float64 barTime = fElapsed + distance;
			const int count = fEarlyNotes.TakeNudged(barTime, fTakenNotes);
			for (int i = 0; i < count; ++i) {
				const CEarlyNotes::TNote& note = fTakenNotes[i];
				if (note.fHeld) {
					if (!fPatterns[pattern].IsFull()) {
						StartRecording(note.fNoteNumber, note.fVelocity, 0, barTime, pattern);
					}
				}
				else {
					TJBox_Float64 length = note.fReleased - barTime;
					if (length < CEarlyNotes::kMinimumNudgedLength) {
						length = CEarlyNotes::kMinimumNudgedLength;
					}
					AddNote(pattern, 0, length, note.fNoteNumber, note.fVelocity);
				}
			}
		}
	}

	const int count = fEarlyNotes.TakeExpired(fElapsed + iBatchTicks, fTakenNotes);
	for (int i = 0; i < count; ++i) {
		const CEarlyNotes::TNote& note = fTakenNotes[i];
		if (note.fPattern < 0) {
			continue;
		}
		const TJBox_Int32 start = static_cast<TJBox_Int32>(note.fPosition);
		if (note.fHeld && IsRecording() && pattern == note.fPattern) {
			StartRecording(note.fNoteNumber, note.fVelocity, start, note.fStruck, note.fPattern);
		}
		else {
			const TJBox_Float64 end = note.fHeld ? fElapsed : note.fReleased;
			AddNote(note.fPattern, start, end - note.fStruck, note.fNoteNumber, note.fVelocity);
		}
	}
}

void CRecNRun::PlayPattern(TJBox_Float64 iTicksPerFrame) {
	const CPattern& pattern = fPatterns[SelectedPattern()];
	const TJBox_Float64 batchTicks = kBatchFrames * iTicksPerFrame;
	const TJBox_Float64 from = PatternPosition(0.0);

	// Notes starting in this batch, which covers the pattern from `from` on,
	// wrapping round at its end.
	for (int i = 0; i < pattern.NoteCount(); ++i) {
		const TRecordedNote& note = pattern.Note(i);
		// After the time signature changed, notes beyond the end do not play.
		if (note.fStart >= fLength) {
			continue;
		}
		TJBox_Float64 offset = note.fStart - from;
		if (offset < 0.0) {
			offset += fLength;
		}
		if (offset >= batchTicks) {
			continue;
		}
		fSounding.StartPatternNote(note.fNoteNumber, note.fVelocity, ClampFrame(offset / iTicksPerFrame), fElapsed + offset + note.fLength);
	}

	fSounding.EndPatternNotesUntil(fElapsed, fElapsed + batchTicks, iTicksPerFrame, kBatchFrames - 1);
}

// A note being recorded ends at iEnd (fElapsed), or at the end of the
// pattern's fourth bar if that comes first.
void CRecNRun::FinishRecording(int iNoteNumber, TJBox_Float64 iEnd) {
	fRecordingNote[iNoteNumber] = false;
	if (fRecordingPattern < 0 || fRecordingPattern >= kPatternCount) {
		return;
	}
	AddNote(fRecordingPattern, fRecordingStart[iNoteNumber], iEnd - fRecordingStartTime[iNoteNumber], iNoteNumber, fRecordingVelocity[iNoteNumber]);
}

// Adds a note to a pattern, at least a tick long and cut off at the end of
// the pattern's fourth bar.
void CRecNRun::AddNote(int iPattern, TJBox_Int32 iStart, TJBox_Float64 iLength, int iNoteNumber, int iVelocity) {
	if (iPattern < 0 || iPattern >= kPatternCount) {
		return;
	}
	TJBox_Int32 length = static_cast<TJBox_Int32>(iLength + 0.5);
	if (length < 1) {
		length = 1;
	}
	if (length > fLength - iStart) {
		length = fLength - iStart;
	}
	if (length < 1) {
		return;
	}
	CPattern& pattern = fPatterns[iPattern];
	const int textLength = pattern.TextLength();
	TRecordedNote note;
	note.fStart = iStart;
	note.fLength = length;
	note.fNoteNumber = static_cast<TJBox_UInt8>(iNoteNumber);
	note.fVelocity = static_cast<TJBox_UInt8>(iVelocity);
	if (pattern.Add(note)) {
		MarkChanged(iPattern, textLength);
	}
}

// Notes still held when recording ends end now.
void CRecNRun::FinishRecordings() {
	for (int noteNumber = 0; noteNumber < 128; ++noteNumber) {
		if (fRecordingNote[noteNumber]) {
			FinishRecording(noteNumber, fElapsed);
		}
	}
}

void CRecNRun::DropRecordings() {
	fEarlyNotes.Clear();
	for (int noteNumber = 0; noteNumber < 128; ++noteNumber) {
		fRecordingNote[noteNumber] = false;
	}
}

// The pattern's text changed from character iFromCharacter on.
void CRecNRun::MarkChanged(int iPattern, int iFromCharacter) {
	const int last = (fPatterns[iPattern].TextLength() - 1) / kPartSize;
	for (int part = iFromCharacter / kPartSize; part <= last && part < kPartCount; ++part) {
		fPartDirty[iPattern][part] = true;
	}
}

void CRecNRun::FlushOutput() {
	fSounding.Sort();
	for (int i = 0; i < fSounding.EventCount(); ++i) {
		const CSoundingNotes::TEvent& event = fSounding.Event(i);
		TJBox_NoteEvent note;
		note.fNoteNumber = event.fNoteNumber;
		note.fVelocity = event.fVelocity;
		note.fAtFrameIndex = static_cast<TJBox_UInt16>(event.fFrame);
		JBox_OutputNoteEvent(note);
	}
}

void CRecNRun::PublishPatterns() {
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		const CPattern& held = fPatterns[pattern];
		for (int part = 0; part < kPartCount; ++part) {
			if (fBatchesSinceWrite[pattern][part] < fBatchesBetweenWrites) {
				++fBatchesSinceWrite[pattern][part];
			}
			if (!fPartDirty[pattern][part] || fBatchesSinceWrite[pattern][part] < fBatchesBetweenWrites) {
				continue;
			}
			const int start = part * kPartSize;
			int size = held.TextLength() - start;
			if (size < 0) {
				size = 0;
			}
			if (size > kPartSize) {
				size = kPartSize;
			}
			const char* text = held.Text() + (size > 0 ? start : 0);
			JBox_SetRTStringData(fPartProperties[pattern][part], static_cast<TJBox_SizeT>(size), reinterpret_cast<const TJBox_UInt8*>(text));
			fPartDirty[pattern][part] = false;
			fBatchesSinceWrite[pattern][part] = 0;
		}
	}
}

// Writes what the display's strings should show of the selected pattern
// where it differs from what they show; without a selected pattern they are
// empty.
void CRecNRun::PublishDisplay() {
	const int pattern = SelectedPattern();
	char length[16];
	int lengthSize = 0;
	char duration[16];
	int durationSize = 0;
	if (pattern >= 0) {
		const TJBox_Int32 ticks = PatternLength();
		lengthSize = WriteDigits(ticks, length);
		const TJBox_Float64 tempo = JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTempo);
		if (tempo > 0.0) {
			const TJBox_Float64 micros = static_cast<TJBox_Float64>(ticks) / (tempo / 60.0 * kPPQPerCrotchet) * 1e6;
			durationSize = WriteDigits(static_cast<long long>(micros + 0.5), duration);
		}
	}
	for (int string = 0; string < kDisplayStringCount; ++string) {
		if (fBatchesSinceDisplayWrite[string] < fBatchesBetweenWrites) {
			++fBatchesSinceDisplayWrite[string];
			continue;
		}
		const char* text = length;
		int size = 0;
		if (pattern >= 0) {
			if (string < kPartCount) {
				TextPart(fPatterns[pattern].Text(), fPatterns[pattern].TextLength(), string, text, size);
			}
			else if (string < kDisplayLengthString) {
				TextPart(fControllerText[pattern], fControllerTextLength[pattern], string - kPartCount, text, size);
			}
			else if (string == kDisplayLengthString) {
				size = lengthSize;
			}
			else {
				text = duration;
				size = durationSize;
			}
		}
		if (size == fShownDisplayLength[string] && std::memcmp(text, fShownDisplay[string], static_cast<size_t>(size)) == 0) {
			continue;
		}
		JBox_SetRTStringData(fDisplayProperties[string], static_cast<TJBox_SizeT>(size), reinterpret_cast<const TJBox_UInt8*>(text));
		std::memcpy(fShownDisplay[string], text, static_cast<size_t>(size));
		fShownDisplayLength[string] = size;
		fBatchesSinceDisplayWrite[string] = 0;
	}
}

// Tells the display where the selected pattern plays or records, as a step
// of display_position: 0 hides the line, 1 to 4096 run from the pattern's
// first beat to its end.
void CRecNRun::UpdateDisplayPosition() {
	int position = 0;
	if (fRunning && SelectedPattern() >= 0 && fLength > 0) {
		TJBox_Float64 at = PatternPosition(0.0);
		if (at < 0.0) {
			at = 0.0;
		}
		position = 1 + static_cast<int>(at / static_cast<TJBox_Float64>(fLength) * 4095.0 + 0.5);
		if (position > 4096) {
			position = 4096;
		}
	}
	if (position != fDisplayPosition) {
		fDisplayPosition = position;
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kDisplayPositionTag, position);
	}
}

// Tells the panel which patterns have notes not yet kept, so that a click
// copies only those.
void CRecNRun::UpdateUnkept() {
	int bits = 0;
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		const bool controllersUnkept = fKeptControllerTextLength[pattern] != fControllerTextLength[pattern] ||
			std::memcmp(fKeptControllerText[pattern], fControllerText[pattern], static_cast<size_t>(fControllerTextLength[pattern])) != 0;
		if (fKeptLength[pattern] != fPatterns[pattern].TextLength() || controllersUnkept) {
			bits |= 1 << pattern;
		}
	}
	if (bits != fUnkeptBits) {
		fUnkeptBits = bits;
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kUnkeptTag, bits);
	}
}

// Tells Reason how long the patterns are, for the pattern clips.
void CRecNRun::UpdatePatternLengths() {
	if (fLength == fWrittenPatternLength || fLength <= 0) {
		return;
	}
	fWrittenPatternLength = fLength;
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		JBox_StoreMOMPropertyAsNumber(fPatternObjects[pattern], kJBox_PatternsLength, fLength);
	}
}

bool CRecNRun::CanRun() const {
	return fOn && !fBypassed;
}

bool CRecNRun::IsRecOn() const {
	return fRec || fLaunchnikRec == kLaunchnikRecOn;
}

// Notes struck while REC is on, or armed by Launchnik, wait to be nudged.
bool CRecNRun::HoldsEarlyNotes() const {
	return IsRecOn() || fLaunchnikRec == kLaunchnikRecArmed;
}

bool CRecNRun::IsRecording() const {
	return fRunning && IsRecOn() && SelectedPattern() >= 0 && fLength > 0;
}

// Launchnik's record message, ignored while the device is off or bypassed.
// Record plays the selected pattern from its first bar from now, on the grid,
// running the device if it is not; notes struck while armed are nudged onto
// that bar. Stop switches off only what Launchnik switched on.
void CRecNRun::HandleRecordMessage(TJBox_Float64 iPlayPos) {
	if (fRecordMessage == CLiveInput::kNoRecordMessage || !CanRun()) {
		return;
	}
	switch (fRecordMessage) {
		case CLiveInput::kRecordStop:
			fLaunchnikRec = kLaunchnikRecOff;
			break;
		case CLiveInput::kRecordArmed:
			fLaunchnikRec = kLaunchnikRecArmed;
			break;
		case CLiveInput::kRecord:
			fLaunchnikRec = kLaunchnikRecOn;
			fRunning = true;
			fSelection.Relaunch(fTransportPlaying ? iPlayPos : 0.0);
			fInputChosen = true;
			fOwnPosition = 0.0;
			break;
		default:
			break;
	}
}

int CRecNRun::SelectedPattern() const {
	return fSelection.Selected();
}

// Reason's selection or the pattern input's, whichever changed last. A
// pattern the input chooses plays from its first bar from now; while Reason's
// transport is stopped, from where the transport starts, or, started with
// RUN, from now.
void CRecNRun::UpdateSelection(TJBox_Float64 iPlayPos) {
	const CPatternSelection::TReason reason = {
		static_cast<int>(fPatternIndex),
		JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportPatternStartPos),
		fPatternClicks,
	};
	const bool chosen = fSelection.Update(reason,
		JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fPatternInput, kJBox_CVInputConnected)),
		JBox_LoadMOMPropertyAsNumber(fPatternInput, kJBox_CVInputValue),
		iPlayPos);
	if (chosen) {
		fInputChosen = true;
		fOwnPosition = 0.0;
	}
	if (fSelection.FromInput() && fTransportPlaying && !fWasFollowingTransport) {
		fSelection.SetInputStart(iPlayPos);
	}
}

// Four bars of Reason's time signature, a bar being as many of its beats as
// the numerator says.
TJBox_Int32 CRecNRun::PatternLength() const {
	int numerator = static_cast<int>(JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTimeSignatureNumerator));
	int denominator = static_cast<int>(JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTimeSignatureDenominator));
	if (numerator <= 0 || denominator <= 0) {
		numerator = 4;
		denominator = 4;
	}
	const TJBox_Int32 beat = static_cast<TJBox_Int32>(kPPQPerCrotchet) * 4 / denominator;
	return kBarsPerPattern * numerator * beat;
}

// Where in the pattern the current batch is, iOffset ticks after its start.
TJBox_Float64 CRecNRun::PatternPosition(TJBox_Float64 iOffset) const {
	if (fLength <= 0) {
		return 0.0;
	}
	const TJBox_Float64 length = static_cast<TJBox_Float64>(fLength);
	TJBox_Float64 position = fPosition + iOffset;
	// Just before the first bar of a pattern the pattern input chose, which
	// starts on the grid: not yet playing, rather than at its end.
	if (position < 0.0 && position > -CPatternSelection::kStartGrid) {
		return position;
	}
	position -= length * static_cast<TJBox_Float64>(static_cast<long long>(position / length));
	if (position < 0.0) {
		position += length;
	}
	return position;
}

void CRecNRun::UpdateLights() {
	// Frame 0 of the pattern buttons has none lit, frames 1 to 8 one each.
	const int patternLightFrame = SelectedPattern() + 1;
	if (patternLightFrame != fPatternLightFrame) {
		fPatternLightFrame = patternLightFrame;
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kPatternLightFrameTag, patternLightFrame);
	}

	// A player that is off or bypassed should look inactive.
	const int runLightFrame = !CanRun() ? kButtonFrameInactive : (fRunning ? kButtonFrameLit : kButtonFrameUnlit);
	if (runLightFrame != fRunLightFrame) {
		fRunLightFrame = runLightFrame;
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kRunLightFrameTag, runLightFrame);
	}

	// Armed by Launchnik, REC flashes: lit for the first quaver of every
	// crotchet, as Launchnik's lights flash.
	int recLightFrame = kButtonFrameUnlit;
	if (!CanRun()) {
		recLightFrame = kButtonFrameInactive;
	}
	else if (IsRecOn()) {
		recLightFrame = kButtonFrameLit;
	}
	else if (fLaunchnikRec == kLaunchnikRecArmed) {
		const TJBox_Float64 inCrotchet = fElapsed - kPPQPerCrotchet * static_cast<TJBox_Float64>(static_cast<long long>(fElapsed / kPPQPerCrotchet));
		recLightFrame = inCrotchet < kPPQPerCrotchet / 2.0 ? kButtonFrameLit : kButtonFrameUnlit;
	}
	if (recLightFrame != fRecLightFrame) {
		fRecLightFrame = recLightFrame;
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kRecLightFrameTag, recLightFrame);
	}

	// While anything is not yet kept, KEEP flashes: lit first, then changing
	// every quarter of a second, whatever the transport or the device does.
	int keepLightFrame = kButtonFrameInactive;
	if (fUnkeptBits > 0) {
		const TJBox_Float64 framesPerChange = kKeepFlashSeconds * fSampleRate;
		keepLightFrame = fKeepFlashFrames < framesPerChange ? kButtonFrameLit : kButtonFrameUnlit;
		fKeepFlashFrames += kBatchFrames;
		if (fKeepFlashFrames >= 2.0 * framesPerChange) {
			fKeepFlashFrames -= 2.0 * framesPerChange;
		}
	}
	else {
		fKeepFlashFrames = 0.0;
	}
	if (keepLightFrame != fKeepLightFrame) {
		fKeepLightFrame = keepLightFrame;
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kKeepLightFrameTag, keepLightFrame);
	}
}
