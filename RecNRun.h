#pragma once

#include "Jukebox.h"
#include "Pattern.h"
#include "Controllers.h"
#include "LiveInput.h"
#include "PatternSelection.h"
#include "EarlyNotes.h"
#include "SoundingNotes.h"
#include "Steps.h"
#include "TakeQuantisation.h"
#include "NextTake.h"

// Launchnik Rec'n'Run, a Player that records notes into eight patterns and
// plays them back; vocabulary follows CONTEXT.md.
//
// The realtime code cannot write anything that is saved, so recorded notes
// live here until a click on the panel keeps them: each pattern is shown, as
// text, in realtime strings that the click copies into the kept pattern
// strings (display.lua). A change of a kept pattern comes back here. If it is
// the start of what this pattern holds, at least as long as the last one, it
// is a keep; otherwise it is an undo or a patch being loaded, and the pattern
// is loaded from it, dropping whatever was not yet kept.
//
// Controllers are kept the same way, in strings of their own, but recording
// replaces steps rather than adding at the end: a kept text that is what the
// realtime code holds, or last showed, is a keep; any other is an undo or a
// patch, and is loaded.
//
// Notes and controllers also arrive on the live inputs (CLiveInput); notes are
// handled like those of a keyboard, controllers go to CControllers, which
// drives the controller outputs. What its sustain output emits holds the notes
// of CSoundingNotes (see docs/adr/0001).
//
// The selected pattern is Reason's own or the pattern input's, whichever
// changed last (CPatternSelection, docs/adr/0002).
//
// Launchnik's record messages arrive on the control input (CLiveInput):
// armed, record and stop. They switch REC beside the REC button, whichever
// changed last winning (CONTEXT.md, "Record message").
//
// Launchnik's quantise and quantisation messages give a pattern a
// quantisation, which plays its notes and sustain where it puts them, the
// notes as recorded staying as they are (CONTEXT.md, "Quantisation",
// docs/adr/0005).
//
// Launchnik's duplicate messages arrive there too: each makes one pattern an
// exact copy of another, notes and controllers, at once, whatever the device
// is doing (CONTEXT.md, "Duplicate message").
//
// UNDO takes back the newest step not yet kept: a take, or what a duplicate,
// clear or quantise message changed (CSteps, CONTEXT.md, "UNDO",
// docs/adr/0006). A click on it and Launchnik's undo message do the same.
//
// The display shows the selected pattern from realtime strings of its own,
// a mirror of the selected pattern's texts and its length in ticks; it lists
// only the length and a revision, which changes once the mirror is written,
// and loads the mirror itself (docs/adr/0003). DisplayPanel.cpp draws it.
//
// Every pattern plays in step with the song position: its first bar falls
// on bar 1 of the song and again each time its length has gone by, however
// it starts. Its length, 1 to 16 bars, is decided when recording starts into
// it while it is empty, and kept in its texts (docs/adr/0004).
//
// Notes struck while REC is on wait in CEarlyNotes for a demisemiquaver
// before they are recorded, so that one struck a hair before the pattern's
// first bar can be nudged onto it, and one struck while armed onto the
// moment recording starts (CONTEXT.md, "Nudge").
class CRecNRun {
public:
	explicit CRecNRun(TJBox_Float64 iSampleRate);

	void RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);

	static const int kPatternCount = 8;
	// Parts of the realtime strings showing a pattern, of kPartSize characters.
	static const int kPartCount = 5;
	static const int kPartSize = 2048;
	static const int kControllerPartCount = 8;
	// The display's realtime strings: the parts of the notes, then those of
	// the controllers, then the pattern's length in ticks, then how long it
	// lasts at the current tempo in microseconds, for the playhead, then the
	// revision of the mirror.
	static const int kDisplayLengthString = kPartCount + kControllerPartCount;
	static const int kDisplayDurationString = kDisplayLengthString + 1;
	static const int kDisplayRevisionString = kDisplayDurationString + 1;
	static const int kDisplayStringCount = kDisplayRevisionString + 1;

