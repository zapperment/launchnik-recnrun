#pragma once

#include "Pattern.h"
#include "Controllers.h"

// Vocabulary follows CONTEXT.md: step, take, UNDO.
//
// The steps UNDO can take back, newest first, each as what its pattern held
// just before it: the pattern's text and its controllers' text. Remembered
// only here, never saved, and forgotten by every keep (docs/adr/0006).
//
// A take is begun when recording into a pattern starts, but becomes a step
// only once the pattern differs from what it held then, so that a take that
// records nothing is no step. Until another step or take comes, whatever more
// the pattern gets, notes let go of after recording ended included, belongs
// to it. Knows nothing of the host, so that it can be tested on the command
// line.
class CSteps {
public:
	static const int kMaxSteps = 16;

	struct TState {
		const char* fNotes;
		int fNotesLength;
		const char* fControllers;
		int fControllersLength;
	};
	struct TStep {
		int fPattern;
		char fNotes[CPattern::kMaxTextLength + 1];
		int fNotesLength;
		char fControllers[CControllers::kMaxTextLength + 1];
		int fControllersLength;
	};

	// A step of iPattern, which held iBefore: a duplicate, clear or quantise
	// message. Ends the take there may be. The oldest step goes once there
	// are more than kMaxSteps.
	void Remember(int iPattern, const TState& iBefore);
	// Takes back Remember() if iAfter is what the step's pattern held before.
	void ForgetIfUnchanged(const TState& iAfter);

	// Recording into iPattern, which holds iBefore, starts. Ends the take
	// there may be.
	void BeginTake(int iPattern, const TState& iBefore);
	// iPattern now holds iNow: if the take is into it and not yet a step, it
	// becomes one, unless iNow is what the pattern held when it began.
	void Changed(int iPattern, const TState& iNow);
	// No take is going on any more; what the pattern gets from now on is
	// nobody's step.
	void EndTake();
	// The pattern of the take, until another step or take comes, or -1.
	int TakePattern() const { return fTakePattern; }

	int Count() const { return fCount; }
	// The newest step, which Undo() takes back; Count() must not be 0.
	const TStep& Newest() const;
	// Forgets the newest step, and the take there may be.
	void DropNewest();
	// Forgets every step and the take there may be.
	void Forget();

private:
	TStep& Slot(int iIndex);
	// A free slot for a new step, dropping the oldest if there is none.
	TStep& Push();
	static void Store(TStep& oStep, int iPattern, const TState& iState);
	static bool Holds(const TStep& iStep, const TState& iState);

	// kMaxSteps steps, oldest at fFirst, and one more for a take that is no
	// step yet.
	TStep fSlots[kMaxSteps + 1];
	int fFirst = 0;
	int fCount = 0;
	int fTakePattern = -1;
	// Whether the take is a step already (the newest), or still waits in
	// fSlots[fTakeSlot].
	bool fTakeIsStep = false;
	int fTakeSlot = 0;
};
