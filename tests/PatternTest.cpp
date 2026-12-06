// Tests of quantising a pattern's notes (see CPattern::Quantise()).

#include "../Pattern.h"
#include "Check.h"

namespace {

// Four bars of 4/4 at 15360 PPQ, and a semiquaver.
const TJBox_Int32 kLength = 16 * 15360;
const TJBox_Int32 kSemiquaver = 3840;

TRecordedNote Note(TJBox_Int32 iStart, TJBox_Int32 iLength, int iNoteNumber, int iVelocity) {
	TRecordedNote note;
	note.fStart = iStart;
	note.fLength = iLength;
	note.fNoteNumber = static_cast<TJBox_UInt8>(iNoteNumber);
	note.fVelocity = static_cast<TJBox_UInt8>(iVelocity);
	return note;
}

bool IsNote(const TRecordedNote& iNote, TJBox_Int32 iStart, TJBox_Int32 iLength, int iNoteNumber, int iVelocity) {
	return iNote.fStart == iStart && iNote.fLength == iLength && iNote.fNoteNumber == iNoteNumber && iNote.fVelocity == iVelocity;
}

bool SameText(const CPattern& iA, const CPattern& iB) {
	return iA.TextLength() == iB.TextLength() && iA.StartsWith(iB.Text(), iB.TextLength());
}

void TestNotesMoveToTheNearestSemiquaver() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.Add(Note(kSemiquaver * 5 - 1000, 2000, 62, 80));
	pattern.Add(Note(kSemiquaver * 7 + 1919, 500, 64, 70));
	pattern.Quantise(kSemiquaver, kLength);
	CHECK(pattern.NoteCount() == 3);
	// Their lengths stay as they were.
	CHECK(IsNote(pattern.Note(0), 0, 1000, 60, 90));
	CHECK(IsNote(pattern.Note(1), kSemiquaver * 5, 2000, 62, 80));
	CHECK(IsNote(pattern.Note(2), kSemiquaver * 7, 500, 64, 70));
}

void TestANoteExactlyHalfwayMovesLater() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver * 3 + kSemiquaver / 2, 1000, 60, 90));
	pattern.Quantise(kSemiquaver, kLength);
	CHECK(IsNote(pattern.Note(0), kSemiquaver * 4, 1000, 60, 90));
}

void TestANoteJustBeforeTheEndMovesToTheStart() {
	CPattern pattern;
	pattern.Add(Note(kLength - 100, 3000, 60, 90));
	pattern.Add(Note(kLength - kSemiquaver / 2, 3000, 62, 90));
	pattern.Quantise(kSemiquaver, kLength);
	CHECK(IsNote(pattern.Note(0), 0, 3000, 60, 90));
	CHECK(IsNote(pattern.Note(1), 0, 3000, 62, 90));
}

void TestANoteThatNowRunsPastTheEndIsCutOff() {
	CPattern pattern;
	pattern.Add(Note(kLength - kSemiquaver - 1000, kSemiquaver + 900, 60, 90));
	pattern.Quantise(kSemiquaver, kLength);
	CHECK(IsNote(pattern.Note(0), kLength - kSemiquaver, kSemiquaver, 60, 90));
}

void TestNotesOfTheSamePitchOnTheSameSemiquaverBecomeOne() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver * 2 - 300, 1000, 60, 50));
	pattern.Add(Note(kSemiquaver * 2 - 50, 400, 64, 70));
	pattern.Add(Note(kSemiquaver * 2 + 200, 3000, 60, 40));
	pattern.Add(Note(kSemiquaver * 2 + 300, 500, 60, 100));
	pattern.Quantise(kSemiquaver, kLength);
	// The higher velocity and the longer length; another pitch stays apart.
	CHECK(pattern.NoteCount() == 2);
	CHECK(IsNote(pattern.Note(0), kSemiquaver * 2, 3000, 60, 100));
	CHECK(IsNote(pattern.Note(1), kSemiquaver * 2, 400, 64, 70));
}

void TestTheTextFollowsTheNotes() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.Add(Note(kSemiquaver * 2 + 100, 1000, 60, 90));
	pattern.Quantise(kSemiquaver, kLength);
	CPattern loaded;
	loaded.Load(pattern.Text(), pattern.TextLength());
	CHECK(loaded.NoteCount() == 2);
	CHECK(IsNote(loaded.Note(1), kSemiquaver * 2, 1000, 60, 90));
	CHECK(SameText(loaded, pattern));
	// Quantising again changes nothing, not even the text.
	CPattern again;
	again.Load(pattern.Text(), pattern.TextLength());
	again.Quantise(kSemiquaver, kLength);
	CHECK(SameText(again, pattern));
	// Notes added afterwards go at the end, unquantised.
	pattern.Add(Note(kSemiquaver * 4 + 7, 100, 61, 90));
	CHECK(pattern.StartsWith(loaded.Text(), loaded.TextLength()));
	CHECK(IsNote(pattern.Note(2), kSemiquaver * 4 + 7, 100, 61, 90));
}

void TestAnEmptyPatternStaysEmpty() {
	CPattern pattern;
	pattern.Quantise(kSemiquaver, kLength);
	CHECK(pattern.NoteCount() == 0);
	CHECK(pattern.TextLength() == 0);
}

void TestNotesBeyondThePatternStayWhereTheyAre() {
	// Recorded in a longer time signature.
	CPattern pattern;
	pattern.Add(Note(kLength + 100, 1000, 60, 90));
	pattern.Quantise(kSemiquaver, kLength);
	CHECK(IsNote(pattern.Note(0), kLength + 100, 1000, 60, 90));
}

} // namespace

int main() {
	TestNotesMoveToTheNearestSemiquaver();
	TestANoteExactlyHalfwayMovesLater();
	TestANoteJustBeforeTheEndMovesToTheStart();
	TestANoteThatNowRunsPastTheEndIsCutOff();
	TestNotesOfTheSamePitchOnTheSameSemiquaverBecomeOne();
	TestTheTextFollowsTheNotes();
	TestAnEmptyPatternStaysEmpty();
	TestNotesBeyondThePatternStayWhereTheyAre();

	return ReportChecks("Pattern");
}
