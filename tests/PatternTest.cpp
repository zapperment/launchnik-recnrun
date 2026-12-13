// Tests of a pattern's notes, its text and its quantisation (CPattern,
// TQuantisation).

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

const char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

TQuantisation Grid(int iGrid, bool iTriplets = false, int iShuffle = 0) {
	TQuantisation quantisation;
	quantisation.fGrid = iGrid;
	quantisation.fTriplets = iTriplets;
	quantisation.fShuffle = iShuffle;
	return quantisation;
}

const TQuantisation kSixteenths = Grid(TQuantisation::kGrid16th);

void TestNotesArePlayedOnTheNearestSemiquaver() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.Add(Note(kSemiquaver * 5 - 1000, 2000, 62, 80));
	pattern.Add(Note(kSemiquaver * 7 + 1919, 500, 64, 70));
	pattern.SetQuantisation(kSixteenths);
	CHECK(pattern.PlayedCount() == 3);
	// Their lengths stay as they were.
	CHECK(IsNote(pattern.Played(0), 0, 1000, 60, 90));
	CHECK(IsNote(pattern.Played(1), kSemiquaver * 5, 2000, 62, 80));
	CHECK(IsNote(pattern.Played(2), kSemiquaver * 7, 500, 64, 70));
	// The notes as recorded stay as they are.
	CHECK(IsNote(pattern.Note(0), 100, 1000, 60, 90));
	CHECK(IsNote(pattern.Note(2), kSemiquaver * 7 + 1919, 500, 64, 70));
}

void TestTurningQuantisationOffPlaysTheNotesAsRecorded() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.Add(Note(150, 1000, 60, 80));
	pattern.SetQuantisation(kSixteenths);
	CHECK(pattern.PlayedCount() == 1);
	pattern.SetQuantisation(TQuantisation());
	CHECK(pattern.PlayedCount() == 2);
	CHECK(IsNote(pattern.Played(0), 100, 1000, 60, 90));
	CHECK(IsNote(pattern.Played(1), 150, 1000, 60, 80));
}

void TestANoteExactlyHalfwayIsPlayedLater() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver * 3 + kSemiquaver / 2, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	CHECK(IsNote(pattern.Played(0), kSemiquaver * 4, 1000, 60, 90));
}

void TestANoteJustBeforeTheEndIsPlayedAtTheStart() {
	CPattern pattern;
	pattern.Add(Note(kLength - 100, 3000, 60, 90));
	pattern.Add(Note(kLength - kSemiquaver / 2, 3000, 62, 90));
	pattern.SetQuantisation(kSixteenths);
	CHECK(IsNote(pattern.Played(0), 0, 3000, 60, 90));
	CHECK(IsNote(pattern.Played(1), 0, 3000, 62, 90));
}

void TestNotesMovedIntoAStretchAreFound() {
	CPattern pattern;
	TRecordedNote moved[CPattern::kMaxNotes];
	// Played a hair before the end, now on the first beat.
	pattern.Add(Note(kLength - 100, 3000, 60, 90));
	// Played on the stretch itself: heard as it was played.
	pattern.Add(Note(200, 1000, 62, 90));
	// Played before the stretch, now after it.
	pattern.Add(Note(kSemiquaver - 1000, 1000, 64, 90));
	// The same pitch moved onto the same place twice is one note.
	pattern.Add(Note(kLength - 50, 4000, 60, 100));
	// Unquantised, nothing moves.
	CHECK(pattern.MovedInto(0, 0, 300, moved) == 0);
	pattern.SetQuantisation(kSixteenths);
	CHECK(pattern.MovedInto(0, 0, 300, moved) == 1);
	CHECK(IsNote(moved[0], 0, 4000, 60, 100));
	CHECK(pattern.MovedInto(0, kSemiquaver, kSemiquaver + 1, moved) == 1);
	CHECK(IsNote(moved[0], kSemiquaver, 1000, 64, 90));
	CHECK(pattern.MovedInto(0, kSemiquaver * 2, kSemiquaver * 3, moved) == 0);
}

