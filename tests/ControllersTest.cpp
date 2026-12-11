// Command-line tests for recording and playing back controllers. Run with
// tests/run.sh.

#include <cstring>

#include "../Controllers.h"

#include "Check.h"

namespace {

// Four bars of 4/4 in 15360 PPQ, the length of a new pattern, its steps, and a
// batch of about a fifth of a step.
const double kLength = 4 * 4 * 15360.0;
const int kSteps = 4 * CControllers::kStepsPerBar;
const int kSustainSteps = 4 * CControllers::kSustainStepsPerBar;
const double kStep = kLength / kSteps;
const double kBatch = kStep / 5;

const int kMod = CControllers::kModWheel;
const int kBend = CControllers::kPitchBend;
const int kControl1 = CControllers::kFirstControl;
const int kSwitch1 = CControllers::kFirstSwitch;
const int kSustain = CControllers::kSustain;
// The batches of the sustain tests: a quarter of one of its steps.
const double kSustainStep = kLength / kSustainSteps;

// Plays from iFrom up to iTo, recording or not, calling iMove before each
// batch with its position.
template <typename TMove>
double Play(CControllers& ioControllers, bool iRecording, double iFrom, double iTo, TMove iMove, int iPattern = 0) {
	double position = iFrom;
	while (position < iTo) {
		iMove(position);
		ioControllers.Advance(true, iRecording, iPattern, position, kLength, false);
		position += kBatch;
	}
	return position;
}

void TestNewDeviceHoldsNothing() {
	CControllers controllers;
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		for (int step = 0; step < CControllers::StepCount(controller, 4); ++step) {
			CHECK(controllers.GetStep(0, controller, step) == -1);
		}
	}
	CHECK(controllers.GetOutput(kBend) == 0.0);
	CHECK(controllers.GetOutput(kMod) == 0.0);
	char text[CControllers::kMaxTextLength + 1];
	CHECK(controllers.Encode(0, text) == 0);
}

void TestLiveValuesReachTheOutputsWhileNotRunning() {
	CControllers controllers;
	controllers.SetLive(kMod, 127);
	controllers.SetLive(kBend, 0);
	controllers.SetLive(kSwitch1 + 2, 127);
	controllers.Advance(false, false, 0, 0.0, kLength, false);
	CHECK(controllers.GetOutput(kMod) == 1.0);
	CHECK(controllers.GetOutput(kBend) == -1.0);
	CHECK(controllers.GetOutput(kSwitch1 + 2) == 1.0);
	controllers.SetLive(kBend, CControllers::kPitchBendMax);
	controllers.Advance(false, false, 0, 0.0, kLength, false);
	CHECK(controllers.GetOutput(kBend) > 0.999);
}

void TestRecordingKeepsTheAverageOfAStep() {
	CControllers controllers;
	// Five batches in step 0 at 10, 20, 30, 40, 50.
	int value = 0;
	Play(controllers, true, 0.0, kStep - 1.0, [&](double) { value += 10; controllers.SetLive(kMod, value); });
	controllers.Advance(true, false, 0, kStep, kLength, false);
	CHECK(controllers.GetStep(0, kMod, 0) == 30);
	// The next step holds where it ended up.
	CHECK(controllers.GetStep(0, kMod, 1) == 50);
	CHECK(controllers.GetStep(0, kMod, 2) == -1);
	// Nothing else was moved, so nothing else was recorded.
	CHECK(controllers.GetStep(0, kBend, 0) == -1);
	CHECK(controllers.GetStep(0, kControl1, 0) == -1);
}

void TestOnlyStepsInWhichAControllerMovedAreReplaced() {
	CControllers controllers;
	for (int step = 0; step < kSteps; ++step) {
		controllers.SetStep(0, kMod, step, 100);
	}
	// Moved in step 3 only.
	Play(controllers, true, 0.0, 6 * kStep, [&](double iPosition) {
		if (iPosition >= 3 * kStep && iPosition < 3 * kStep + kBatch) {
			controllers.SetLive(kMod, 20);
		}
	});
	controllers.Advance(true, false, 0, 6 * kStep, kLength, false);
	CHECK(controllers.GetStep(0, kMod, 2) == 100);
	CHECK(controllers.GetStep(0, kMod, 3) == 20);
	CHECK(controllers.GetStep(0, kMod, 4) == 100);
}

