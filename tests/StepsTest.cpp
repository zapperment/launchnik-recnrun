// Tests of the steps UNDO takes back (see CSteps).

#include <cstring>
#include <string>

#include "../Steps.h"
#include "Check.h"

namespace {

// CSteps is large; one is enough for all tests.
CSteps gSteps;

CSteps::TState State(const char* iNotes, const char* iControllers) {
	return { iNotes, static_cast<int>(std::strlen(iNotes)), iControllers, static_cast<int>(std::strlen(iControllers)) };
}

bool Is(const CSteps::TStep& iStep, int iPattern, const char* iNotes, const char* iControllers) {
	return iStep.fPattern == iPattern && std::string(iStep.fNotes, iStep.fNotesLength) == iNotes &&
		std::string(iStep.fControllers, iStep.fControllersLength) == iControllers;
}

void TestNoStepsAtFirst() {
	gSteps.Forget();
	CHECK(gSteps.Count() == 0);
	CHECK(gSteps.TakePattern() == -1);
}

void TestAMessageIsAStep() {
	gSteps.Forget();
	gSteps.Remember(2, State("3400AB", "c1"));
	CHECK(gSteps.Count() == 1);
	CHECK(Is(gSteps.Newest(), 2, "3400AB", "c1"));
	gSteps.DropNewest();
	CHECK(gSteps.Count() == 0);
}

void TestAMessageThatChangedNothingIsNoStep() {
	gSteps.Forget();
	gSteps.Remember(1, State("", ""));
	gSteps.ForgetIfUnchanged(State("", ""));
	CHECK(gSteps.Count() == 0);
	gSteps.Remember(1, State("", ""));
	gSteps.ForgetIfUnchanged(State("3400AB", ""));
	CHECK(gSteps.Count() == 1);
}

void TestATakeBecomesAStepOnceSomethingIsRecorded() {
	gSteps.Forget();
	gSteps.BeginTake(4, State("3400AB", ""));
	CHECK(gSteps.TakePattern() == 4);
	CHECK(gSteps.Count() == 0);
	// Nothing new, or another pattern changing, makes no step.
	gSteps.Changed(4, State("3400AB", ""));
	gSteps.Changed(5, State("3400CD", ""));
	CHECK(gSteps.Count() == 0);
	gSteps.Changed(4, State("3400ABCD", ""));
	CHECK(gSteps.Count() == 1);
	CHECK(Is(gSteps.Newest(), 4, "3400AB", ""));
	// More of the take is still the same step.
	gSteps.Changed(4, State("3400ABCDEF", "x"));
	CHECK(gSteps.Count() == 1);
	CHECK(Is(gSteps.Newest(), 4, "3400AB", ""));
}

void TestControllersAloneMakeATakeAStep() {
	gSteps.Forget();
	gSteps.BeginTake(0, State("", ""));
	gSteps.Changed(0, State("", "c"));
	CHECK(gSteps.Count() == 1);
}

void TestATakeThatRecordedNothingIsNoStep() {
	gSteps.Forget();
	gSteps.Remember(1, State("a", ""));
	gSteps.BeginTake(3, State("b", ""));
	gSteps.BeginTake(4, State("c", ""));
	CHECK(gSteps.Count() == 1);
	CHECK(Is(gSteps.Newest(), 1, "a", ""));
	gSteps.Changed(3, State("bb", ""));
	CHECK(gSteps.Count() == 1);
}

void TestStepsAreUndoneNewestFirst() {
	gSteps.Forget();
	gSteps.BeginTake(0, State("", ""));
	gSteps.Changed(0, State("3400AB", ""));
	gSteps.Remember(5, State("3200", "q"));
	gSteps.BeginTake(0, State("3400AB", ""));
	gSteps.Changed(0, State("3400ABCD", ""));
	CHECK(gSteps.Count() == 3);
	CHECK(Is(gSteps.Newest(), 0, "3400AB", ""));
	gSteps.DropNewest();
	CHECK(Is(gSteps.Newest(), 5, "3200", "q"));
	gSteps.DropNewest();
	CHECK(Is(gSteps.Newest(), 0, "", ""));
	gSteps.DropNewest();
	CHECK(gSteps.Count() == 0);
	gSteps.DropNewest();
	CHECK(gSteps.Count() == 0);
}

void TestAMessageEndsTheTake() {
	gSteps.Forget();
	gSteps.BeginTake(2, State("a", ""));
	gSteps.Remember(2, State("a", ""));
	CHECK(gSteps.TakePattern() == -1);
	gSteps.Changed(2, State("ab", ""));
	CHECK(gSteps.Count() == 1);
}

void TestUndoingEndsTheTake() {
	gSteps.Forget();
	gSteps.BeginTake(2, State("a", ""));
	gSteps.Changed(2, State("ab", ""));
	gSteps.DropNewest();
	CHECK(gSteps.TakePattern() == -1);
	gSteps.Changed(2, State("abc", ""));
	CHECK(gSteps.Count() == 0);
}

void TestAKeepForgetsEverything() {
	gSteps.Forget();
	gSteps.Remember(1, State("a", ""));
	gSteps.BeginTake(2, State("b", ""));
	gSteps.Forget();
	CHECK(gSteps.Count() == 0);
	CHECK(gSteps.TakePattern() == -1);
	gSteps.Changed(2, State("bc", ""));
	CHECK(gSteps.Count() == 0);
}

// The seventeenth step makes the oldest impossible to undo, whether it is a
// message or a take.
void TestSixteenStepsAtMost() {
	gSteps.Forget();
	char notes[CSteps::kMaxSteps + 2][4];
	for (int i = 0; i < CSteps::kMaxSteps + 1; ++i) {
		notes[i][0] = static_cast<char>('a' + i);
		notes[i][1] = 0;
		gSteps.Remember(i % 8, State(notes[i], ""));
	}
	CHECK(gSteps.Count() == CSteps::kMaxSteps);
	for (int i = CSteps::kMaxSteps; i >= 1; --i) {
		CHECK(Is(gSteps.Newest(), i % 8, notes[i], ""));
		gSteps.DropNewest();
	}
	CHECK(gSteps.Count() == 0);

	for (int i = 0; i < CSteps::kMaxSteps; ++i) {
		gSteps.Remember(0, State(notes[i], ""));
	}
	gSteps.BeginTake(3, State("take", ""));
	CHECK(gSteps.Count() == CSteps::kMaxSteps);
	gSteps.Changed(3, State("take2", ""));
	CHECK(gSteps.Count() == CSteps::kMaxSteps);
	CHECK(Is(gSteps.Newest(), 3, "take", ""));
	for (int i = CSteps::kMaxSteps - 1; i >= 1; --i) {
		gSteps.DropNewest();
		CHECK(Is(gSteps.Newest(), 0, notes[i], ""));
	}
	gSteps.DropNewest();
	CHECK(gSteps.Count() == 0);
}

// A whole pattern's notes and controllers fit in a step.
void TestTheLongestTextsFit() {
	gSteps.Forget();
	static char notes[CPattern::kMaxTextLength + 1];
	static char controllers[CControllers::kMaxTextLength + 1];
	std::memset(notes, 'n', CPattern::kMaxTextLength);
	std::memset(controllers, 'c', CControllers::kMaxTextLength);
	gSteps.Remember(7, State(notes, controllers));
	CHECK(gSteps.Newest().fNotesLength == CPattern::kMaxTextLength);
	CHECK(gSteps.Newest().fControllersLength == CControllers::kMaxTextLength);
	CHECK(Is(gSteps.Newest(), 7, notes, controllers));
}

} // namespace

int main() {
	TestNoStepsAtFirst();
	TestAMessageIsAStep();
	TestAMessageThatChangedNothingIsNoStep();
	TestATakeBecomesAStepOnceSomethingIsRecorded();
	TestControllersAloneMakeATakeAStep();
	TestATakeThatRecordedNothingIsNoStep();
	TestStepsAreUndoneNewestFirst();
	TestAMessageEndsTheTake();
	TestUndoingEndsTheTake();
	TestAKeepForgetsEverything();
	TestSixteenStepsAtMost();
	TestTheLongestTextsFit();
	return ReportChecks("Steps");
}
