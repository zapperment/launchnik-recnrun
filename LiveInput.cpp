#include "LiveInput.h"
#include "Quantisation.h"
#include "Controllers.h"

namespace {

int Clamp(int iValue, int iMin, int iMax) {
	return iValue < iMin ? iMin : (iValue > iMax ? iMax : iValue);
}

// A value of a monophonic gate or note CV, 0 to 1, as 0 to 127.
int SevenBits(float iValue) {
	return Clamp(static_cast<int>(iValue * 127.0f + 0.5f), 0, 127);
}

// The numbers of the controls and switches on Launchnik's control output.
const int kControlNumbers[CControllers::kControlCount] = { 71, 72, 73, 74, 89, 90, 91, 92 };
const int kSwitchNumbers[CControllers::kSwitchCount] = { 75, 76, 77, 78, 93, 94, 95, 96 };

// A note sounds on a monophonic gate without a note cable at middle C.
const int kDefaultMonoNote = 60;

} // namespace

CLiveInput::CLiveInput()
	:
	fPolyGateValid(false),
	fPolyNoteValid(false),
	fControlValid(false),
	fMonoNote(-1),
	fNumber(0),
	fValue(0),
	fPitchBendLSB(0),
	fNoteCount(0),
	fChangeCount(0),
	fRecordMessage(kNoRecordMessage),
	fDuplicateValue(0),
	fDuplicateSource(-1),
	fDuplicateDestination(-1),
	fClearValue(0),
	fPatternToClear(-1),
	fQuantiseValue(0),
	fPatternToQuantise(-1),
	fUndoValue(0),
	fUndoRequested(false),
	fBakeValue(0),
	fPatternToBake(-1),
	fRecordBars(kDefaultBars),
	fQuantisationValue(0)
{
	for (bool& held : fPolyHeld) {
		held = false;
	}
}

void CLiveInput::AddNote(int iNoteNumber, int iVelocity) {
	if (fNoteCount < kMaxNotes && iNoteNumber >= 0 && iNoteNumber < 128) {
		fNotes[fNoteCount].fNoteNumber = static_cast<unsigned char>(iNoteNumber);
		fNotes[fNoteCount].fVelocity = static_cast<unsigned char>(Clamp(iVelocity, 0, 127));
		++fNoteCount;
	}
}

void CLiveInput::AddChange(int iController, int iValue) {
	// A later change of the same controller in the same batch replaces it.
	for (int i = 0; i < fChangeCount; ++i) {
		if (fChanges[i].fController == iController) {
			fChanges[i].fValue = iValue;
			return;
		}
	}
	if (fChangeCount < kMaxChanges) {
		fChanges[fChangeCount].fController = iController;
		fChanges[fChangeCount].fValue = iValue;
		++fChangeCount;
	}
}

void CLiveInput::Receive(bool iGateConnected, float iGate, bool iNoteConnected, float iNote, bool iControlConnected, float iControl) {
	fNoteCount = 0;
	fChangeCount = 0;
	fRecordMessage = kNoRecordMessage;
	fDuplicateSource = -1;
	fDuplicateDestination = -1;
	fPatternToClear = -1;
	fPatternToQuantise = -1;
	fUndoRequested = false;
	fPatternToBake = -1;

	// Poly CV needs both cables, each with its own handshake; a cable that is
	// unplugged or not negative needs the handshake again.
	if (iGateConnected && iGate < 0.0f) {
		fPolyGateValid = fPolyNotes.gate_handshake(iGate) == POLYCV_VERSION;
	}
	else {
		fPolyNotes.reset_gate_handshake();
		fPolyGateValid = false;
	}
	if (iNoteConnected && iNote < 0.0f) {
		fPolyNoteValid = fPolyNotes.note_handshake(iNote) == POLYCV_VERSION;
	}
	else {
		fPolyNotes.reset_note_handshake();
		fPolyNoteValid = false;
	}

	if (fPolyGateValid && fPolyNoteValid) {
		ReceivePoly(iGate, iNote);
	}
	else {
		// Unplugging ends every note that came through Poly CV.
		ReleasePolyNotes();
		ReceiveMono(iGateConnected, iGate, iNoteConnected, iNote);
	}
	ReceiveControl(iControlConnected, iControl);
}

void CLiveInput::ReleasePolyNotes() {
	for (int noteNumber = 0; noteNumber < 128; ++noteNumber) {
		if (fPolyHeld[noteNumber]) {
			fPolyHeld[noteNumber] = false;
			AddNote(noteNumber, 0);
		}
	}
}

void CLiveInput::ReceivePoly(float iGate, float iNote) {
	// Ordinary CV and Poly CV never come through at once.
	if (fMonoNote >= 0) {
		AddNote(fMonoNote, 0);
		fMonoNote = -1;
	}
	fPolyNotes.receive_values(iNote, iGate);
	PolyCV_event_t event;
	while (fPolyNotes.pop_event(&event)) {
		const int noteNumber = event.note;
		if (event.gate > 0) {
			fPolyHeld[noteNumber] = true;
			AddNote(noteNumber, event.gate);
		}
		else if (fPolyHeld[noteNumber]) {
			fPolyHeld[noteNumber] = false;
			AddNote(noteNumber, 0);
		}
	}
}

