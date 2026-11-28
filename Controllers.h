#pragma once

// Vocabulary follows CONTEXT.md: controllers, controller outputs, live inputs,
// pattern, REC, running.
//
// The controllers of the device: what arrives for each of them on the live
// inputs or through Remote, what each pattern holds of them, and what the
// controller outputs emit. Knows nothing of the host, so that it can be
// tested on the command line.
//
// A pattern holds each controller in kStepCount steps (demisemiquavers in four
// bars of 4/4); a step that has never been recorded holds nothing. Recording
// replaces a controller only in the steps in which it was moved, with the
// average of its value over the step, a switch with whether it was on at any
// moment of the step. Played back, a controller glides in a straight line from
// one step to the next, a switch jumps; across steps that hold nothing, the
// output stays where it is. Moving a controller on the live inputs takes its
// output over from the pattern until the pattern next starts from its
// beginning.
class CControllers {
public:
	static const int kPatternCount = 8;
	static const int kStepCount = 128;
	static const int kControlCount = 8;
	static const int kSwitchCount = 8;

	// The controllers, in the order of the controller outputs.
	enum EController {
		kPitchBend,
		kModWheel,
		kAftertouch,
		kFirstControl,
		kFirstSwitch = kFirstControl + kControlCount,
		kControllerCount = kFirstSwitch + kSwitchCount
	};

	// Pitch bend runs from 0 to 16383, 8192 at rest; switches are 0 or 127;
	// the others run from 0 to 127.
	static const int kPitchBendMax = 16383;
	static const int kPitchBendRest = 8192;
	static int MaxValue(int iController);
	static bool IsSwitch(int iController);

	// A pattern's controllers as text, which is how they are kept: empty for
	// a pattern that holds none, otherwise the format version "1", then for
	// each controller that holds at least one step, in order, the letter of
	// its number (A for pitch bend, B for mod wheel, ...), followed by its
	// steps: pitch bend in three characters each, a switch three steps to a
	// character, the others in two characters each; six bits to a character
	// (A-Z, a-z, 0-9, "-", "_"), most significant first. A step that holds
	// nothing is the largest number its characters can carry, or for a switch
	// 0 (on is 2, off 1).
	static const int kMaxTextLength = 1 + (1 + 3 * kStepCount) + 10 * (1 + 2 * kStepCount) + 8 * (1 + (kStepCount + 2) / 3);

	CControllers();

	// What arrives for a controller on the live inputs or through Remote.
	void SetLive(int iController, int iValue);

	// Moves on by one batch. iPattern is the selected pattern, or -1;
	// iPosition is where in the pattern the batch starts and iLength how long
	// the pattern is, both in ticks; iRestarted says whether the pattern
	// started again from somewhere else than where the last batch ended (a
	// jump, a new pattern, the device starting to run).
	void Advance(bool iRunning, bool iRecording, int iPattern, double iPosition, double iLength, bool iRestarted);

	// What a controller output emits: pitch bend from -1 to 1, the others
	// from 0 to 1.
	double GetOutput(int iController) const;
	int GetOutputValue(int iController) const { return fOutput[iController]; }

	// What a pattern holds of a controller in a step, or -1 for nothing.
	int GetStep(int iPattern, int iController, int iStep) const;
	void SetStep(int iPattern, int iController, int iStep, int iValue);

	// A pattern's controllers as text, and loading them from a kept text.
	// Load returns false, and leaves the pattern empty, for a text it cannot
	// read.
	int Encode(int iPattern, char oText[]) const;
	bool Load(int iPattern, const char iText[], int iLength);
	void Clear(int iPattern);

	// Whether a pattern's controllers changed since this was last asked.
	bool TakeChanged(int iPattern);

private:
	void FinishStep();
	int PlaybackValue(int iPattern, int iController, double iPosition, double iLength) const;

	short fSteps[kPatternCount][kControllerCount][kStepCount];
	bool fChanged[kPatternCount];

	int fLive[kControllerCount];
	// Whether a controller was moved, or a switch on, since the last batch.
	bool fMovedSinceBatch[kControllerCount];
	bool fOnSinceBatch[kControllerCount];
	// Whether the live inputs have taken a controller's output over from the
	// pattern.
	bool fTakenOver[kControllerCount];
	int fOutput[kControllerCount];
	// Where in the pattern the last batch started, to tell when it wraps.
	double fLastPosition;

	// The step being recorded: which pattern and step, and per controller
	// whether it was moved in it, whether a switch was on, and the sum of the
	// values of its batches.
	int fRecordingPattern;
	int fRecordingStep;
	bool fStepMoved[kControllerCount];
	bool fStepOn[kControllerCount];
	double fStepSum[kControllerCount];
	int fStepBatches;
};