void TestASwitchStepIsOnIfTheSwitchWasOnAtAnyMoment() {
	CControllers controllers;
	Play(controllers, true, 0.0, 2 * kStep, [&](double iPosition) {
		// A short tap within one batch of step 1.
		if (iPosition >= kStep + kBatch && iPosition < kStep + 2 * kBatch) {
			controllers.SetLive(kSwitch1, 127);
			controllers.SetLive(kSwitch1, 0);
		}
		// Let go of in step 0, so it counts as moved there.
		if (iPosition < kBatch) {
			controllers.SetLive(kSwitch1, 0);
		}
	});
	controllers.Advance(true, false, 0, 2 * kStep, kLength, false);
	CHECK(controllers.GetStep(0, kSwitch1, 0) == 0);
	CHECK(controllers.GetStep(0, kSwitch1, 1) == 127);
	CHECK(controllers.GetStep(0, kSwitch1, 2) == 0);
}

void TestPlaybackGlidesFromStepToStep() {
	CControllers controllers;
	controllers.SetStep(0, kMod, 0, 0);
	controllers.SetStep(0, kMod, 1, 100);
	controllers.Advance(true, false, 0, 0.0, kLength, true);
	CHECK(controllers.GetOutputValue(kMod) == 0);
	controllers.Advance(true, false, 0, kStep / 2, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 50);
	controllers.Advance(true, false, 0, kStep, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 100);
	// Step 2 holds nothing, so step 1 does not glide.
	controllers.Advance(true, false, 0, kStep * 1.5, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 100);
	// Across steps that hold nothing, the output stays where it is.
	controllers.Advance(true, false, 0, kStep * 10, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 100);
}

void TestPlaybackOfASwitchJumps() {
	CControllers controllers;
	controllers.SetStep(0, kSwitch1, 0, 0);
	controllers.SetStep(0, kSwitch1, 1, 127);
	controllers.Advance(true, false, 0, kStep * 0.9, kLength, true);
	CHECK(controllers.GetOutput(kSwitch1) == 0.0);
	controllers.Advance(true, false, 0, kStep * 1.1, kLength, false);
	CHECK(controllers.GetOutput(kSwitch1) == 1.0);
}

void TestPlaybackGlidesFromTheLastStepToTheFirst() {
	CControllers controllers;
	controllers.SetStep(0, kMod, kSteps - 1, 100);
	controllers.SetStep(0, kMod, 0, 0);
	controllers.Advance(true, false, 0, kLength - kStep / 2, kLength, true);
	CHECK(controllers.GetOutputValue(kMod) == 50);
}

void TestMovingAControllerTakesItOverUntilThePatternStartsAgain() {
	CControllers controllers;
	for (int step = 0; step < kSteps; ++step) {
		controllers.SetStep(0, kMod, step, 100);
		controllers.SetStep(0, kControl1, step, 50);
	}
	controllers.Advance(true, false, 0, 0.0, kLength, true);
	CHECK(controllers.GetOutputValue(kMod) == 100);
	controllers.SetLive(kMod, 10);
	controllers.Advance(true, false, 0, kStep, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 10);
	// The others go on playing back.
	CHECK(controllers.GetOutputValue(kControl1) == 50);
	controllers.Advance(true, false, 0, kLength - kBatch, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 10);
	// The pattern starts again from its beginning.
	controllers.Advance(true, false, 0, kBatch / 2, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 100);
}

void TestStoppingHandsTheOutputsToTheLiveInputs() {
	CControllers controllers;
	for (int step = 0; step < kSteps; ++step) {
		controllers.SetStep(0, kMod, step, 100);
	}
	controllers.Advance(true, false, 0, 0.0, kLength, true);
	CHECK(controllers.GetOutputValue(kMod) == 100);
	controllers.Advance(false, false, 0, 0.0, kLength, false);
	CHECK(controllers.GetOutputValue(kMod) == 0);
	// No selected pattern plays nothing back either.
	controllers.Advance(true, false, -1, 0.0, kLength, true);
	CHECK(controllers.GetOutputValue(kMod) == 0);
}

