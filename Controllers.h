#pragma once

#include "Quantisation.h"

// Vocabulary follows CONTEXT.md: controllers, pedals, sustain, controller
// outputs, live inputs, pattern, REC, running.
//
// The controllers of the device: what arrives for each of them on the live
// inputs or through Remote, what each pattern holds of them, and what the
// controller outputs emit. Knows nothing of the host, so that it can be
// tested on the command line.
//
// A pattern holds each controller in kStepsPerBar steps for each bar of its
// length (demisemiquavers in 4/4); a step that has never been recorded holds
// nothing. Recording
// replaces a controller only in the steps in which it was moved, with the
// average of its value over the step, a switch with whether it was on at any
// moment of the step. Where that is not where the controller ended up, the next
// step holds that, unless it was moved there too, so that a switch let go of
// goes off and a wheel comes to rest. Played back, a controller glides in a straight line from
// one step to the next, a switch jumps; across steps that hold nothing, the
// output stays where it is. Moving a controller on the live inputs takes its
// output over from the pattern until the pattern next starts from its
// beginning.
//
// Sustain differs, since it holds notes (see docs/adr/0001): its steps are four
// times as fine; a step is on if the pedal was down throughout it, off if it
// was let go of or pressed in it, and holds nothing if it was up throughout. In
// a step that holds nothing the output follows the live pedal, and a live pedal
// that is down when the pattern starts again keeps its output.
class CControllers {
public:
	static const int kPatternCount = 8;
	static const int kStepsPerBar = 32;
	static const int kSustainStepsPerBar = 4 * kStepsPerBar;
	// A pattern's length in bars, as CPattern has it, and the most steps.
	static const int kDefaultBars = 4;
	static const int kMaxBars = 16;
	static const int kMaxStepCount = kMaxBars * kStepsPerBar;
	static const int kMaxSustainStepCount = kMaxBars * kSustainStepsPerBar;
	static const int kControlCount = 8;
	static const int kSwitchCount = 8;

	// The controllers. Their numbers are part of the kept texts, so new ones
	// go at the end.
	enum EController {
		kPitchBend,
		kModWheel,
		kAftertouch,
		kFirstControl,
		kFirstSwitch = kFirstControl + kControlCount,
		kSustain = kFirstSwitch + kSwitchCount,
		kExpression,
		kFootSwitch,
		kControllerCount
	};

	// Pitch bend runs from 0 to 16383, 8192 at rest; switches, sustain and the
	// foot switch are 0 or 127; the others run from 0 to 127.
	static const int kPitchBendMax = 16383;
	static const int kPitchBendRest = 8192;
	static int MaxValue(int iController);
	static bool IsSwitch(int iController);
	// The steps of a controller in a pattern iBars long.
	static int StepCount(int iController, int iBars);

	// A pattern's controllers as text, which is how they are kept: empty for
	// a pattern that holds none, otherwise the format version "2", the
	// pattern's length in bars as one character, then for each controller that holds at least one step, in order, the letter of
	// its number (A for pitch bend, B for mod wheel, ...), followed by its
	// steps: pitch bend in three characters each, a switch three steps to a
	// character, the others in two characters each; six bits to a character
	// (A-Z, a-z, 0-9, "-", "_"), most significant first. A step that holds
	// nothing is the largest number its characters can carry, or for a switch
	// 0 (on is 2, off 1). Version "1" had no length: four bars (see
	// docs/adr/0004).
	static const int kMaxTextLength = 2 + (1 + 3 * kMaxStepCount) + 11 * (1 + 2 * kMaxStepCount) + 9 * (1 + (kMaxStepCount + 2) / 3) + (1 + (kMaxSustainStepCount + 2) / 3);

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

	// A pattern's length in bars. Setting it empties the steps beyond it.
	int Bars(int iPattern) const { return fBars[iPattern]; }
	void SetBars(int iPattern, int iBars);

