// Command-line tests for reading the live inputs. Run with tests/run.sh.
//
// Poly CV is sent with Blamsoft's reference sender, the way Launchnik sends
// it: notes on channel 0, controllers as pairs of a number and a value on the
// control input (see Launchnik's ADR 0014).

#include "../Controllers.h"
#include "../LiveInput.h"

#include "Check.h"

namespace {

// Launchnik's three live outputs, one batch at a time.
class CSender {
	public: void Note(int iNoteNumber, int iVelocity) {
		fNotes.push_event(0, static_cast<TJBox_UInt8>(iNoteNumber), static_cast<TJBox_UInt8>(iVelocity));
	}
	public: void Controller(int iNumber, int iValue) {
		fControl.push_note_event(CLiveInput::kNumberChannel, static_cast<TJBox_UInt8>(iNumber));
		fControl.push_note_event(CLiveInput::kValueChannel, static_cast<TJBox_UInt8>(iValue));
	}
	// Sends one batch into iInput.
	public: void Send(CLiveInput& ioInput) {
		const float note = fNotes.pop_polynote_value();
		const float gate = fNotes.pop_polygate_value();
		const float control = fControl.pop_polynote_value();
		ioInput.Receive(true, gate, true, note, true, control);
	}
	private: PolyCV_sender_t fNotes;
	private: PolyCV_sender_t fControl;
};

// What arrived over some batches, note by note and controller by controller.
struct TReceived {
	int fVelocities[128];
	int fNoteEvents;
	int fControllers[CControllers::kControllerCount];

	TReceived() : fNoteEvents(0) {
		for (int& velocity : fVelocities) {
			velocity = 0;
		}
		for (int& value : fControllers) {
			value = -1;
		}
	}

	void Take(const CLiveInput& iInput) {
		for (int i = 0; i < iInput.NoteCount(); ++i) {
			fVelocities[iInput.Note(i).fNoteNumber] = iInput.Note(i).fVelocity;
			++fNoteEvents;
		}
		for (int i = 0; i < iInput.ControllerChangeCount(); ++i) {
			fControllers[iInput.ControllerChange(i).fController] = iInput.ControllerChange(i).fValue;
		}
	}
};

void Run(CSender& ioSender, CLiveInput& ioInput, TReceived& ioReceived, int iBatches) {
	for (int i = 0; i < iBatches; ++i) {
		ioSender.Send(ioInput);
		ioReceived.Take(ioInput);
	}
}

// Until the handshakes are through.
void Connect(CSender& ioSender, CLiveInput& ioInput, TReceived& ioReceived) {
	Run(ioSender, ioInput, ioReceived, 10);
}

void TestNothingArrivesWithoutCables() {
	CLiveInput input;
	input.Receive(false, 0.0f, false, 0.0f, false, 0.0f);
	CHECK(input.NoteCount() == 0);
	CHECK(input.ControllerChangeCount() == 0);
}

void TestPolyNotesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Note(60, 100);
	sender.Note(64, 90);
	sender.Note(67, 80);
	Run(sender, input, received, 3);
	CHECK(received.fVelocities[60] == 100);
	CHECK(received.fVelocities[64] == 90);
	CHECK(received.fVelocities[67] == 80);
	sender.Note(64, 0);
	Run(sender, input, received, 2);
	CHECK(received.fVelocities[60] == 100);
	CHECK(received.fVelocities[64] == 0);
	CHECK(received.fNoteEvents == 4);
}

void TestNoNotesArriveBeforeTheHandshake() {
	PolyCV_sender_t sender;
	sender.push_event(0, 60, 100);
	CLiveInput input;
	input.Receive(true, sender.pop_polygate_value(), true, sender.pop_polynote_value(), false, 0.0f);
	CHECK(input.NoteCount() == 0);
}

void TestUnpluggingEndsThePolyNotes() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Note(60, 100);
	sender.Note(62, 100);
	Run(sender, input, received, 2);
	input.Receive(false, 0.0f, true, -0.5f, false, 0.0f);
	received.Take(input);
	CHECK(received.fVelocities[60] == 0);
	CHECK(received.fVelocities[62] == 0);
	CHECK(received.fNoteEvents == 4);
}