private:
	void LoadEverything();
	void HandleDiff(const TJBox_PropertyDiff& iDiff);
	void LoadKeptPattern(int iPattern, TJBox_Value iValue);
	void LoadKeptControllers(int iPattern, TJBox_Value iValue);
	void ReceiveLiveInputs();
	void UpdateSelection();
	void HandleRecordMessage();
	// A pattern's length in bars, in its notes and its controllers alike.
	void SetPatternBars(int iPattern, int iBars);
	// After a kept text is loaded: the notes' length wins, or, without notes,
	// the controllers'.
	void ReconcileBars(int iPattern);
	bool IsEmpty(int iPattern) const;
	void NudgeOntoRecordStart();
	TJBox_Int32 StartInPattern(TJBox_Float64 iOffset) const;
	void CopyPattern(int iSource, int iDestination, int iSelected);
	void ClearPattern(int iPattern, int iSelected);
	void QuantisePattern(int iPattern, int iSelected);
	void BakePattern(int iPattern);
	void EndTakes(int iSelected, bool iNewTake);
	void CatchUpMovedNotes(int iPattern, int iFirst);
	// What copying onto a pattern and clearing it have in common: before,
	// ending what it sounds and restarting what is recorded into it; after,
	// working out what of it is kept.
	void BeforeReplacing(int iPattern, int iSelected);
	void AfterReplacing(int iPattern);
	// What iPattern holds now, notes and controllers, for CSteps.
	CSteps::TState StateOf(int iPattern) const;
	// Begins a take when recording into iSelected starts, or into another
	// pattern, or goes on after a step ended the one there was.
	void UpdateTake(int iSelected);
	// Takes back the newest step; iSelected as for CopyPattern().
	void Undo(int iSelected);
	// Every keep, and every undo or patch in Reason, forgets all steps.
	void ForgetSteps();
	void UpdateControllerTexts();
	void PublishControllers();
	void PublishDisplay();
	void UpdateDisplayPosition();
	void WriteControllerOutputs();
	void Render();
	void HandleIncomingNote(const TJBox_NoteEvent& iNote, TJBox_Float64 iTicksPerFrame);
	void PlayPattern(TJBox_Float64 iTicksPerFrame);
	void FinishRecording(int iNoteNumber, TJBox_Float64 iEnd);
	void StartRecording(int iNoteNumber, int iVelocity, TJBox_Int32 iStart, TJBox_Float64 iStartTime, int iPattern);
	void AddNote(int iPattern, TJBox_Int32 iStart, TJBox_Float64 iLength, int iNoteNumber, int iVelocity);
	void HandleEarlyNotes(TJBox_Float64 iBatchTicks, bool iCarryOn);
	void RecordEarlyNote(const CEarlyNotes::TNote& iNote, int iPattern, TJBox_Int32 iStart, TJBox_Float64 iStartTime);
	void FinishRecordings();
	void DropRecordings();
	void MarkChanged(int iPattern, int iFromCharacter);
	void FlushOutput();
	void PublishPatterns();
	void UpdateUnkept();
	void UpdatePatternLengths();
	void UpdateLights();
	bool CanRun() const;
	bool IsRecOn() const;
	bool HoldsEarlyNotes() const;
	bool IsRecording() const;
	int SelectedPattern() const;
	// A bar of Reason's time signature, and a pattern, in ticks.
	TJBox_Int32 BarLength() const;
	TJBox_Int32 PatternLength(int iPattern) const;
	TJBox_Float64 PatternPosition(TJBox_Float64 iOffset) const;

	TJBox_ObjectRef fCustomProperties;
	TJBox_ObjectRef fTransport;
	TJBox_ObjectRef fEnvironment;
	TJBox_ObjectRef fNoteStates;
	TJBox_ObjectRef fPatternObjects[kPatternCount];
	TJBox_PropertyRef fPartProperties[kPatternCount][kPartCount];
	TJBox_PropertyRef fControllerPartProperties[kPatternCount][kControllerPartCount];
	TJBox_ObjectRef fLiveInputs[3];
	TJBox_ObjectRef fPatternInput;
	TJBox_ObjectRef fControllerOutputs[CControllers::kControllerCount];

	const TJBox_Float64 fSampleRate;

	bool fLoaded = false;
	bool fOn = true;
	bool fRunning = false;
	// REC as switched with the REC button, which is a press, and as
	// Launchnik's record messages switch it; the last change wins.
	bool fRec = false;
	enum ELaunchnikRec {
		kLaunchnikRecOff,
		kLaunchnikRecArmed,
		kLaunchnikRecOn
	};
	ELaunchnikRec fLaunchnikRec = kLaunchnikRecOff;
	CLiveInput::ERecordMessage fRecordMessage = CLiveInput::kNoRecordMessage;
	// The length an empty pattern takes when recording starts into it: four
	// bars after a click on REC, Launchnik's after its record message.
	int fRecBars = CPattern::kDefaultBars;
	// The quantisation an empty pattern takes when the take recorded into it
	// ends: off after a click on REC, the last quantisation message's after
	// Launchnik's record message; and the pattern waiting for it.
	TQuantisation fRecQuantisation;
	CTakeQuantisation fTakeQuantisation;
	// The pattern whose take (CPattern::BeginTake()) goes on, or -1.
	int fNotesTakeInto = -1;
	TRecordedNote fMovedNotes[CPattern::kMaxNotes];
	// Whether Launchnik's record message started recording in this batch.
	bool fRecordStarting = false;
	bool fTransportPlaying = false;
	bool fBypassed = false;
	// Reason's selection as the diffs bring it; which pattern is selected is
	// fSelection's to say.
	TJBox_Int32 fPatternIndex = 0;
	int fPatternClicks = 0;
	CPatternSelection fSelection;

	// The steps UNDO can take back, and the pattern recording goes into as
	// UpdateTake() last saw it, or -1. Clicks on UNDO are counted round and
	// round in three steps, so that undoing one in Reason, which counts back,
	// is no click (see motherboard_def.lua).
	CSteps fSteps;
	int fTakeInto = -1;
	// Whether a take began in this batch, and whether Launchnik's record
	// message, sent again without a stop, starts one in it.
	bool fTakeBegan = false;
	bool fNextTakeStarts = false;
	CNextTake fNextTake;
	int fUndoClicks = 0;
	bool fUndoClicked = false;

	// The patterns as held here, and how much of each one's text is kept.
	CPattern fPatterns[kPatternCount];
	int fKeptLength[kPatternCount] = {};
	// Parts to be written to the realtime strings, and how many batches ago
	// each was last written: the host takes at most one write per 25 ms.
	bool fPartDirty[kPatternCount][kPartCount] = {};
	int fBatchesSinceWrite[kPatternCount][kPartCount] = {};
	int fBatchesBetweenWrites = 1;

	// Playback, as of the end of the previous batch. fElapsed counts ticks
	// (15360 PPQ) since the device was created and never jumps; it times the
	// ends of notes.
	TJBox_Float64 fElapsed = 0.0;
	bool fWasRunning = false;
	bool fWasFollowingTransport = false;
	TJBox_Float64 fPreviousPlayPos = 0.0;
	TJBox_Float64 fPreviousBatchTicks = 0.0;
	int fPreviousPattern = -1;
	// While running without Reason's transport: the position at the start of
	// this batch, counted from when it started running. Otherwise it is
	// Reason's play position.
	TJBox_Float64 fOwnPosition = 0.0;
	TJBox_Float64 fPosition = 0.0;
	// The selected pattern's length in ticks, 0 without one.
	TJBox_Int32 fLength = 0;

	// Notes sounding; the pattern's end at fElapsed.
	CSoundingNotes fSounding;
	// Notes being recorded: where they started in the pattern, when
	// (fElapsed), and how hard; all into fRecordingPattern.
	bool fRecordingNote[128] = {};
	TJBox_Int32 fRecordingStart[128] = {};
	TJBox_Float64 fRecordingStartTime[128] = {};
	TJBox_UInt8 fRecordingVelocity[128] = {};
	int fRecordingPattern = -1;
	// Notes struck while REC is on, not yet recorded (see above).
	CEarlyNotes fEarlyNotes;
	CEarlyNotes::TNote fTakenNotes[CEarlyNotes::kMaxNotes];

	// Notes received in this batch, put in the order of their frames.
	static const int kMaxIncoming = 256;
	TJBox_NoteEvent fIncoming[kMaxIncoming];
	int fIncomingCount = 0;

	char fScratch[CPattern::kMaxTextLength + 1] = {};

	// The controllers, what arrives on the live inputs, and the controllers'
	// texts: as held here, as kept, and as last shown in each part.
	CControllers fControllers;
	CLiveInput fLiveInput;
	char fControllerText[kPatternCount][CControllers::kMaxTextLength + 1] = {};
	int fControllerTextLength[kPatternCount] = {};
	char fKeptControllerText[kPatternCount][CControllers::kMaxTextLength + 1] = {};
	int fKeptControllerTextLength[kPatternCount] = {};
	char fShownControllerPart[kPatternCount][kControllerPartCount][kPartSize] = {};
	int fShownControllerPartLength[kPatternCount][kControllerPartCount] = {};
	bool fControllerPartDirty[kPatternCount][kControllerPartCount] = {};
	int fBatchesSinceControllerWrite[kPatternCount][kControllerPartCount] = {};
	char fControllerScratch[CControllers::kMaxTextLength + 1] = {};
	double fWrittenControllerOutputs[CControllers::kControllerCount] = {};

	// The display's strings as last written, and how many batches ago.
	TJBox_PropertyRef fDisplayProperties[kDisplayStringCount];
	char fShownDisplay[kDisplayStringCount][kPartSize] = {};
	int fShownDisplayLength[kDisplayStringCount] = {};
	int fBatchesSinceDisplayWrite[kDisplayStringCount] = {};
	// Changed whenever any other display string is written; written once
	// they are all as they should be.
	long long fDisplayRevision = 0;
	bool fDisplayRevisionDue = false;

	int fDisplayPosition = -1;
	int fPatternLightFrame = -1;
	int fRunLightFrame = -1;
	int fRecLightFrame = -1;
	int fKeepLightFrame = -1;
	int fUndoLightFrame = -1;
	int fUnkeptBits = -1;
	// Frames UNDO stays lit for after an undo.
	TJBox_Float64 fUndoLitFrames = 0.0;
	// Frames since KEEP started flashing, less whole flashes (lit and unlit).
	TJBox_Float64 fKeepFlashFrames = 0.0;
	TJBox_Int32 fWrittenPatternLength[kPatternCount] = { -1, -1, -1, -1, -1, -1, -1, -1 };
};
