// Command-line tests for which notes sound. Run with tests/run.sh.

#include "../SoundingNotes.h"

#include "Check.h"

namespace {

// What the instrument is told: how many times each note was started and ended.
struct TInstrument {
	int fStarts[128] = {};
	int fEnds[128] = {};

	void Take(CSoundingNotes& ioNotes) {
		ioNotes.Sort();
		for (int i = 0; i < ioNotes.EventCount(); ++i) {
			const CSoundingNotes::TEvent& event = ioNotes.Event(i);
			++(event.fVelocity > 0 ? fStarts : fEnds)[event.fNoteNumber];
		}
		ioNotes.StartBatch();
	}
	bool Sounds(int iNote) const { return fStarts[iNote] > fEnds[iNote]; }
};

void TestAKeySoundsWhileHeld() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.KeyDown(60, 100, 0);
	instrument.Take(notes);
	CHECK(instrument.Sounds(60));
	notes.KeyUp(60, 0);
	instrument.Take(notes);
	CHECK(!instrument.Sounds(60));
}

void TestSustainHoldsAKeyLetGoOf() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.KeyDown(60, 100, 0);
	notes.SetSustain(true);
	notes.KeyUp(60, 0);
	notes.KeyDown(62, 100, 0);
	instrument.Take(notes);
	CHECK(instrument.Sounds(60));
	// A key still held goes on sounding when sustain goes off.
	notes.SetSustain(false);
	instrument.Take(notes);
	CHECK(!instrument.Sounds(60));
	CHECK(instrument.Sounds(62));
}

void TestANoteStruckAgainEndsAndStarts() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.SetSustain(true);
	notes.KeyDown(60, 100, 0);
	notes.KeyUp(60, 0);
	instrument.Take(notes);
	notes.KeyDown(60, 100, 5);
	CHECK(notes.EventCount() == 2);
	CHECK(notes.Event(0).fVelocity == 0);
	CHECK(notes.Event(1).fVelocity == 100);
	instrument.Take(notes);
	CHECK(instrument.fStarts[60] == 2);
	CHECK(instrument.fEnds[60] == 1);
	notes.SetSustain(false);
	instrument.Take(notes);
	CHECK(instrument.Sounds(60));
	notes.KeyUp(60, 0);
	instrument.Take(notes);
	CHECK(!instrument.Sounds(60));
}

void TestAPatternNoteEndsAtItsEnd() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.StartPatternNote(60, 100, 0, 150.0);
	notes.EndPatternNotesUntil(0.0, 100.0, 1.0, 63);
	instrument.Take(notes);
	CHECK(instrument.Sounds(60));
	notes.EndPatternNotesUntil(100.0, 200.0, 2.0, 63);
	CHECK(notes.EventCount() == 1);
	CHECK(notes.Event(0).fFrame == 25);
	instrument.Take(notes);
	CHECK(!instrument.Sounds(60));
}

void TestSustainHoldsAPatternNote() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.SetSustain(true);
	notes.StartPatternNote(60, 100, 0, 50.0);
	notes.EndPatternNotesUntil(0.0, 100.0, 1.0, 63);
	instrument.Take(notes);
	CHECK(instrument.Sounds(60));
	notes.SetSustain(false);
	instrument.Take(notes);
	CHECK(!instrument.Sounds(60));
}

void TestThePatternStrikesASustainedKeyAgain() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.SetSustain(true);
	notes.KeyDown(60, 100, 0);
	// A key that is held wins.
	notes.StartPatternNote(60, 90, 0, 50.0);
	instrument.Take(notes);
	CHECK(instrument.fStarts[60] == 1);
	notes.KeyUp(60, 0);
	notes.StartPatternNote(60, 90, 0, 50.0);
	instrument.Take(notes);
	CHECK(instrument.fStarts[60] == 2);
	CHECK(instrument.fEnds[60] == 1);
}

void TestAKeyEndsTheSamePatternNote() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.StartPatternNote(60, 90, 0, 500.0);
	notes.KeyDown(60, 100, 0);
	notes.EndPatternNotesUntil(0.0, 1000.0, 1.0, 63);
	instrument.Take(notes);
	CHECK(instrument.fStarts[60] == 2);
	CHECK(instrument.fEnds[60] == 1);
}

void TestEndingThePatternsNotesLeavesTheKeys() {
	CSoundingNotes notes;
	TInstrument instrument;
	notes.SetSustain(true);
	notes.KeyDown(60, 100, 0);
	notes.KeyUp(60, 0);
	notes.StartPatternNote(62, 100, 0, 50.0);
	notes.EndPatternNotesUntil(0.0, 100.0, 1.0, 63);
	notes.StartPatternNote(64, 100, 0, 500.0);
	notes.EndPatternNotes();
	instrument.Take(notes);
	CHECK(instrument.Sounds(60));
	CHECK(!instrument.Sounds(62));
	CHECK(!instrument.Sounds(64));
}

} // namespace

int main() {
	TestAKeySoundsWhileHeld();
	TestSustainHoldsAKeyLetGoOf();
	TestANoteStruckAgainEndsAndStarts();
	TestAPatternNoteEndsAtItsEnd();
	TestSustainHoldsAPatternNote();
	TestThePatternStrikesASustainedKeyAgain();
	TestAKeyEndsTheSamePatternNote();
	TestEndingThePatternsNotesLeavesTheKeys();

	return ReportChecks("SoundingNotes");
}