void TestRecordingGoesIntoThePatternBeingPlayed() {
	CControllers controllers;
	Play(controllers, true, 0.0, kStep, [&](double) { controllers.SetLive(kMod, 64); }, 5);
	controllers.Advance(true, true, 2, kStep, kLength, true);
	controllers.Advance(true, false, 2, kStep + kBatch, kLength, false);
	CHECK(controllers.GetStep(5, kMod, 0) == 64);
	CHECK(controllers.GetStep(0, kMod, 0) == -1);
	CHECK(controllers.GetStep(2, kMod, 1) == -1);
}

void TestChangesAreReported() {
	CControllers controllers;
	for (int pattern = 0; pattern < CControllers::kPatternCount; ++pattern) {
		controllers.TakeChanged(pattern);
	}
	controllers.SetStep(3, kMod, 0, 5);
	CHECK(controllers.TakeChanged(3));
	CHECK(!controllers.TakeChanged(3));
	CHECK(!controllers.TakeChanged(2));
	controllers.SetStep(3, kMod, 0, 5);
	CHECK(!controllers.TakeChanged(3));
}

void TestTextRoundTrips() {
	CControllers controllers;
	for (int step = 0; step < kSteps; ++step) {
		if (step % 3 != 0) {
			controllers.SetStep(1, kBend, step, step * 128);
			controllers.SetStep(1, kMod, step, step % 128);
			controllers.SetStep(1, kSwitch1 + 7, step, step % 2 == 0 ? 127 : 0);
		}
	}
	for (int step = 0; step < kSustainSteps; ++step) {
		controllers.SetStep(1, kSustain, step, step % 5 == 0 ? -1 : (step % 2 == 0 ? 127 : 0));
	}
	controllers.SetStep(1, CControllers::kExpression, 9, 99);
	controllers.SetStep(1, CControllers::kFootSwitch, 127, 127);
	controllers.SetStep(1, kBend, 5, CControllers::kPitchBendMax);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(1, text);
	CHECK(length == static_cast<int>(std::strlen(text)));
	CHECK(text[0] == '2');
	CHECK(text[1] == 'E');

	CControllers loaded;
	CHECK(loaded.Load(4, text, length));
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		for (int step = 0; step < CControllers::StepCount(controller, 4); ++step) {
			CHECK(loaded.GetStep(4, controller, step) == controllers.GetStep(1, controller, step));
		}
	}
}

void TestEveryControllerInEveryStepFits() {
	CControllers controllers;
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		for (int step = 0; step < CControllers::StepCount(controller, 4); ++step) {
			controllers.SetStep(0, controller, step, CControllers::MaxValue(controller));
		}
	}
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(0, text);
	// Two realtime strings of 2,048 characters hold four bars.
	CHECK(length <= 2 * 2048);
	CControllers loaded;
	CHECK(loaded.Load(0, text, length));
	CHECK(loaded.GetStep(0, kBend, 127) == CControllers::kPitchBendMax);
	CHECK(loaded.GetStep(0, kSwitch1 + 7, 127) == 127);
}

void TestATextThatCannotBeReadLeavesThePatternEmpty() {
	CControllers controllers;
	controllers.SetStep(0, kMod, 0, 5);
	CHECK(!controllers.Load(0, "3B", 2));
	// A length that is not one of the five.
	CHECK(!controllers.Load(0, "2D", 2));
	CHECK(controllers.GetStep(0, kMod, 0) == -1);
	CHECK(!controllers.Load(0, "1BAA", 4));
	CHECK(controllers.Load(0, "", 0));
}

// Presses the pedal after iPress and lets go of it after iRelease.
void PlayPedal(CControllers& ioControllers, bool iRecording, double iFrom, double iTo, double iPress, double iRelease) {
	for (double position = iFrom; position < iTo; position += kSustainStep / 4) {
		if (position >= iPress && position < iRelease) {
			ioControllers.SetLive(kSustain, 127);
		}
		else if (position >= iRelease) {
			ioControllers.SetLive(kSustain, 0);
		}
		ioControllers.Advance(true, iRecording, 0, position, kLength, position == iFrom);
	}
	ioControllers.Advance(true, false, 0, iTo, kLength, false);
}