void TestOnlyNotesFromTheFirstGivenAreFoundMoved() {
	CPattern pattern;
	TRecordedNote moved[CPattern::kMaxNotes];
	pattern.Add(Note(kLength - 100, 3000, 60, 90));
	pattern.Add(Note(kLength - 200, 3000, 62, 90));
	pattern.SetQuantisation(kSixteenths);
	CHECK(pattern.MovedInto(1, 0, 300, moved) == 1);
	CHECK(IsNote(moved[0], 0, 3000, 62, 90));
	CHECK(pattern.MovedInto(2, 0, 300, moved) == 0);
}

void TestATakesNotesArePlayedAsPlayedUntilItEnds() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver - 100, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	CHECK(pattern.TakeFrom() == -1);
	pattern.BeginTake();
	CHECK(pattern.TakeFrom() == 1);
	pattern.Add(Note(kSemiquaver * 3 - 200, 1000, 62, 80));
	// The note from before the take is quantised, the take's is not.
	CHECK(pattern.PlayedCount() == 2);
	CHECK(IsNote(pattern.Played(0), kSemiquaver, 1000, 60, 90));
	CHECK(IsNote(pattern.Played(1), kSemiquaver * 3 - 200, 1000, 62, 80));
	// A new quantisation changes only what is not the take's.
	pattern.SetQuantisation(Grid(TQuantisation::kGrid8th));
	CHECK(IsNote(pattern.Played(0), 0, 1000, 60, 90));
	CHECK(IsNote(pattern.Played(1), kSemiquaver * 3 - 200, 1000, 62, 80));
	// The take ends: all are quantised.
	CHECK(pattern.EndTake() == 1);
	CHECK(pattern.TakeFrom() == -1);
	CHECK(IsNote(pattern.Played(1), kSemiquaver * 2, 1000, 62, 80));
	CHECK(pattern.EndTake() == -1);
	// The text knows nothing of takes.
	CPattern copy;
	copy.Load(pattern.Text(), pattern.TextLength());
	CHECK(SameText(copy, pattern));
}

void TestATakesNotesOfTheSamePitchAreNotMerged() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver - 100, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	pattern.BeginTake();
	pattern.Add(Note(kSemiquaver + 100, 1000, 60, 100));
	CHECK(pattern.PlayedCount() == 2);
	pattern.EndTake();
	CHECK(pattern.PlayedCount() == 1);
	CHECK(IsNote(pattern.Played(0), kSemiquaver, 1000, 60, 100));
}

void TestClearingOrLoadingDuringATakeStartsItAfresh() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver - 100, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	CPattern before;
	before.Load(pattern.Text(), pattern.TextLength());
	pattern.BeginTake();
	pattern.Add(Note(kSemiquaver * 3 - 200, 1000, 62, 80));
	// Undone: what it held before is quantised, the take starts again.
	pattern.Load(before.Text(), before.TextLength());
	CHECK(pattern.TakeFrom() == 1);
	CHECK(IsNote(pattern.Played(0), kSemiquaver, 1000, 60, 90));
	pattern.Clear();
	CHECK(pattern.TakeFrom() == 0);
	pattern.Add(Note(kSemiquaver * 3 - 200, 1000, 62, 80));
	CHECK(IsNote(pattern.Played(0), kSemiquaver * 3 - 200, 1000, 62, 80));
	CHECK(pattern.EndTake() == 0);
	// Loading without a take starts none.
	pattern.Load(before.Text(), before.TextLength());
	CHECK(pattern.TakeFrom() == -1);
}

