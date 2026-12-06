// Command-line tests for recording and playing back controllers. Run with
// tests/run.sh.

#include <cstring>

#include "../Controllers.h"

#include "Check.h"

namespace {

// Four bars of 4/4 in 15360 PPQ, and a batch of about a fifth of a step.
const double kLength = 4 * 4 * 15360.0;
const double kStep = kLength / CControllers::kStepCount;
const double kBatch = kStep / 5;

const int kMod = CControllers::kModWheel;
const int kBend = CControllers::kPitchBend;
const int kControl1 = CControllers::kFirstControl;
const int kSwitch1 = CControllers::kFirstSwitch;
const int kSustain = CControllers::kSustain;
// The batches of the sustain tests: a quarter of one of its steps.
const double kSustainStep = kLength / CControllers::kSustainStepCount;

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
		for (int step = 0; step < CControllers::StepCount(controller); ++step) {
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
	for (int step = 0; step < CControllers::kStepCount; ++step) {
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
	controllers.SetStep(0, kMod, CControllers::kStepCount - 1, 100);
	controllers.SetStep(0, kMod, 0, 0);
	controllers.Advance(true, false, 0, kLength - kStep / 2, kLength, true);
	CHECK(controllers.GetOutputValue(kMod) == 50);
}

void TestMovingAControllerTakesItOverUntilThePatternStartsAgain() {
	CControllers controllers;
	for (int step = 0; step < CControllers::kStepCount; ++step) {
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
	for (int step = 0; step < CControllers::kStepCount; ++step) {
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
	for (int step = 0; step < CControllers::kStepCount; ++step) {
		if (step % 3 != 0) {
			controllers.SetStep(1, kBend, step, step * 128);
			controllers.SetStep(1, kMod, step, step % 128);
			controllers.SetStep(1, kSwitch1 + 7, step, step % 2 == 0 ? 127 : 0);
		}
	}
	for (int step = 0; step < CControllers::kSustainStepCount; ++step) {
		controllers.SetStep(1, kSustain, step, step % 5 == 0 ? -1 : (step % 2 == 0 ? 127 : 0));
	}
	controllers.SetStep(1, CControllers::kExpression, 9, 99);
	controllers.SetStep(1, CControllers::kFootSwitch, 127, 127);
	controllers.SetStep(1, kBend, 5, CControllers::kPitchBendMax);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(1, text);
	CHECK(length == static_cast<int>(std::strlen(text)));
	CHECK(text[0] == '1');

	CControllers loaded;
	CHECK(loaded.Load(4, text, length));
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		for (int step = 0; step < CControllers::StepCount(controller); ++step) {
			CHECK(loaded.GetStep(4, controller, step) == controllers.GetStep(1, controller, step));
		}
	}
}

void TestEveryControllerInEveryStepFits() {
	CControllers controllers;
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		for (int step = 0; step < CControllers::StepCount(controller); ++step) {
			controllers.SetStep(0, controller, step, CControllers::MaxValue(controller));
		}
	}
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(0, text);
	CHECK(length == CControllers::kMaxTextLength);
	// Two realtime strings of 2,048 characters hold it.
	CHECK(length <= 2 * 2048);
	CControllers loaded;
	CHECK(loaded.Load(0, text, length));
	CHECK(loaded.GetStep(0, kBend, 127) == CControllers::kPitchBendMax);
	CHECK(loaded.GetStep(0, kSwitch1 + 7, 127) == 127);
}

void TestATextThatCannotBeReadLeavesThePatternEmpty() {
	CControllers controllers;
	controllers.SetStep(0, kMod, 0, 5);
	CHECK(!controllers.Load(0, "2B", 2));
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
	const int last = CControllers::kStepCount - 1;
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
	for (int step = 0; step < CControllers::kSustainStepCount; ++step) {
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
	for (int step = 0; step < CControllers::kSustainStepCount; ++step) {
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
	for (int step = 0; step < CControllers::kSustainStepCount; ++step) {
		if (iControllers.GetStep(iPattern, CControllers::kSustain, step) >= 0) {
			++count;
		}
	}
	return count;
}

void TestQuantisingMovesThePressesOfTheSustainPedal() {
	// Four bars of 4/4: a sustain step is a 128th note, so a semiquaver is
	// eight steps.
	const double length = kLength;
	const double semiquaver = 3840.0;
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
	controllers.QuantiseSustain(2, length, semiquaver);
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
	controllers.QuantiseSustain(2, length, semiquaver);
	CHECK(!controllers.TakeChanged(2));
}

void TestQuantisedPressesThatOverlapBecomeOne() {
	CControllers controllers;
	// Let go of and pressed again in the same step, 28: the first press
	// moves from 20 to 24, exactly halfway, the second from 29 to 32, where
	// the first is still down, so they become one.
	SetSustain(controllers, 0, 19, ".########.##.");
	controllers.QuantiseSustain(0, kLength, 3840.0);
	CHECK(HasSustain(controllers, 0, 22, " .##########. "));
	CHECK(SustainStepsHolding(controllers, 0) == 12);
	// Presses that do not overlap once moved stay apart: from 15 to 16, and
	// from 22 to 24.
	CControllers apart;
	SetSustain(apart, 0, 14, ".#####.");
	SetSustain(apart, 0, 21, ".##.");
	apart.QuantiseSustain(0, kLength, 3840.0);
	CHECK(HasSustain(apart, 0, 14, " .#####. .##. "));
	CHECK(SustainStepsHolding(apart, 0) == 11);
}

void TestAPressAtTheEndMovesToTheStartOrIsCutOff() {
	CControllers controllers;
	// Goes down in step 509, three steps before the end: it moves to the
	// start, where its last step lies beyond the steps that hold something.
	SetSustain(controllers, 0, 508, ".##.");
	controllers.QuantiseSustain(0, kLength, 3840.0);
	CHECK(HasSustain(controllers, 0, 0, "##."));
	CHECK(SustainStepsHolding(controllers, 0) == 3);
	// Goes down in step 501 and is held to the end: it moves to 504 and is
	// cut off there.
	CControllers held;
	SetSustain(held, 0, 500, ".###########");
	held.QuantiseSustain(0, kLength, 3840.0);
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
	TestQuantisedPressesThatOverlapBecomeOne();
	TestAPressAtTheEndMovesToTheStartOrIsCutOff();

	return ReportChecks("Controllers");
}