// Plays the pattern up to iTo.
void PlayBack(CControllers& ioControllers, double iFrom, double iTo) {
	for (double position = iFrom; position <= iTo; position += kSustainStep / 4) {
		ioControllers.Advance(true, false, 0, position, kLength, position == iFrom);
	}
}

void TestASwitchLetGoOfGoesOff() {
	CControllers controllers;
	bool on = false;
	Play(controllers, true, 0.0, 30 * kStep, [&](double iPosition) {
		const bool down = iPosition >= 10.5 * kStep && iPosition < 20.5 * kStep;
		if (down != on) {
			on = down;
			controllers.SetLive(kSwitch1, on ? 127 : 0);
			controllers.SetLive(kMod, on ? 127 : 0);
		}
	});
	controllers.Advance(false, false, 0, 0.0, kLength, true);
	CHECK(controllers.GetStep(0, kSwitch1, 20) == 127);
	CHECK(controllers.GetStep(0, kSwitch1, 21) == 0);
	CHECK(controllers.GetStep(0, kMod, 11) == 127);
	CHECK(controllers.GetStep(0, kMod, 21) == 0);
	controllers.Advance(true, false, 0, 15 * kStep, kLength, true);
	PlayBack(controllers, 10 * kStep, 25 * kStep);
	CHECK(controllers.GetOutputValue(kSwitch1) == 0);
	CHECK(controllers.GetOutputValue(kMod) == 0);
}

void TestWhereAControllerEndsUpWrapsRound() {
	CControllers controllers;
	const int last = kSteps - 1;
	controllers.SetLive(kSwitch1, 127);
	Play(controllers, true, last * kStep, kLength - 1.0, [&](double iPosition) {
		if (iPosition >= (last + 0.5) * kStep) {
			controllers.SetLive(kSwitch1, 0);
		}
	});
	controllers.Advance(false, false, 0, 0.0, kLength, true);
	CHECK(controllers.GetStep(0, kSwitch1, last) == 127);
	CHECK(controllers.GetStep(0, kSwitch1, 0) == 0);
}

void TestSustainIsKeptWhereThePedalIsDown() {
	CControllers controllers;
	PlayPedal(controllers, true, 0.0, 40 * kSustainStep, 10.5 * kSustainStep, 20.5 * kSustainStep);
	CHECK(controllers.GetStep(0, kSustain, 9) == -1);
	// Pressed and let go of in the middle of a step, so it was up in it.
	CHECK(controllers.GetStep(0, kSustain, 10) == 0);
	for (int step = 11; step < 20; ++step) {
		CHECK(controllers.GetStep(0, kSustain, step) == 127);
	}
	CHECK(controllers.GetStep(0, kSustain, 20) == 0);
	CHECK(controllers.GetStep(0, kSustain, 21) == -1);
	PlayBack(controllers, 0.0, 15.5 * kSustainStep);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
	PlayBack(controllers, 0.0, 25 * kSustainStep);
	CHECK(controllers.GetOutputValue(kSustain) == 0);
	// Right after a jump into it, too.
	controllers.Advance(true, false, 0, 15 * kSustainStep, kLength, true);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
	// Another pattern holds nothing.
	controllers.Advance(true, false, 1, 15 * kSustainStep, kLength, true);
	CHECK(controllers.GetOutputValue(kSustain) == 0);
}

void TestAQuickLiftOfSustainIsKept() {
	CControllers controllers;
	controllers.SetLive(kSustain, 127);
	for (double position = 0.0; position < 8 * kSustainStep; position += kSustainStep / 4) {
		if (position == 4.25 * kSustainStep) {
			controllers.SetLive(kSustain, 0);
		}
		if (position == 4.5 * kSustainStep) {
			controllers.SetLive(kSustain, 127);
		}
		controllers.Advance(true, true, 0, position, kLength, position == 0.0);
	}
	controllers.Advance(true, false, 0, 8 * kSustainStep, kLength, false);
	CHECK(controllers.GetStep(0, kSustain, 3) == 127);
	CHECK(controllers.GetStep(0, kSustain, 4) == 0);
	CHECK(controllers.GetStep(0, kSustain, 5) == 127);
}