void TestANoteThatNowRunsPastTheEndIsCutOff() {
	CPattern pattern;
	pattern.Add(Note(kLength - kSemiquaver - 1000, kSemiquaver + 900, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	CHECK(IsNote(pattern.Played(0), kLength - kSemiquaver, kSemiquaver, 60, 90));
}

void TestNotesOfTheSamePitchOnTheSameSemiquaverAreOne() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver * 2 - 300, 1000, 60, 50));
	pattern.Add(Note(kSemiquaver * 2 - 50, 400, 64, 70));
	pattern.Add(Note(kSemiquaver * 2 + 200, 3000, 60, 40));
	pattern.SetQuantisation(kSixteenths);
	// Added while quantised, too.
	pattern.Add(Note(kSemiquaver * 2 + 300, 500, 60, 100));
	// The higher velocity and the longer length; another pitch stays apart.
	CHECK(pattern.NoteCount() == 4);
	CHECK(pattern.PlayedCount() == 2);
	CHECK(IsNote(pattern.Played(0), kSemiquaver * 2, 3000, 60, 100));
	CHECK(IsNote(pattern.Played(1), kSemiquaver * 2, 400, 64, 70));
}

void TestNotesAddedAfterwardsArePlayedQuantised() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	const int keptLength = pattern.TextLength();
	pattern.Add(Note(kSemiquaver * 4 + 7, 100, 61, 90));
	CHECK(IsNote(pattern.Played(1), kSemiquaver * 4, 100, 61, 90));
	CHECK(IsNote(pattern.Note(1), kSemiquaver * 4 + 7, 100, 61, 90));
	// A note goes at the end of the text, so what was kept is its start.
	CPattern kept;
	kept.Load(pattern.Text(), keptLength);
	CHECK(pattern.StartsWith(kept.Text(), kept.TextLength()));
}

void TestTheTextCarriesTheQuantisation() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.SetQuantisation(Grid(TQuantisation::kGrid8th, true, 0));
	CHECK(pattern.Text()[0] == '4');
	CHECK(pattern.Text()[2] == kDigits[TQuantisation::kGrid8th + 6]);
	CHECK(pattern.Text()[3] == kDigits[0]);
	CPattern loaded;
	loaded.Load(pattern.Text(), pattern.TextLength());
	CHECK(loaded.Quantisation() == Grid(TQuantisation::kGrid8th, true, 0));
	CHECK(SameText(loaded, pattern));
	pattern.SetQuantisation(Grid(TQuantisation::kGridBar, false, 6));
	loaded.Load(pattern.Text(), pattern.TextLength());
	CHECK(loaded.Quantisation() == Grid(TQuantisation::kGridBar, false, 6));
	CHECK(loaded.Quantisation().fShuffle == 6);
	// Setting the same quantisation again changes nothing.
	CPattern again;
	again.Load(pattern.Text(), pattern.TextLength());
	again.SetQuantisation(Grid(TQuantisation::kGridBar, false, 6));
	CHECK(SameText(again, pattern));
}

void TestAnEmptyPatternKeepsItsQuantisationUntilCleared() {
	CPattern pattern;
	pattern.SetQuantisation(kSixteenths);
	CHECK(pattern.TextLength() == 0);
	pattern.Add(Note(100, 1000, 60, 90));
	CHECK(IsNote(pattern.Played(0), 0, 1000, 60, 90));
	pattern.Clear();
	CHECK(!pattern.Quantisation().IsOn());
}

