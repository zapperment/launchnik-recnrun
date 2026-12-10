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

const char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

// A note as version "1" kept it: 22 bits each for start and length.
void AppendOldNote(char* ioText, int& ioLength, TJBox_Int32 iStart, TJBox_Int32 iLength, int iNoteNumber, int iVelocity) {
	const unsigned long long bits = (static_cast<unsigned long long>(iStart) << 36) | (static_cast<unsigned long long>(iLength) << 14) |
		(static_cast<unsigned long long>(iNoteNumber) << 7) | static_cast<unsigned long long>(iVelocity);
	for (int i = 0; i < 10; ++i) {
		ioText[ioLength++] = kDigits[(bits >> (54 - 6 * i)) & 63];
	}
	ioText[ioLength] = 0;
}

void TestANewPatternIsFourBarsLong() {
	CPattern pattern;
	CHECK(pattern.Bars() == 4);
}

void TestTheTextCarriesTheLength() {
	CPattern pattern;
	pattern.SetBars(2);
	pattern.Add(Note(100, 1000, 60, 90));
	CHECK(pattern.Text()[0] == '2');
	CHECK(pattern.Text()[1] == kDigits[2]);
	CHECK(pattern.TextLength() == 2 + CPattern::kNoteTextLength);
	CPattern loaded;
	loaded.Load(pattern.Text(), pattern.TextLength());
	CHECK(loaded.Bars() == 2);
	CHECK(loaded.NoteCount() == 1);
	CHECK(IsNote(loaded.Note(0), 100, 1000, 60, 90));
	CHECK(SameText(loaded, pattern));
}

void TestAPatternWithoutNotesHasNoText() {
	// Its length does not count until something is recorded into it.
	CPattern pattern;
	pattern.SetBars(8);
	CHECK(pattern.TextLength() == 0);
	CHECK(pattern.Bars() == 8);
}

void TestSettingTheLengthRewritesTheText() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.SetBars(16);
	CHECK(pattern.Text()[1] == kDigits[16]);
	CPattern loaded;
	loaded.Load(pattern.Text(), pattern.TextLength());
	CHECK(loaded.Bars() == 16);
	CHECK(IsNote(loaded.Note(0), 100, 1000, 60, 90));
}

void TestAnOldTextIsFourBarsLong() {
	char text[64] = "1";
	int length = 1;
	AppendOldNote(text, length, 100, 1000, 60, 90);
	AppendOldNote(text, length, (1 << 22) - 1, 2000, 61, 127);
	CPattern pattern;
	pattern.SetBars(8);
	pattern.Load(text, length);
	CHECK(pattern.Bars() == 4);
	CHECK(pattern.NoteCount() == 2);
	CHECK(IsNote(pattern.Note(0), 100, 1000, 60, 90));
	CHECK(IsNote(pattern.Note(1), (1 << 22) - 1, 2000, 61, 127));
	// Kept again, it is of the new version.
	CHECK(pattern.Text()[0] == '2');

	CPattern::TTextInfo info;
	CHECK(CPattern::ReadInfo(text, length, info));
	CHECK(info.fBars == 4);
	TRecordedNote note;
	CHECK(CPattern::ReadNote(text + info.fFirstNoteAt, info, note));
	CHECK(IsNote(note, 100, 1000, 60, 90));
}

void TestSixteenBarsOfSixteenTwoFit() {
	const TJBox_Int32 bars = 16 * 16 * 2 * 15360;
	CPattern pattern;
	pattern.SetBars(16);
	CHECK(pattern.Add(Note(bars - 60000, 59999, 60, 90)));
	CHECK(bars - 1 <= CPattern::kMaxPosition);
	CPattern loaded;
	loaded.Load(pattern.Text(), pattern.TextLength());
	CHECK(IsNote(loaded.Note(0), bars - 60000, 59999, 60, 90));
}

void TestATextIsReadWithoutAPattern() {
	CPattern pattern;
	pattern.SetBars(1);
	pattern.Add(Note(7, 8, 9, 10));
	CPattern::TTextInfo info;
	CHECK(CPattern::ReadInfo(pattern.Text(), pattern.TextLength(), info));
	CHECK(info.fBars == 1);
	CHECK(info.fFirstNoteAt == 2);
	TRecordedNote note;
	CHECK(CPattern::ReadNote(pattern.Text() + info.fFirstNoteAt, info, note));
	CHECK(IsNote(note, 7, 8, 9, 10));
	CHECK(!CPattern::ReadInfo("", 0, info));
	CHECK(!CPattern::ReadInfo("3A", 2, info));
	// A length that is not one of the five is not read.
	CHECK(!CPattern::ReadInfo("2D", 2, info));
	CHECK(!CPattern::ReadInfo("2", 1, info));
}

void TestATextOfAnUnknownLengthGivesAnEmptyPattern() {
	CPattern pattern;
	pattern.Add(Note(7, 8, 9, 10));
	char text[64];
	for (int i = 0; i < pattern.TextLength(); ++i) {
		text[i] = pattern.Text()[i];
	}
	text[1] = kDigits[3];
	pattern.Load(text, pattern.TextLength());
	CHECK(pattern.NoteCount() == 0);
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
	TestANewPatternIsFourBarsLong();
	TestTheTextCarriesTheLength();
	TestAPatternWithoutNotesHasNoText();
	TestSettingTheLengthRewritesTheText();
	TestAnOldTextIsFourBarsLong();
	TestSixteenBarsOfSixteenTwoFit();
	TestATextIsReadWithoutAPattern();
	TestATextOfAnUnknownLengthGivesAnEmptyPattern();

	return ReportChecks("Pattern");
}