void TestSustainEndsWhereItsRecordingEnded() {
	CControllers controllers;
	PlayPedal(controllers, true, 0.0, 30 * kSustainStep, 10 * kSustainStep, kLength);
	controllers.SetLive(kSustain, 0);
	controllers.Advance(false, false, 0, 0.0, kLength, true);
	CHECK(controllers.GetStep(0, kSustain, 29) == 127);
	CHECK(controllers.GetStep(0, kSustain, 30) == -1);
	PlayBack(controllers, 0.0, 29 * kSustainStep);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
	PlayBack(controllers, 0.0, 31 * kSustainStep);
	CHECK(controllers.GetOutputValue(kSustain) == 0);
}

void TestALivePedalThatIsDownKeepsItsOutput() {
	CControllers controllers;
	for (int step = 0; step < kSustainSteps; ++step) {
		controllers.SetStep(0, kSustain, step, 0);
	}
	controllers.Advance(true, false, 0, kLength - 2 * kBatch, kLength, true);
	controllers.SetLive(kSustain, 127);
	controllers.Advance(true, false, 0, kLength - kBatch, kLength, false);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
	controllers.Advance(true, false, 0, 0.0, kLength, false);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
	controllers.SetLive(kSustain, 0);
	controllers.Advance(true, false, 0, kBatch, kLength, false);
	CHECK(controllers.GetOutputValue(kSustain) == 0);
	// Up at the next start, so the pattern has it back.
	controllers.SetStep(0, kSustain, 0, 127);
	controllers.Advance(true, false, 0, 0.0, kLength, false);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
}

void TestAPedalSentAsItIsWasNotMoved() {
	CControllers controllers;
	for (int step = 0; step < kSustainSteps; ++step) {
		controllers.SetStep(0, kSustain, step, 127);
	}
	controllers.Advance(true, false, 0, 0.0, kLength, true);
	controllers.SetLive(kSustain, 0);
	controllers.Advance(true, false, 0, kBatch, kLength, false);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
}

void TestControllersKeepTheirLetters() {
	// Texts kept by earlier versions name them.
	CHECK(CControllers::kPitchBend == 0);
	CHECK(CControllers::kAftertouch == 2);
	CHECK(CControllers::kFirstControl == 3);
	CHECK(CControllers::kFirstSwitch == 11);
	CHECK(CControllers::kSustain == 19);
	CHECK(CControllers::kExpression == 20);
	CHECK(CControllers::kFootSwitch == 21);
}

void TestANewPatternIsFourBarsLong() {
	CControllers controllers;
	CHECK(!controllers.HoldsAny(0));
	controllers.SetStep(0, kSustain, 511, 0);
	CHECK(controllers.HoldsAny(0));
	CHECK(!controllers.HoldsAny(1));
	CHECK(controllers.Bars(0) == 4);
	CHECK(CControllers::StepCount(kMod, 4) == 128);
	CHECK(CControllers::StepCount(kSustain, 4) == 512);
}

void TestEveryControllerInEveryStepOfSixteenBarsFits() {
	CControllers controllers;
	controllers.SetBars(2, 16);
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		for (int step = 0; step < CControllers::StepCount(controller, 16); ++step) {
			controllers.SetStep(2, controller, step, CControllers::MaxValue(controller));
		}
	}
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(2, text);
	CHECK(length == CControllers::kMaxTextLength);
	// Eight realtime strings of 2,048 characters hold it.
	CHECK(length <= 8 * 2048);
	CHECK(text[1] == 'Q');
	CControllers loaded;
	CHECK(loaded.Load(0, text, length));
	CHECK(loaded.Bars(0) == 16);
	CHECK(loaded.GetStep(0, kBend, 511) == CControllers::kPitchBendMax);
	CHECK(loaded.GetStep(0, kSwitch1 + 7, 511) == 127);
	CHECK(loaded.GetStep(0, kSustain, 2047) == 127);
}