// A gate above 0 sounds a note, as hard as the gate is high, at the note CV's
// note; a change of note while the gate is open ends one note and starts the
// next.
void CLiveInput::ReceiveMono(bool iGateConnected, float iGate, bool iNoteConnected, float iNote) {
	const bool open = iGateConnected && iGate > 0.0f;
	if (!open) {
		if (fMonoNote >= 0) {
			AddNote(fMonoNote, 0);
			fMonoNote = -1;
		}
		return;
	}
	const int noteNumber = iNoteConnected && iNote >= 0.0f ? SevenBits(iNote) : kDefaultMonoNote;
	if (noteNumber == fMonoNote) {
		return;
	}
	if (fMonoNote >= 0) {
		AddNote(fMonoNote, 0);
	}
	fMonoNote = noteNumber;
	const int velocity = SevenBits(iGate);
	AddNote(noteNumber, velocity > 0 ? velocity : 1);
}

void CLiveInput::ReceiveControl(bool iConnected, float iControl) {
	if (!iConnected || iControl >= 0.0f) {
		fPolyControl.reset_note_handshake();
		// Unplugging puts the pedals that are on or off off, and stops
		// recording.
		if (fControlValid) {
			AddChange(CControllers::kSustain, 0);
			AddChange(CControllers::kFootSwitch, 0);
			fRecordMessage = kRecordStop;
		}
		fDuplicateValue = 0;
		fClearValue = 0;
		fQuantiseValue = 0;
		fUndoValue = 0;
		fBakeValue = 0;
		fRecordBars = kDefaultBars;
		fQuantisationValue = 0;
		fControlValid = false;
		return;
	}
	if (!fControlValid) {
		fControlValid = fPolyControl.note_handshake(iControl) == POLYCV_VERSION;
		return;
	}
	// A batch carries a controller's number and its value; an event comes only
	// for whichever of the two changed, so any event sets the controller
	// numbered to the value.
	fPolyControl.receive_note_value(iControl);
	bool changed = false;
	PolyCV_event_t event;
	while (fPolyControl.pop_event(&event)) {
		if (event.channel == kNumberChannel) {
			fNumber = event.note;
			changed = true;
		}
		else if (event.channel == kValueChannel) {
			fValue = event.note;
			changed = true;
		}
	}
	if (changed) {
		ApplyController(fNumber, fValue);
	}
}

void CLiveInput::ApplyController(int iNumber, int iValue) {
	if (iNumber == kRecordNumber) {
		fRecordMessage = iValue < 32 ? kRecordStop : (iValue < 96 ? kRecordArmed : kRecord);
		return;
	}
	if (iNumber == kDuplicateNumber) {
		if (iValue != fDuplicateValue && iValue >= 1 && iValue <= 64) {
			fDuplicateSource = (iValue - 1) / 8;
			fDuplicateDestination = (iValue - 1) % 8;
		}
		fDuplicateValue = iValue;
		return;
	}
	if (iNumber == kClearNumber) {
		if (iValue != fClearValue && iValue >= 1 && iValue <= 8) {
			fPatternToClear = iValue - 1;
		}
		fClearValue = iValue;
		return;
	}
	if (iNumber == kQuantiseNumber) {
		if (iValue != fQuantiseValue && iValue >= 1 && iValue <= 8) {
			fPatternToQuantise = iValue - 1;
		}
		fQuantiseValue = iValue;
		return;
	}
	if (iNumber == kUndoNumber) {
		if (iValue != fUndoValue && iValue == 1) {
			fUndoRequested = true;
		}
		fUndoValue = iValue;
		return;
	}
	if (iNumber == kBakeNumber) {
		if (iValue != fBakeValue && iValue >= 1 && iValue <= 8) {
			fPatternToBake = iValue - 1;
		}
		fBakeValue = iValue;
		return;
	}
	if (iNumber == kQuantisationNumber) {
		fQuantisationValue = iValue >= 0 && iValue <= TQuantisation::kMaxMessageValue ? iValue : 0;
		return;
	}
	if (iNumber == kLengthNumber) {
		if (iValue == 1 || iValue == 2 || iValue == 4 || iValue == 8 || iValue == 16) {
			fRecordBars = iValue;
		}
		return;
	}
	if (iNumber == kPitchBendLSBNumber) {
		// Applied with the most significant bits, which come next.
		fPitchBendLSB = iValue;
		return;
	}
	if (iNumber == kPitchBendMSBNumber) {
		AddChange(CControllers::kPitchBend, iValue * 128 + fPitchBendLSB);
		return;
	}
	if (iNumber == kModWheelNumber) {
		AddChange(CControllers::kModWheel, iValue);
		return;
	}
	if (iNumber == kAftertouchNumber) {
		AddChange(CControllers::kAftertouch, iValue);
		return;
	}
	if (iNumber == kSustainNumber) {
		AddChange(CControllers::kSustain, iValue >= 64 ? 127 : 0);
		return;
	}
	if (iNumber == kExpressionNumber) {
		AddChange(CControllers::kExpression, iValue);
		return;
	}
	if (iNumber == kFootSwitchNumber) {
		AddChange(CControllers::kFootSwitch, iValue >= 64 ? 127 : 0);
		return;
	}
	for (int i = 0; i < CControllers::kControlCount; ++i) {
		if (iNumber == kControlNumbers[i]) {
			AddChange(CControllers::kFirstControl + i, iValue);
			return;
		}
		if (iNumber == kSwitchNumbers[i]) {
			AddChange(CControllers::kFirstSwitch + i, iValue >= 64 ? 127 : 0);
			return;
		}
	}
}