void TestMonoGateAndNoteSoundOneNote() {
	CLiveInput input;
	TReceived received;
	input.Receive(true, 0.0f, true, 60 / 127.0f, false, 0.0f);
	received.Take(input);
	CHECK(received.fNoteEvents == 0);
	input.Receive(true, 100 / 127.0f, true, 60 / 127.0f, false, 0.0f);
	received.Take(input);
	CHECK(received.fVelocities[60] == 100);
	// The same note goes on sounding.
	input.Receive(true, 100 / 127.0f, true, 60 / 127.0f, false, 0.0f);
	received.Take(input);
	CHECK(received.fNoteEvents == 1);
	// A new note while the gate is open ends the one before.
	input.Receive(true, 100 / 127.0f, true, 64 / 127.0f, false, 0.0f);
	received.Take(input);
	CHECK(received.fVelocities[60] == 0);
	CHECK(received.fVelocities[64] == 100);
	input.Receive(true, 0.0f, true, 64 / 127.0f, false, 0.0f);
	received.Take(input);
	CHECK(received.fVelocities[64] == 0);
	CHECK(received.fNoteEvents == 4);
}

void TestAMonoGateWithoutANoteSoundsMiddleC() {
	CLiveInput input;
	input.Receive(true, 1.0f, false, 0.0f, false, 0.0f);
	CHECK(input.NoteCount() == 1);
	CHECK(input.Note(0).fNoteNumber == 60);
	CHECK(input.Note(0).fVelocity == 127);
}

void TestControllersArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Controller(CLiveInput::kModWheelNumber, 127);
	sender.Controller(CLiveInput::kAftertouchNumber, 64);
	sender.Controller(71, 10);
	sender.Controller(92, 20);
	sender.Controller(75, 127);
	sender.Controller(96, 0);
	Run(sender, input, received, 8);
	CHECK(received.fControllers[CControllers::kModWheel] == 127);
	CHECK(received.fControllers[CControllers::kAftertouch] == 64);
	CHECK(received.fControllers[CControllers::kFirstControl] == 10);
	CHECK(received.fControllers[CControllers::kFirstControl + 7] == 20);
	CHECK(received.fControllers[CControllers::kFirstSwitch] == 127);
	CHECK(received.fControllers[CControllers::kFirstSwitch + 7] == 0);
	CHECK(received.fControllers[CControllers::kPitchBend] == -1);
}

void TestPitchBendArrivesInFourteenBits() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Controller(CLiveInput::kPitchBendLSBNumber, 1);
	sender.Controller(CLiveInput::kPitchBendMSBNumber, 64);
	Run(sender, input, received, 4);
	CHECK(received.fControllers[CControllers::kPitchBend] == 8193);
	sender.Controller(CLiveInput::kPitchBendLSBNumber, 127);
	sender.Controller(CLiveInput::kPitchBendMSBNumber, 127);
	Run(sender, input, received, 4);
	CHECK(received.fControllers[CControllers::kPitchBend] == 16383);
}

void TestAControllerWithTheValueOfThePreviousOneArrives() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Controller(71, 50);
	sender.Controller(72, 50);
	Run(sender, input, received, 4);
	CHECK(received.fControllers[CControllers::kFirstControl] == 50);
	CHECK(received.fControllers[CControllers::kFirstControl + 1] == 50);
}

void TestPedalsArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Controller(64, 127);
	sender.Controller(11, 99);
	sender.Controller(68, 127);
	Run(sender, input, received, 4);
	CHECK(received.fControllers[CControllers::kSustain] == 127);
	CHECK(received.fControllers[CControllers::kExpression] == 99);
	CHECK(received.fControllers[CControllers::kFootSwitch] == 127);
	// Unplugging puts them off once, but for expression.
	input.Receive(true, -0.5f, true, -0.5f, false, 0.0f);
	received.Take(input);
	CHECK(received.fControllers[CControllers::kSustain] == 0);
	CHECK(received.fControllers[CControllers::kExpression] == 99);
	CHECK(received.fControllers[CControllers::kFootSwitch] == 0);
	input.Receive(true, -0.5f, true, -0.5f, false, 0.0f);
	CHECK(input.ControllerChangeCount() == 0);
}