void TestStepsAreThirtySecondsOfABar() {
	// One bar of 4/4: a step is a hemidemisemiquaver.
	const double bar = 4 * 15360.0;
	CControllers controllers;
	controllers.SetBars(0, 1);
	controllers.SetLive(kMod, 100);
	// Recording the 31st step of the bar, its last.
	const double at = bar * 31 / 32;
	controllers.Advance(true, true, 0, at, bar, true);
	controllers.Advance(true, true, 0, at + bar / 32 / 2, bar, false);
	controllers.Advance(true, false, 0, 0.0, bar, true);
	CHECK(controllers.GetStep(0, kMod, 31) == 100);
	CHECK(controllers.GetStep(0, kMod, 32) == -1);
	// Played back in 16 bars, the same place is step 496 of 512.
	CControllers sixteen;
	sixteen.SetBars(0, 16);
	sixteen.SetStep(0, kMod, 496, 77);
	sixteen.Advance(true, false, 0, bar * 15.5, bar * 16, true);
	CHECK(sixteen.GetOutputValue(kMod) == 77);
}

void TestSettingTheLengthEmptiesStepsBeyondIt() {
	CControllers controllers;
	controllers.SetStep(0, kMod, 100, 5);
	controllers.SetStep(0, kMod, 10, 6);
	controllers.SetBars(0, 2);
	CHECK(controllers.GetStep(0, kMod, 10) == 6);
	CHECK(controllers.GetStep(0, kMod, 100) == -1);
	controllers.SetBars(0, 4);
	CHECK(controllers.GetStep(0, kMod, 100) == -1);
}

void TestAnOldTextIsFourBarsLong() {
	// Version "1": the mod wheel, 128 steps of two characters, step 3 at 5.
	char text[1 + 1 + 2 * 128 + 1];
	int length = 0;
	text[length++] = '1';
	text[length++] = 'B';
	for (int step = 0; step < 128; ++step) {
		text[length++] = step == 3 ? 'A' : '_';
		text[length++] = step == 3 ? 'F' : '_';
	}
	text[length] = 0;
	CControllers controllers;
	controllers.SetBars(0, 8);
	CHECK(controllers.Load(0, text, length));
	CHECK(controllers.Bars(0) == 4);
	CHECK(controllers.GetStep(0, kMod, 3) == 5);
	CHECK(controllers.GetStep(0, kMod, 4) == -1);

	int bars = 0;
	int at = 0;
	CHECK(CControllers::ReadHeader(text, length, bars, at));
	CHECK(bars == 4);
	CHECK(at == 1);
	short steps[CControllers::kMaxSustainStepCount];
	int controller = -1;
	CHECK(CControllers::ReadController(text, length, bars, at, controller, steps));
	CHECK(controller == kMod);
	CHECK(steps[3] == 5);
	CHECK(at == length);
}

void TestATextIsReadWithoutTheControllers() {
	CControllers controllers;
	controllers.SetBars(5, 2);
	controllers.SetStep(5, kSwitch1, 63, 127);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(5, text);
	int bars = 0;
	int at = 0;
	CHECK(CControllers::ReadHeader(text, length, bars, at));
	CHECK(bars == 2);
	CHECK(at == 2);
	short steps[CControllers::kMaxSustainStepCount];
	int controller = -1;
	CHECK(CControllers::ReadController(text, length, bars, at, controller, steps));
	CHECK(controller == kSwitch1);
	CHECK(steps[63] == 127);
	CHECK(steps[62] == -1);
	CHECK(!CControllers::ReadController(text, length, bars, at, controller, steps));
	CHECK(!CControllers::ReadHeader("", 0, bars, at));
}

} // namespace

// Sets a pattern's sustain steps from a string, one character a step from
// iFrom: '#' on, '.' off, ' ' nothing.
void SetSustain(CControllers& ioControllers, int iPattern, int iFrom, const char* iSteps) {
	for (int i = 0; iSteps[i] != 0; ++i) {
		const int value = iSteps[i] == '#' ? 127 : (iSteps[i] == '.' ? 0 : -1);
		ioControllers.SetStep(iPattern, CControllers::kSustain, iFrom + i, value);
	}
}