void TestNotesBeyondThePatternStayWhereTheyAre() {
	// Recorded in a longer time signature.
	CPattern pattern;
	pattern.Add(Note(kLength + 100, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	CHECK(IsNote(pattern.Played(0), kLength + 100, 1000, 60, 90));
}

void TestShuffleDelaysEverySecondStep() {
	CPattern pattern;
	pattern.Add(Note(100, 100, 60, 90));
	pattern.Add(Note(kSemiquaver + 100, 100, 61, 90));
	pattern.Add(Note(kSemiquaver * 2 - 100, 100, 62, 90));
	// 75%: the second semiquaver of each pair half a semiquaver later.
	pattern.SetQuantisation(Grid(TQuantisation::kGrid16th, false, 6));
	CHECK(pattern.Played(0).fStart == 0);
	CHECK(pattern.Played(1).fStart == kSemiquaver + kSemiquaver / 2);
	CHECK(pattern.Played(2).fStart == kSemiquaver * 2);
	// 56%: 12% of a semiquaver.
	pattern.SetQuantisation(Grid(TQuantisation::kGrid16th, false, 2));
	CHECK(pattern.Played(1).fStart == kSemiquaver + 461);
	// Triplets play without shuffle: the second triplet semiquaver, 2560.
	pattern.Add(Note(2600, 100, 63, 90));
	pattern.SetQuantisation(Grid(TQuantisation::kGrid16th, true, 6));
	CHECK(pattern.Played(3).fStart == 2560);
}

void TestTripletsAndBarsFollowTheTimeSignature() {
	CPattern pattern;
	pattern.SetBars(1);
	pattern.Add(Note(1000, 100, 60, 90));
	pattern.Add(Note(30000, 100, 61, 90));
	pattern.SetQuantisation(Grid(TQuantisation::kGridQuarter, true));
	// A quarter-note triplet is 10240 ticks.
	CHECK(pattern.Played(0).fStart == 0);
	CHECK(pattern.Played(1).fStart == 30720);
	// A bar of 3/4 is 46080 ticks: 30000 is nearer to the next bar, which
	// is the end of the pattern, so it plays at its start.
	pattern.SetBarLength(46080);
	pattern.SetQuantisation(Grid(TQuantisation::kGridBar));
	CHECK(pattern.Length() == 46080);
	CHECK(pattern.Played(1).fStart == 0);
	pattern.SetQuantisation(Grid(TQuantisation::kGridHalf));
	CHECK(pattern.Played(1).fStart == 30720);
}

void TestTheMessageValueRoundTrips() {
	CHECK(TQuantisation().MessageValue() == 0);
	CHECK(!TQuantisation::FromMessageValue(0).IsOn());
	CHECK(!TQuantisation::FromMessageValue(85).IsOn());
	int count = 0;
	for (int grid = 1; grid < TQuantisation::kGridCount; ++grid) {
		for (int triplets = 0; triplets < 2; ++triplets) {
			for (int shuffle = 0; shuffle < TQuantisation::kShuffleCount; ++shuffle) {
				const TQuantisation quantisation = Grid(grid, triplets == 1, shuffle);
				const int value = quantisation.MessageValue();
				CHECK(value >= 1 && value <= TQuantisation::kMaxMessageValue);
				const TQuantisation back = TQuantisation::FromMessageValue(value);
				CHECK(back == quantisation && back.fShuffle == shuffle && back.fTriplets == (triplets == 1));
				++count;
			}
		}
	}
	CHECK(count == TQuantisation::kMaxMessageValue);
}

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
	CHECK(pattern.Text()[0] == '4');
	CHECK(pattern.Text()[1] == kDigits[2]);
	CHECK(pattern.TextLength() == CPattern::kHeaderLength + CPattern::kNoteTextLength);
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
	CHECK(pattern.Text()[0] == '4');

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
	CHECK(info.fFirstNoteAt == CPattern::kHeaderLength);
	TRecordedNote note;
	CHECK(CPattern::ReadNote(pattern.Text() + info.fFirstNoteAt, info, note));
	CHECK(IsNote(note, 7, 8, 9, 10));
	CHECK(!CPattern::ReadInfo("", 0, info));
	CHECK(!CPattern::ReadInfo("4A", 2, info));
	// A version "2" text has no quantisation.
	CHECK(CPattern::ReadInfo("2E", 2, info));
	CHECK(info.fFirstNoteAt == 2 && !info.fQuantisation.IsOn());
	// A quantisation that is not one is not read.
	CHECK(!CPattern::ReadInfo("3EAH", 4, info));
	CHECK(!CPattern::ReadInfo("3ENA", 4, info));
	CHECK(!CPattern::ReadInfo("3EA", 3, info));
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

void TestBakingKeepsTheNotesWhereTheyArePlayed() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.Add(Note(kSemiquaver + 100, 1000, 61, 90));
	pattern.Add(Note(kSemiquaver * 2 - 100, 500, 62, 70));
	pattern.Add(Note(kSemiquaver * 2 + 200, 900, 62, 100));
	// Nothing to bake without a quantisation.
	CHECK(!pattern.CanBake());
	CHECK(!pattern.Bake());
	CHECK(pattern.BakedCount() == 0);
	// 75%: the second semiquaver half a semiquaver later.
	const TQuantisation shuffled = Grid(TQuantisation::kGrid16th, false, 6);
	pattern.SetQuantisation(shuffled);
	CHECK(pattern.Bake());
	// The two of the same pitch on the same semiquaver are one.
	CHECK(pattern.NoteCount() == 3);
	CHECK(pattern.BakedCount() == 3);
	CHECK(IsNote(pattern.Note(0), 0, 1000, 60, 90));
	CHECK(IsNote(pattern.Note(1), kSemiquaver + kSemiquaver / 2, 1000, 61, 90));
	CHECK(IsNote(pattern.Note(2), kSemiquaver * 2, 900, 62, 100));
	// What is heard does not change, and the quantisation stays.
	CHECK(pattern.PlayedCount() == 3);
	CHECK(IsNote(pattern.Played(1), kSemiquaver + kSemiquaver / 2, 1000, 61, 90));
	CHECK(pattern.Quantisation() == shuffled);
	// Baked again, nothing is left to bake.
	CHECK(!pattern.CanBake());
	CHECK(!pattern.Bake());
}

void TestBakedNotesStayWhereTheyAreWhateverTheQuantisation() {
	CPattern pattern;
	pattern.Add(Note(kSemiquaver + 100, 1000, 61, 90));
	pattern.SetQuantisation(Grid(TQuantisation::kGrid16th, false, 6));
	pattern.Bake();
	// Quantised again, a 75% shuffle would move it on by another step.
	pattern.SetQuantisation(Grid(TQuantisation::kGrid16th, false, 6));
	pattern.SetQuantisation(Grid(TQuantisation::kGrid8th));
	CHECK(pattern.Played(0).fStart == kSemiquaver + kSemiquaver / 2);
	pattern.SetQuantisation(TQuantisation());
	CHECK(pattern.Played(0).fStart == kSemiquaver + kSemiquaver / 2);
	// A note recorded afterwards follows the quantisation.
	pattern.SetQuantisation(Grid(TQuantisation::kGrid8th));
	pattern.Add(Note(kSemiquaver * 5 + 100, 1000, 42, 90));
	CHECK(pattern.PlayedCount() == 2);
	CHECK(pattern.Played(1).fStart == kSemiquaver * 6);
	CHECK(pattern.Played(0).fStart == kSemiquaver + kSemiquaver / 2);
	// One of the same pitch that lands on a baked note is taken into it, and
	// baking it leaves the baked note alone otherwise.
	pattern.Add(Note(kSemiquaver + 300, 2000, 61, 120));
	pattern.SetQuantisation(Grid(TQuantisation::kGrid16th, false, 6));
	CHECK(pattern.PlayedCount() == 2);
	CHECK(IsNote(pattern.Played(0), kSemiquaver + kSemiquaver / 2, 2000, 61, 120));
	CHECK(pattern.Bake());
	CHECK(pattern.NoteCount() == 2);
	CHECK(pattern.BakedCount() == 2);
	CHECK(IsNote(pattern.Note(0), kSemiquaver + kSemiquaver / 2, 2000, 61, 120));
	CHECK(IsNote(pattern.Note(1), kSemiquaver * 5 + kSemiquaver / 2, 1000, 42, 90));
}

void TestBakingDuringATakeLeavesTheTakesNotes() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	pattern.BeginTake();
	pattern.Add(Note(kSemiquaver * 3 + 100, 1000, 64, 90));
	CHECK(pattern.Bake());
	CHECK(pattern.BakedCount() == 1);
	CHECK(pattern.TakeFrom() == 1);
	CHECK(IsNote(pattern.Note(0), 0, 1000, 60, 90));
	CHECK(IsNote(pattern.Note(1), kSemiquaver * 3 + 100, 1000, 64, 90));
	CHECK(pattern.Played(1).fStart == kSemiquaver * 3 + 100);
	// Only the take's notes are left, which cannot be baked yet.
	CHECK(!pattern.CanBake());
	// Once the take ends, they are quantised, and can be baked.
	pattern.EndTake();
	CHECK(pattern.Played(1).fStart == kSemiquaver * 3);
	CHECK(pattern.Bake());
	CHECK(pattern.BakedCount() == 2);
	CHECK(IsNote(pattern.Note(1), kSemiquaver * 3, 1000, 64, 90));
}

