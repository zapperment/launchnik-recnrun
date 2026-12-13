#pragma once

#include "PolyCV.h"

// Vocabulary follows CONTEXT.md: live inputs, controllers.
//
// Reads the three live inputs once a batch and tells what arrived: notes,
// from Poly CV (Blamsoft's PolyCV.h, any channel) or from ordinary
// monophonic gate and note CV, and controllers, from the control output of
// Launchnik, which extends Poly CV with controller pairs (see Launchnik's ADR
// 0014). Knows nothing of the host but its types, so that it can be tested on
// the command line.
class CLiveInput {
public:
	struct TNote {
		unsigned char fNoteNumber;
		// 1..127 starts the note, 0 ends it.
		unsigned char fVelocity;
	};
	struct TControllerChange {
		// As numbered in CControllers.
		int fController;
		// Pitch bend 0..16383, a switch, sustain and the
		// foot switch 0 or 127, the others 0..127.
		int fValue;
	};

	// Controller numbers on Launchnik's control output.
	static const int kModWheelNumber = 1;
	static const int kExpressionNumber = 11;
	static const int kPitchBendMSBNumber = 14;
	static const int kAftertouchNumber = 15;
	static const int kPitchBendLSBNumber = 46;
	static const int kSustainNumber = 64;
	static const int kFootSwitchNumber = 68;
	// Launchnik's record message (see Launchnik's ADR 0014): 0 stop, 64
	// armed, 127 record.
	static const int kRecordNumber = 102;
	// Launchnik's duplicate message (see Launchnik's ADR 0014): 0 for none,
	// 1..64 for a copy, 8 times the source pattern less 8, plus the
	// destination pattern, followed by 0.
	static const int kDuplicateNumber = 103;
	// Launchnik's clear message (see Launchnik's ADR 0014): 0 for none,
	// 1..8 for the pattern to erase, followed by 0.
	static const int kClearNumber = 104;
	// Launchnik's quantise message (see Launchnik's ADR 0018): 0 for none,
	// 1..8 for the pattern to quantise, followed by 0.
	static const int kQuantiseNumber = 105;
	// Launchnik's length message (see Launchnik's ADR 0014): the length of
	// its switch intervals in bars, 1, 2, 4, 8 or 16, sent before a record.
	static const int kLengthNumber = 106;
	// Launchnik's quantisation message (see Launchnik's ADR 0019): 0 for off,
	// 1..84 for a quantisation (TQuantisation::MessageValue()), sent before
	// each quantise message and each record message that starts recording.
	static const int kQuantisationNumber = 107;
	// Launchnik's undo message (see Launchnik's ADR 0020): 0 for none, 1 to
	// undo, followed by 0.
	static const int kUndoNumber = 108;
	// Launchnik's bake message (see Launchnik's ADR 0022): 0 for none, 1..8
	// for the pattern to bake, followed by 0.
	static const int kBakeNumber = 109;
	static const int kDefaultBars = 4;
	static const int kNumberChannel = 0;
	static const int kValueChannel = 1;

	// What a record message asks for.
	enum ERecordMessage {
		kNoRecordMessage = -1,
		kRecordStop = 0,
		kRecordArmed = 1,
		kRecord = 2
	};

	CLiveInput();

	// One batch of the three inputs: whether each is connected, and its value.
	void Receive(bool iGateConnected, float iGate, bool iNoteConnected, float iNote, bool iControlConnected, float iControl);

	// What arrived in the last batch.
	int NoteCount() const { return fNoteCount; }
	const TNote& Note(int iIndex) const { return fNotes[iIndex]; }
	int ControllerChangeCount() const { return fChangeCount; }
	const TControllerChange& ControllerChange(int iIndex) const { return fChanges[iIndex]; }
	// The last record message in the batch; unplugging the control input is a
	// stop.
	ERecordMessage RecordMessage() const { return fRecordMessage; }
	// The patterns, 0..7, that the duplicate message of the last batch asks
	// to copy from and onto, or -1 if there was none.
	int DuplicateSource() const { return fDuplicateSource; }
	int DuplicateDestination() const { return fDuplicateDestination; }
	// The pattern, 0..7, that the clear message of the last batch asks to
	// erase, or -1 if there was none.
	int PatternToClear() const { return fPatternToClear; }
	// The pattern, 0..7, that the quantise message of the last batch asks to
	// quantise, or -1 if there was none.
	int PatternToQuantise() const { return fPatternToQuantise; }
	// Whether the undo message of the last batch asks to undo.
	bool UndoRequested() const { return fUndoRequested; }
	// The pattern, 0..7, that the bake message of the last batch asks to
	// bake, or -1 if there was none.
	int PatternToBake() const { return fPatternToBake; }
	// The length the last length message brought, in bars; four bars until
	// one arrives, and once the control input is unplugged.
	int RecordBars() const { return fRecordBars; }
	// The quantisation the last quantisation message brought; off until one
	// arrives, and once the control input is unplugged.
	int QuantisationValue() const { return fQuantisationValue; }

private:
	void AddNote(int iNoteNumber, int iVelocity);
	void AddChange(int iController, int iValue);
	void ReleasePolyNotes();
	void ReceivePoly(float iGate, float iNote);
	void ReceiveMono(bool iGateConnected, float iGate, bool iNoteConnected, float iNote);
	void ReceiveControl(bool iConnected, float iControl);
	void ApplyController(int iNumber, int iValue);

	PolyCV_receiver_t fPolyNotes;
	PolyCV_receiver_t fPolyControl;
	bool fPolyGateValid;
	bool fPolyNoteValid;
	bool fControlValid;
	// Notes started through Poly CV and not yet ended.
	bool fPolyHeld[128];
	// The note sounding through monophonic CV, or -1.
	int fMonoNote;
	// The controller number and value last seen on the control input, and the
	// least significant bits of pitch bend.
	int fNumber;
	int fValue;
	int fPitchBendLSB;

	static const int kMaxNotes = 256;
	TNote fNotes[kMaxNotes];
	int fNoteCount;
	static const int kMaxChanges = 32;
	TControllerChange fChanges[kMaxChanges];
	int fChangeCount;
	ERecordMessage fRecordMessage;
	// The duplicate message last seen, 0 once unplugged; a copy is asked for
	// when it changes to 1..64.
	int fDuplicateValue;
	int fDuplicateSource;
	int fDuplicateDestination;
	int fClearValue;
	int fPatternToClear;
	int fQuantiseValue;
	int fPatternToQuantise;
	int fUndoValue;
	bool fUndoRequested;
	int fBakeValue;
	int fPatternToBake;
	int fRecordBars;
	int fQuantisationValue;
};