// Sends batches until a record message arrives; returns it, or none.
CLiveInput::ERecordMessage NextRecordMessage(CSender& ioSender, CLiveInput& ioInput) {
	for (int i = 0; i < 4; ++i) {
		ioSender.Send(ioInput);
		if (ioInput.RecordMessage() != CLiveInput::kNoRecordMessage) {
			return ioInput.RecordMessage();
		}
	}
	return CLiveInput::kNoRecordMessage;
}

void TestRecordMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Controller(CLiveInput::kRecordNumber, 64);
	CHECK(NextRecordMessage(sender, input) == CLiveInput::kRecordArmed);
	sender.Controller(CLiveInput::kRecordNumber, 127);
	CHECK(NextRecordMessage(sender, input) == CLiveInput::kRecord);
	sender.Controller(CLiveInput::kRecordNumber, 0);
	CHECK(NextRecordMessage(sender, input) == CLiveInput::kRecordStop);
	// Nothing more arrives, and a record message is no controller.
	CHECK(NextRecordMessage(sender, input) == CLiveInput::kNoRecordMessage);
	CHECK(input.ControllerChangeCount() == 0);
	// Unplugging stops recording, once.
	sender.Controller(CLiveInput::kRecordNumber, 127);
	CHECK(NextRecordMessage(sender, input) == CLiveInput::kRecord);
	input.Receive(true, -0.5f, true, -0.5f, false, 0.0f);
	CHECK(input.RecordMessage() == CLiveInput::kRecordStop);
	input.Receive(true, -0.5f, true, -0.5f, false, 0.0f);
	CHECK(input.RecordMessage() == CLiveInput::kNoRecordMessage);
}

// Sends batches until a duplicate message arrives; returns 8 times its
// source plus its destination, or -1.
int NextDuplicate(CSender& ioSender, CLiveInput& ioInput) {
	for (int i = 0; i < 4; ++i) {
		ioSender.Send(ioInput);
		if (ioInput.DuplicateSource() >= 0) {
			return 8 * ioInput.DuplicateSource() + ioInput.DuplicateDestination();
		}
	}
	return -1;
}

void TestDuplicateMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	// 8 times the source pattern less 8, plus the destination pattern:
	// pattern 6 onto pattern 2.
	sender.Controller(CLiveInput::kDuplicateNumber, 5 * 8 + 2);
	CHECK(NextDuplicate(sender, input) == 8 * 5 + 1);
	// It is followed by 0, which asks for nothing, so the same copy again
	// arrives again.
	sender.Controller(CLiveInput::kDuplicateNumber, 0);
	CHECK(NextDuplicate(sender, input) == -1);
	sender.Controller(CLiveInput::kDuplicateNumber, 5 * 8 + 2);
	CHECK(NextDuplicate(sender, input) == 8 * 5 + 1);
	CHECK(input.ControllerChangeCount() == 0);
	// The same value after another controller asks for nothing more.
	sender.Controller(CLiveInput::kModWheelNumber, 42);
	sender.Send(input);
	sender.Controller(CLiveInput::kDuplicateNumber, 5 * 8 + 2);
	CHECK(NextDuplicate(sender, input) == -1);
	// Values above 64 are ignored.
	sender.Controller(CLiveInput::kDuplicateNumber, 0);
	sender.Send(input);
	sender.Controller(CLiveInput::kDuplicateNumber, 65);
	CHECK(NextDuplicate(sender, input) == -1);
	// Pattern 1 onto pattern 8, the first and the last.
	sender.Controller(CLiveInput::kDuplicateNumber, 8);
	CHECK(NextDuplicate(sender, input) == 7);
	sender.Controller(CLiveInput::kDuplicateNumber, 64);
	CHECK(NextDuplicate(sender, input) == 8 * 7 + 7);
}

int NextClear(CSender& ioSender, CLiveInput& ioInput) {
	for (int i = 0; i < 4; ++i) {
		ioSender.Send(ioInput);
		if (ioInput.PatternToClear() >= 0) {
			return ioInput.PatternToClear();
		}
	}
	return -1;
}

void TestClearMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	// The pattern to erase: pattern 6.
	sender.Controller(CLiveInput::kClearNumber, 6);
	CHECK(NextClear(sender, input) == 5);
	CHECK(input.DuplicateSource() == -1);
	// It is followed by 0, which asks for nothing, so the same clear again
	// arrives again.
	sender.Controller(CLiveInput::kClearNumber, 0);
	CHECK(NextClear(sender, input) == -1);
	sender.Controller(CLiveInput::kClearNumber, 6);
	CHECK(NextClear(sender, input) == 5);
	CHECK(input.ControllerChangeCount() == 0);
	// The same value after another controller asks for nothing more.
	sender.Controller(CLiveInput::kModWheelNumber, 42);
	sender.Send(input);
	sender.Controller(CLiveInput::kClearNumber, 6);
	CHECK(NextClear(sender, input) == -1);
	// Values above 8 are ignored.
	sender.Controller(CLiveInput::kClearNumber, 0);
	sender.Send(input);
	sender.Controller(CLiveInput::kClearNumber, 9);
	CHECK(NextClear(sender, input) == -1);
	// The first and the last pattern.
	sender.Controller(CLiveInput::kClearNumber, 1);
	CHECK(NextClear(sender, input) == 0);
	sender.Controller(CLiveInput::kClearNumber, 8);
	CHECK(NextClear(sender, input) == 7);
}

bool NextUndo(CSender& ioSender, CLiveInput& ioInput) {
	for (int i = 0; i < 4; ++i) {
		ioSender.Send(ioInput);
		if (ioInput.UndoRequested()) {
			return true;
		}
	}
	return false;
}

void TestUndoMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	sender.Controller(CLiveInput::kUndoNumber, 1);
	CHECK(NextUndo(sender, input));
	CHECK(input.PatternToClear() == -1);
	CHECK(input.ControllerChangeCount() == 0);
	// Asked for once only, until 0 asks for nothing.
	CHECK(!NextUndo(sender, input));
	sender.Controller(CLiveInput::kUndoNumber, 0);
	CHECK(!NextUndo(sender, input));
	sender.Controller(CLiveInput::kUndoNumber, 1);
	CHECK(NextUndo(sender, input));
	// Other values ask for nothing.
	sender.Controller(CLiveInput::kUndoNumber, 0);
	sender.Send(input);
	sender.Controller(CLiveInput::kUndoNumber, 2);
	CHECK(!NextUndo(sender, input));
}

int NextBake(CSender& ioSender, CLiveInput& ioInput) {
	for (int i = 0; i < 4; ++i) {
		ioSender.Send(ioInput);
		if (ioInput.PatternToBake() >= 0) {
			return ioInput.PatternToBake();
		}
	}
	return -1;
}

void TestBakeMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	// The pattern to bake: pattern 5.
	sender.Controller(CLiveInput::kBakeNumber, 5);
	CHECK(NextBake(sender, input) == 4);
	CHECK(input.PatternToQuantise() == -1);
	CHECK(!input.UndoRequested());
	CHECK(input.ControllerChangeCount() == 0);
	// Asked for once only; followed by 0, the same bake arrives again.
	CHECK(NextBake(sender, input) == -1);
	sender.Controller(CLiveInput::kBakeNumber, 0);
	CHECK(NextBake(sender, input) == -1);
	sender.Controller(CLiveInput::kBakeNumber, 5);
	CHECK(NextBake(sender, input) == 4);
	// Other values ask for nothing.
	sender.Controller(CLiveInput::kBakeNumber, 0);
	sender.Send(input);
	sender.Controller(CLiveInput::kBakeNumber, 9);
	CHECK(NextBake(sender, input) == -1);
}

int NextQuantise(CSender& ioSender, CLiveInput& ioInput) {
	for (int i = 0; i < 4; ++i) {
		ioSender.Send(ioInput);
		if (ioInput.PatternToQuantise() >= 0) {
			return ioInput.PatternToQuantise();
		}
	}
	return -1;
}

void TestQuantiseMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	// The pattern to quantise: pattern 3.
	sender.Controller(CLiveInput::kQuantiseNumber, 3);
	CHECK(NextQuantise(sender, input) == 2);
	CHECK(input.PatternToClear() == -1);
	CHECK(input.DuplicateSource() == -1);
	// It is followed by 0, so the same quantise again arrives again.
	sender.Controller(CLiveInput::kQuantiseNumber, 0);
	CHECK(NextQuantise(sender, input) == -1);
	sender.Controller(CLiveInput::kQuantiseNumber, 3);
	CHECK(NextQuantise(sender, input) == 2);
	CHECK(input.ControllerChangeCount() == 0);
	// Values above 8 are ignored; the first and the last pattern arrive.
	sender.Controller(CLiveInput::kQuantiseNumber, 0);
	sender.Send(input);
	sender.Controller(CLiveInput::kQuantiseNumber, 9);
	CHECK(NextQuantise(sender, input) == -1);
	sender.Controller(CLiveInput::kQuantiseNumber, 1);
	CHECK(NextQuantise(sender, input) == 0);
	sender.Controller(CLiveInput::kQuantiseNumber, 8);
	CHECK(NextQuantise(sender, input) == 7);
}

void TestQuantisationMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	Connect(sender, input, received);
	CHECK(input.QuantisationValue() == 0);
	// A quantisation stays until the next one, also off.
	sender.Controller(CLiveInput::kQuantisationNumber, 84);
	for (int i = 0; i < 4; ++i) {
		sender.Send(input);
	}
	CHECK(input.QuantisationValue() == 84);
	CHECK(input.PatternToQuantise() == -1);
	CHECK(input.ControllerChangeCount() == 0);
	sender.Controller(CLiveInput::kQuantisationNumber, 0);
	for (int i = 0; i < 4; ++i) {
		sender.Send(input);
	}
	CHECK(input.QuantisationValue() == 0);
	// Values above 84 read as off.
	sender.Controller(CLiveInput::kQuantisationNumber, 2);
	for (int i = 0; i < 4; ++i) {
		sender.Send(input);
	}
	CHECK(input.QuantisationValue() == 2);
	sender.Controller(CLiveInput::kQuantisationNumber, 85);
	for (int i = 0; i < 4; ++i) {
		sender.Send(input);
	}
	CHECK(input.QuantisationValue() == 0);
}

void TestLengthMessagesArrive() {
	CSender sender;
	CLiveInput input;
	TReceived received;
	// Four bars until one arrives.
	CHECK(input.RecordBars() == 4);
	Connect(sender, input, received);
	sender.Controller(CLiveInput::kLengthNumber, 2);
	Run(sender, input, received, 3);
	CHECK(input.RecordBars() == 2);
	// It is no controller, and it lasts until the next one.
	CHECK(input.ControllerChangeCount() == 0);
	sender.Controller(CLiveInput::kRecordNumber, 127);
	Run(sender, input, received, 3);
	CHECK(input.RecordBars() == 2);
	sender.Controller(CLiveInput::kLengthNumber, 16);
	Run(sender, input, received, 3);
	CHECK(input.RecordBars() == 16);
	// A length that is not one of the five changes nothing.
	sender.Controller(CLiveInput::kLengthNumber, 3);
	Run(sender, input, received, 3);
	CHECK(input.RecordBars() == 16);
	// Unplugging makes it four bars again.
	input.Receive(true, -0.5f, true, -0.5f, false, 0.0f);
	CHECK(input.RecordBars() == 4);
}

void TestOrdinaryCVOnTheControlInputIsIgnored() {
	CLiveInput input;
	input.Receive(false, 0.0f, false, 0.0f, true, 0.5f);
	CHECK(input.ControllerChangeCount() == 0);
}

} // namespace

int main() {
	TestNothingArrivesWithoutCables();
	TestPolyNotesArrive();
	TestNoNotesArriveBeforeTheHandshake();
	TestUnpluggingEndsThePolyNotes();
	TestMonoGateAndNoteSoundOneNote();
	TestAMonoGateWithoutANoteSoundsMiddleC();
	TestControllersArrive();
	TestPitchBendArrivesInFourteenBits();
	TestAControllerWithTheValueOfThePreviousOneArrives();
	TestPedalsArrive();
	TestDuplicateMessagesArrive();
	TestClearMessagesArrive();
	TestBakeMessagesArrive();
	TestUndoMessagesArrive();
	TestQuantiseMessagesArrive();
	TestQuantisationMessagesArrive();
	TestLengthMessagesArrive();
	TestRecordMessagesArrive();
	TestOrdinaryCVOnTheControlInputIsIgnored();

	return ReportChecks("LiveInput");
}