void TestBakedNotesAreKeptInTheText() {
	CPattern pattern;
	pattern.Add(Note(100, 1000, 60, 90));
	pattern.SetQuantisation(kSixteenths);
	pattern.Bake();
	pattern.Add(Note(kSemiquaver * 3 + 100, 1000, 64, 90));
	CHECK(pattern.Text()[4] == kDigits[0]);
	CHECK(pattern.Text()[5] == kDigits[1]);
	CPattern::TTextInfo info;
	CHECK(CPattern::ReadInfo(pattern.Text(), pattern.TextLength(), info));
	CHECK(info.fBaked == 1);
	CPattern loaded;
	loaded.Load(pattern.Text(), pattern.TextLength());
	CHECK(SameText(loaded, pattern));
	CHECK(loaded.BakedCount() == 1);
	loaded.SetQuantisation(Grid(TQuantisation::kGridHalf));
	CHECK(loaded.Played(0).fStart == 0);
	CHECK(loaded.Played(1).fStart == 0);
	// Clearing forgets them.
	loaded.Clear();
	CHECK(loaded.BakedCount() == 0);
	// A version "3" text has none baked.
	CHECK(CPattern::ReadInfo("3EAA", 4, info));
	CHECK(info.fBaked == 0 && info.fFirstNoteAt == 4);
	CHECK(!CPattern::ReadInfo("4EAA", 4, info));
	CHECK(!CPattern::ReadInfo("4EAA!A", 6, info));
	// More baked than there are notes counts as all of them.
	char text[64];
	for (int i = 0; i < pattern.TextLength(); ++i) {
		text[i] = pattern.Text()[i];
	}
	text[5] = kDigits[9];
	loaded.Load(text, pattern.TextLength());
	CHECK(loaded.BakedCount() == 2);
	CHECK(loaded.Text()[5] == kDigits[2]);
}

} // namespace