bool HasSustain(const CControllers& iControllers, int iPattern, int iFrom, const char* iSteps) {
	for (int i = 0; iSteps[i] != 0; ++i) {
		const int value = iSteps[i] == '#' ? 127 : (iSteps[i] == '.' ? 0 : -1);
		if (iControllers.GetStep(iPattern, CControllers::kSustain, iFrom + i) != value) {
			return false;
		}
	}
	return true;
}

int SustainStepsHolding(const CControllers& iControllers, int iPattern) {
	int count = 0;
	for (int step = 0; step < kSustainSteps; ++step) {
		if (iControllers.GetStep(iPattern, CControllers::kSustain, step) >= 0) {
			++count;
		}
	}
	return count;
}

// Quantises a pattern's sustain to semiquavers, steps and all, as the
// controllers play it back (CControllers::QuantiseSustainSteps()).
void QuantiseSustain(CControllers& ioControllers, int iPattern, double iLength) {
	TQuantisation sixteenths;
	sixteenths.fGrid = TQuantisation::kGrid16th;
	const int stepCount = CControllers::StepCount(CControllers::kSustain, ioControllers.Bars(iPattern));
	short steps[CControllers::kMaxSustainStepCount];
	short played[CControllers::kMaxSustainStepCount];
	for (int step = 0; step < stepCount; ++step) {
		steps[step] = static_cast<short>(ioControllers.GetStep(iPattern, CControllers::kSustain, step));
	}
	CControllers::QuantiseSustainSteps(steps, stepCount, iLength, iLength / ioControllers.Bars(iPattern), sixteenths, played);
	for (int step = 0; step < stepCount; ++step) {
		ioControllers.SetStep(iPattern, CControllers::kSustain, step, played[step]);
	}
}

void TestQuantisingMovesThePressesOfTheSustainPedal() {
	// Four bars of 4/4: a sustain step is a 128th note, so a semiquaver is
	// eight steps.
	const double length = kLength;
	CControllers controllers;
	// A press that went down in step 18 and was let go in step 30, one that
	// went down in step 37 and was let go in step 41, and a tap in step 61.
	SetSustain(controllers, 2, 18, ".###########.");
	SetSustain(controllers, 2, 37, ".###.");
	SetSustain(controllers, 2, 61, ".");
	// Another controller, and another pattern, are left as they are.
	controllers.SetStep(2, CControllers::kModWheel, 5, 64);
	SetSustain(controllers, 3, 18, ".###.");
	controllers.TakeChanged(2);
	QuantiseSustain(controllers, 2, length);
	CHECK(controllers.TakeChanged(2));
	// The pedal goes down where the steps that are on begin, 19, 38 and the
	// tap's 61, and moves to 16, 40 and 64; each press keeps its length.
	CHECK(HasSustain(controllers, 2, 15, ".###########."));
	CHECK(HasSustain(controllers, 2, 39, ".###."));
	CHECK(HasSustain(controllers, 2, 64, "."));
	CHECK(SustainStepsHolding(controllers, 2) == 13 + 5 + 1);
	CHECK(controllers.GetStep(2, CControllers::kModWheel, 5) == 64);
	CHECK(HasSustain(controllers, 3, 18, ".###."));
	// Quantising again changes nothing.
	QuantiseSustain(controllers, 2, length);
	CHECK(!controllers.TakeChanged(2));
}

void TestAQuantisedPatternPlaysItsSustainMovedAndKeepsItsSteps() {
	CControllers controllers;
	// Goes down in step 38, which semiquavers play in step 40.
	SetSustain(controllers, 0, 37, ".###.");
	TQuantisation sixteenths;
	sixteenths.fGrid = TQuantisation::kGrid16th;
	controllers.SetQuantisation(0, sixteenths);
	controllers.Advance(true, false, 0, 38.5 * kSustainStep, kLength, true);
	CHECK(controllers.GetOutputValue(kSustain) == 0);
	controllers.Advance(true, false, 0, 40.5 * kSustainStep, kLength, false);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
	CHECK(HasSustain(controllers, 0, 37, ".###."));
	// Off again, it plays as recorded.
	controllers.SetQuantisation(0, TQuantisation());
	controllers.Advance(true, false, 0, 38.5 * kSustainStep, kLength, true);
	CHECK(controllers.GetOutputValue(kSustain) == 127);
}