	// Whether a pattern holds anything of any controller.
	bool HoldsAny(int iPattern) const;

	// What a pattern holds of a controller in a step, or -1 for nothing.
	int GetStep(int iPattern, int iController, int iStep) const;
	void SetStep(int iPattern, int iController, int iStep, int iValue);

	// A pattern's controllers as text, and loading them, and the length,
	// from a kept text. Load returns false, and leaves the pattern empty, for
	// a text it cannot read; an empty text leaves the length as it is.
	int Encode(int iPattern, char oText[]) const;
	bool Load(int iPattern, const char iText[], int iLength);

	// Reading a text without the controllers, as the display does: the
	// length of a text in bars and where its first controller starts, false
	// for a text that is empty or cannot be read; and the controller that
	// starts at ioAt, with its StepCount(oController, iBars) steps in oSteps,
	// which has room for kMaxSustainStepCount; ioAt moves on to the next.
	// False for a text that cannot be read.
	static bool ReadHeader(const char iText[], int iLength, int& oBars, int& oAt);
	static bool ReadController(const char iText[], int iLength, int iBars, int& ioAt, int& oController, short oSteps[]);
	void Clear(int iPattern);

	// A pattern's quantisation, which moves the presses of its sustain pedal
	// as it is played back (QuantiseSustainSteps()); the steps as recorded
	// stay as they are. Off for a new device; Clear() and Load() leave it.
	void SetQuantisation(int iPattern, const TQuantisation& iQuantisation);

	// The iStepCount steps of the sustain pedal, iSteps, of a pattern iLength
	// ticks long, as iQuantisation plays them, in oSteps: every press moved
	// so that the pedal goes down where iQuantisation puts it
	// (TQuantisation::Start()). A press keeps its length, but is cut off at
	// the end of the pattern; presses that then overlap become one. A press
	// is a stretch of steps that are on, with the step in which the pedal
	// went down and the one in which it was let go, if they are off; the
	// pedal goes down where the steps that are on begin. A step that is off
	// between steps that hold nothing is a press of its own. Off, oSteps is
	// iSteps.
	static void QuantiseSustainSteps(const short iSteps[], int iStepCount, double iLength, double iBarLength, const TQuantisation& iQuantisation, short oSteps[]);

	// Whether a pattern's controllers changed since this was last asked.
	bool TakeChanged(int iPattern);

private:
	void MarkChanged(int iPattern);
	void UpdatePlayedSustain(int iPattern, double iLength);
	void FinishStep();
	void FinishSustainStep();
	void RecordSustain(int iPattern, double iPosition, double iLength);
	int PlaybackValue(int iPattern, int iController, double iPosition, double iLength) const;
	short* Steps(int iPattern, int iController);
	const short* Steps(int iPattern, int iController) const;

	// Sustain's row is not used; its steps are in fSustainSteps.
	short fSteps[kPatternCount][kControllerCount][kMaxStepCount];
	short fSustainSteps[kPatternCount][kMaxSustainStepCount];
	int fBars[kPatternCount];
	bool fChanged[kPatternCount];
	// Each pattern's quantisation, and its sustain as played back, worked
	// out for a pattern fPlayedSustainLength ticks long, or -1 if not yet.
	TQuantisation fQuantisation[kPatternCount];
	short fPlayedSustain[kPatternCount][kMaxSustainStepCount];
	double fPlayedSustainLength[kPatternCount];

	int fLive[kControllerCount];
	// Whether a controller was moved, or a switch on, since the last batch.
	bool fMovedSinceBatch[kControllerCount];
	bool fOnSinceBatch[kControllerCount];
	bool fOffSinceBatch[kControllerCount];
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
	int fStepLast[kControllerCount];
	int fStepBatches;

	// The step of sustain being recorded, and whether the pedal was moved, up
	// or down at any moment in it.
	int fSustainPattern;
	int fSustainStep;
	bool fSustainMoved;
	bool fSustainUp;
	bool fSustainDown;
};
