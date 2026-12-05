// Command-line tests for choosing the selected pattern. Run with tests/run.sh.

#include "../PatternSelection.h"

#include "Check.h"

namespace {

typedef CPatternSelection::TReason TReason;

// The values Launchnik emits in pattern mode: 0 for no pattern, n / 8 for
// pattern n.
double Launchnik(int iPattern) {
	return iPattern / 8.0;
}

void TestSteps() {
	CHECK(CPatternSelection::StepOf(0.0) == 0);
	CHECK(CPatternSelection::StepOf(-1.0) == 0);
	for (int pattern = 1; pattern <= 8; ++pattern) {
		CHECK(CPatternSelection::StepOf(Launchnik(pattern)) == pattern);
	}
	// The nearest step, as a Combinator reads it.
	CHECK(CPatternSelection::StepOf(0.06) == 0);
	CHECK(CPatternSelection::StepOf(0.07) == 1);
	CHECK(CPatternSelection::StepOf(0.3) == 2);
	CHECK(CPatternSelection::StepOf(5.0) == 8);
}

void TestInputInChargeAtFirst() {
	// A song saved with Launchnik's track stopped opens with no pattern,
	// whatever Reason's selection holds.
	CPatternSelection selection;
	selection.Load(TReason{ 0, 0.0, 0 }, true, Launchnik(0), 0.0);
	CHECK(selection.FromInput());
	CHECK(selection.Selected() == -1);
	// The same value on the input is no change.
	CHECK(!selection.Update(TReason{ 0, 0.0, 0 }, true, Launchnik(0), 1000.0));
	CHECK(selection.Selected() == -1);

	selection.Load(TReason{ 2, 0.0, 0 }, true, Launchnik(5), 3840.0);
	CHECK(selection.Selected() == 4);
	CHECK(selection.Start() == 3840.0);
	CHECK(selection.Update(TReason{ 2, 0.0, 0 }, true, Launchnik(6), 2000.0));
	CHECK(selection.Selected() == 5);
}

void TestReasonInChargeWithoutCable() {
	CPatternSelection selection;
	selection.Load(TReason{ 2, 0.0, 0 }, false, 0.0, 0.0);
	CHECK(!selection.FromInput());
	CHECK(selection.Selected() == 2);
}

void TestLastChangeWins() {
	CPatternSelection selection;
	selection.Load(TReason{ 0, 0.0, 0 }, true, 0.0, 0.0);
	selection.Update(TReason{ 0, 0.0, 0 }, true, Launchnik(3), 0.0);
	CHECK(selection.Selected() == 2);

	// Another pattern chosen in Reason wins.
	selection.Update(TReason{ 1, 0.0, 0 }, true, Launchnik(3), 100.0);
	CHECK(!selection.FromInput());
	CHECK(selection.Selected() == 1);

	// And the input again.
	selection.Update(TReason{ 1, 0.0, 0 }, true, Launchnik(4), 200.0);
	CHECK(selection.Selected() == 3);

	// A click on the pattern Reason already holds counts as a change.
	selection.Update(TReason{ 1, 0.0, 1 }, true, Launchnik(4), 300.0);
	CHECK(selection.Selected() == 1);

	selection.Update(TReason{ 1, 0.0, 1 }, true, Launchnik(5), 400.0);
	CHECK(selection.Selected() == 4);

	// So does a new pattern clip in a lane with the same pattern.
	selection.Update(TReason{ 1, 61440.0, 1 }, true, Launchnik(5), 61440.0);
	CHECK(selection.Selected() == 1);
	CHECK(selection.Start() == 61440.0);

	// No pattern on the input.
	selection.Update(TReason{ 1, 61440.0, 1 }, true, Launchnik(0), 62000.0);
	CHECK(selection.FromInput());
	CHECK(selection.Selected() == -1);
}

void TestPlugging() {
	CPatternSelection selection;
	selection.Load(TReason{ 0, 0.0, 0 }, false, 0.0, 0.0);
	CHECK(selection.Selected() == 0);

	// Plugging in counts as a change, even to the pattern Reason holds.
	CHECK(selection.Update(TReason{ 0, 0.0, 0 }, true, Launchnik(1), 5000.0));
	CHECK(selection.FromInput());
	CHECK(selection.Selected() == 0);
	CHECK(selection.Start() == 5760.0);

	selection.Update(TReason{ 0, 0.0, 0 }, true, Launchnik(7), 6000.0);
	CHECK(selection.Selected() == 6);

	// Unplugging is no change.
	CHECK(!selection.Update(TReason{ 0, 0.0, 0 }, false, 0.0, 7000.0));
	CHECK(selection.FromInput());
	CHECK(selection.Selected() == 6);

	// Plugged in again, with the same value: a change all the same.
	CHECK(selection.Update(TReason{ 0, 0.0, 0 }, true, Launchnik(7), 8000.0));
	CHECK(selection.Start() == 7680.0);
}

void TestStartOnTheGrid() {
	CPatternSelection selection;
	selection.Load(TReason{ 0, 0.0, 0 }, true, 0.0, 0.0);
	// The value arrives a little after the switch point, or in the batch just
	// before it.
	selection.Update(TReason{ 0, 0.0, 0 }, true, Launchnik(2), 61440.0 + 40.0);
	CHECK(selection.Start() == 61440.0);
	selection.Update(TReason{ 0, 0.0, 0 }, true, Launchnik(3), 122880.0 - 40.0);
	CHECK(selection.Start() == 122880.0);
	selection.SetInputStart(959.0);
	CHECK(selection.Start() == 0.0);
	selection.SetInputStart(961.0);
	CHECK(selection.Start() == 1920.0);
	// Reason's selection has a start of its own.
	selection.Update(TReason{ 3, 30720.0, 0 }, true, Launchnik(3), 130000.0);
	CHECK(selection.Start() == 30720.0);
}

void TestBothInOneBatch() {
	CPatternSelection selection;
	selection.Load(TReason{ 0, 0.0, 0 }, true, 0.0, 0.0);
	selection.Update(TReason{ 4, 0.0, 0 }, true, Launchnik(2), 0.0);
	CHECK(selection.FromInput());
	CHECK(selection.Selected() == 1);
}

void TestRelaunch() {
	// Reason's selection, pattern 3: relaunched, it starts on the grid and is
	// no longer Reason's to place.
	CPatternSelection selection;
	selection.Load(TReason{ 2, 0.0, 0 }, false, 0.0, 0.0);
	selection.Relaunch(61500.0);
	CHECK(selection.Selected() == 2);
	CHECK(selection.Start() == 61440.0);
	// The same input step and Reason's unchanged selection change nothing.
	CHECK(!selection.Update(TReason{ 2, 0.0, 0 }, false, 0.0, 70000.0));
	CHECK(selection.Start() == 61440.0);
	// The pattern input's own pattern, relaunched.
	selection.Update(TReason{ 2, 0.0, 0 }, true, Launchnik(5), 80000.0);
	selection.Relaunch(122880.0);
	CHECK(selection.Selected() == 4);
	CHECK(selection.Start() == 122880.0);
	CHECK(!selection.Update(TReason{ 2, 0.0, 0 }, true, Launchnik(5), 130000.0));
	// No pattern stays none.
	selection.Update(TReason{ 2, 0.0, 0 }, true, Launchnik(0), 140000.0);
	selection.Relaunch(150000.0);
	CHECK(selection.Selected() == -1);
	// A click wins afterwards.
	selection.Update(TReason{ 2, 0.0, 1 }, true, Launchnik(0), 160000.0);
	CHECK(selection.Selected() == 2);
}

} // namespace

int main() {
	TestSteps();
	TestInputInChargeAtFirst();
	TestReasonInChargeWithoutCable();
	TestLastChangeWins();
	TestPlugging();
	TestStartOnTheGrid();
	TestBothInOneBatch();
	TestRelaunch();
	return ReportChecks("PatternSelection");
}