int main() {
	TestNotesArePlayedOnTheNearestSemiquaver();
	TestTurningQuantisationOffPlaysTheNotesAsRecorded();
	TestANoteExactlyHalfwayIsPlayedLater();
	TestANoteJustBeforeTheEndIsPlayedAtTheStart();
	TestNotesMovedIntoAStretchAreFound();
	TestOnlyNotesFromTheFirstGivenAreFoundMoved();
	TestATakesNotesArePlayedAsPlayedUntilItEnds();
	TestATakesNotesOfTheSamePitchAreNotMerged();
	TestClearingOrLoadingDuringATakeStartsItAfresh();
	TestANoteThatNowRunsPastTheEndIsCutOff();
	TestNotesOfTheSamePitchOnTheSameSemiquaverAreOne();
	TestNotesAddedAfterwardsArePlayedQuantised();
	TestTheTextCarriesTheQuantisation();
	TestAnEmptyPatternKeepsItsQuantisationUntilCleared();
	TestNotesBeyondThePatternStayWhereTheyAre();
	TestShuffleDelaysEverySecondStep();
	TestTripletsAndBarsFollowTheTimeSignature();
	TestTheMessageValueRoundTrips();
	TestANewPatternIsFourBarsLong();
	TestTheTextCarriesTheLength();
	TestAPatternWithoutNotesHasNoText();
	TestSettingTheLengthRewritesTheText();
	TestAnOldTextIsFourBarsLong();
	TestSixteenBarsOfSixteenTwoFit();
	TestATextIsReadWithoutAPattern();
	TestATextOfAnUnknownLengthGivesAnEmptyPattern();
	TestBakingKeepsTheNotesWhereTheyArePlayed();
	TestBakedNotesStayWhereTheyAreWhateverTheQuantisation();
	TestBakingDuringATakeLeavesTheTakesNotes();
	TestBakedNotesAreKeptInTheText();

	return ReportChecks("Pattern");
}