void TestQuantisedPressesThatOverlapBecomeOne() {
	CControllers controllers;
	// Let go of and pressed again in the same step, 28: the first press
	// moves from 20 to 24, exactly halfway, the second from 29 to 32, where
	// the first is still down, so they become one.
	SetSustain(controllers, 0, 19, ".########.##.");
	QuantiseSustain(controllers, 0, kLength);
	CHECK(HasSustain(controllers, 0, 22, " .##########. "));
	CHECK(SustainStepsHolding(controllers, 0) == 12);
	// Presses that do not overlap once moved stay apart: from 15 to 16, and
	// from 22 to 24.
	CControllers apart;
	SetSustain(apart, 0, 14, ".#####.");
	SetSustain(apart, 0, 21, ".##.");
	QuantiseSustain(apart, 0, kLength);
	CHECK(HasSustain(apart, 0, 14, " .#####. .##. "));
	CHECK(SustainStepsHolding(apart, 0) == 11);
}

void TestAPressAtTheEndMovesToTheStartOrIsCutOff() {
	CControllers controllers;
	// Goes down in step 509, three steps before the end: it moves to the
	// start, where its last step lies beyond the steps that hold something.
	SetSustain(controllers, 0, 508, ".##.");
	QuantiseSustain(controllers, 0, kLength);
	CHECK(HasSustain(controllers, 0, 0, "##."));
	CHECK(SustainStepsHolding(controllers, 0) == 3);
	// Goes down in step 501 and is held to the end: it moves to 504 and is
	// cut off there.
	CControllers held;
	SetSustain(held, 0, 500, ".###########");
	QuantiseSustain(held, 0, kLength);
	CHECK(HasSustain(held, 0, 503, ".########"));
	CHECK(SustainStepsHolding(held, 0) == 9);
}

int main() {
	TestNewDeviceHoldsNothing();
	TestLiveValuesReachTheOutputsWhileNotRunning();
	TestRecordingKeepsTheAverageOfAStep();
	TestOnlyStepsInWhichAControllerMovedAreReplaced();
	TestASwitchStepIsOnIfTheSwitchWasOnAtAnyMoment();
	TestPlaybackGlidesFromStepToStep();
	TestPlaybackOfASwitchJumps();
	TestPlaybackGlidesFromTheLastStepToTheFirst();
	TestMovingAControllerTakesItOverUntilThePatternStartsAgain();
	TestStoppingHandsTheOutputsToTheLiveInputs();
	TestRecordingGoesIntoThePatternBeingPlayed();
	TestChangesAreReported();
	TestTextRoundTrips();
	TestEveryControllerInEveryStepFits();
	TestATextThatCannotBeReadLeavesThePatternEmpty();
	TestASwitchLetGoOfGoesOff();
	TestWhereAControllerEndsUpWrapsRound();
	TestSustainIsKeptWhereThePedalIsDown();
	TestAQuickLiftOfSustainIsKept();
	TestSustainEndsWhereItsRecordingEnded();
	TestALivePedalThatIsDownKeepsItsOutput();
	TestAPedalSentAsItIsWasNotMoved();
	TestControllersKeepTheirLetters();
	TestQuantisingMovesThePressesOfTheSustainPedal();
	TestAQuantisedPatternPlaysItsSustainMovedAndKeepsItsSteps();
	TestQuantisedPressesThatOverlapBecomeOne();
	TestAPressAtTheEndMovesToTheStartOrIsCutOff();
	TestANewPatternIsFourBarsLong();
	TestEveryControllerInEveryStepOfSixteenBarsFits();
	TestStepsAreThirtySecondsOfABar();
	TestSettingTheLengthEmptiesStepsBeyondIt();
	TestAnOldTextIsFourBarsLong();
	TestATextIsReadWithoutTheControllers();

	return ReportChecks("Controllers");
}
