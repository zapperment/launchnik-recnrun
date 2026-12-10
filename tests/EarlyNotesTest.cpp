// Command-line tests for holding back early notes. Run with tests/run.sh.

#include "../EarlyNotes.h"

#include "Check.h"

namespace {

typedef CEarlyNotes::TNote TNote;

const double kWindow = CEarlyNotes::kWindow;

void TestNudgedWithinTheWindow() {
	CEarlyNotes notes;
	TNote taken[CEarlyNotes::kMaxNotes];
	CHECK(notes.Strike(60, 100, 10000.0, 0, 61000.0));
	CHECK(notes.Strike(64, 90, 10000.0 - kWindow - 1.0, 0, 60000.0));
	CHECK(notes.Strike(67, 80, 10500.0, 0, 30.0));

	// The bar at 10,000: 60 is on it, 64 too early, 67 after it.
	const int count = notes.TakeNudged(10000.0, taken);
	CHECK(count == 1);
	CHECK(taken[0].fNoteNumber == 60);
	CHECK(taken[0].fVelocity == 100);
	CHECK(taken[0].fHeld);
	CHECK(notes.Count() == 2);
}

void TestReleases() {
	CEarlyNotes notes;
	TNote taken[CEarlyNotes::kMaxNotes];
	notes.Strike(60, 100, 1000.0, -1, 0.0);
	notes.Strike(60, 110, 1200.0, -1, 0.0);
	// The latest one held is let go.
	CHECK(notes.Release(60, 1300.0));
	CHECK(notes.Release(60, 1400.0));
	CHECK(!notes.Release(60, 1500.0));
	CHECK(!notes.Release(62, 1500.0));
	const int count = notes.TakeNudged(2000.0, taken);
	CHECK(count == 2);
	CHECK(taken[0].fStruck == 1000.0 && !taken[0].fHeld && taken[0].fReleased == 1400.0);
	CHECK(taken[1].fStruck == 1200.0 && taken[1].fReleased == 1300.0);
}

void TestExpired() {
	CEarlyNotes notes;
	TNote taken[CEarlyNotes::kMaxNotes];
	notes.Strike(60, 100, 1000.0, 2, 500.0);
	notes.Strike(62, 100, 2000.0, 2, 1500.0);
	// A bar at 1000 + kWindow could still nudge the first.
	CHECK(notes.TakeExpired(1000.0 + kWindow, taken) == 0);
	CHECK(notes.TakeExpired(1000.0 + kWindow + 1.0, taken) == 1);
	CHECK(taken[0].fNoteNumber == 60);
	CHECK(taken[0].fPattern == 2 && taken[0].fPosition == 500.0);
	CHECK(notes.Count() == 1);
	notes.Clear();
	CHECK(notes.Count() == 0);
}

void TestFull() {
	CEarlyNotes notes;
	for (int i = 0; i < CEarlyNotes::kMaxNotes; ++i) {
		CHECK(notes.Strike(i, 100, i, -1, 0.0));
	}
	CHECK(!notes.Strike(100, 100, 100.0, -1, 0.0));
}

void TestTakenFromTheWindowBeforeRecordingStarts() {
	CEarlyNotes notes;
	TNote taken[CEarlyNotes::kMaxNotes];
	notes.Strike(60, 100, 10000.0 - kWindow - 1.0, -1, 0.0);
	notes.Strike(62, 100, 10000.0 - kWindow, -1, 0.0);
	notes.Strike(64, 100, 10020.0, -1, 0.0);
	// Recording starts at 10,000: 62 is just in time, 64 struck after it,
	// 60 too early.
	const int count = notes.TakeFrom(10000.0 - kWindow, taken);
	CHECK(count == 2);
	CHECK(taken[0].fNoteNumber == 62);
	CHECK(taken[1].fNoteNumber == 64);
	CHECK(notes.Count() == 1);
}

} // namespace

int main() {
	TestNudgedWithinTheWindow();
	TestReleases();
	TestExpired();
	TestFull();
	TestTakenFromTheWindowBeforeRecordingStarts();
	return ReportChecks("EarlyNotes");
}
