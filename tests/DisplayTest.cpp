// Tests of what the display shows of a pattern (see CDisplay).

#include <cmath>
#include <cstring>

#include "../Controllers.h"
#include "../Display.h"
#include "../Pattern.h"
#include "Check.h"

namespace {

// Four bars of 4/4 at 15360 PPQ.
const int kLength = 16 * 15360;

// The content of the display, 2689 x 1383 pixels, with the data starting
// 300 pixels in.
const CDisplay::TArea kArea = { 0.0f, 0.0f, 2689.0f, 1383.0f, 300.0f };

bool Near(float iA, float iB) {
	return std::fabs(iA - iB) < 0.01f;
}

struct TRect {
	float fLeft, fTop, fRight, fBottom;
};

class CRecorder : public CDisplay::IPainter {
public:
	void FillRect(float iLeft, float iTop, float iRight, float iBottom) override {
		if (fRectCount < kMaxRects) {
			fRects[fRectCount++] = { iLeft, iTop, iRight, iBottom };
		}
	}
	void Label(const char* iText, float iLeft, float iTop) override {
		if (fLabelCount < kMaxLabels) {
			fLabels[fLabelCount] = iText;
			fLabelTops[fLabelCount] = iTop;
			fLabelLefts[fLabelCount] = iLeft;
			++fLabelCount;
		}
	}
	bool HasRect(float iLeft, float iTop, float iRight, float iBottom) const {
		for (int i = 0; i < fRectCount; ++i) {
			if (Near(fRects[i].fLeft, iLeft) && Near(fRects[i].fTop, iTop) && Near(fRects[i].fRight, iRight) && Near(fRects[i].fBottom, iBottom)) {
				return true;
			}
		}
		return false;
	}

	static const int kMaxRects = 4096;
	static const int kMaxLabels = 32;
	TRect fRects[kMaxRects];
	int fRectCount = 0;
	const char* fLabels[kMaxLabels];
	float fLabelTops[kMaxLabels];
	float fLabelLefts[kMaxLabels];
	int fLabelCount = 0;
};

TRecordedNote Note(int iStart, int iLength, int iNoteNumber, int iVelocity) {
	TRecordedNote note;
	note.fStart = iStart;
	note.fLength = iLength;
	note.fNoteNumber = static_cast<TJBox_UInt8>(iNoteNumber);
	note.fVelocity = static_cast<TJBox_UInt8>(iVelocity);
	return note;
}

void TestOnlyNotesFillTheContent() {
	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kNotesLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	CHECK(Near(lanes[CDisplay::kNotesLane].fTop, 0.0f));
	CHECK(Near(lanes[CDisplay::kNotesLane].fBottom, 1383.0f));
}

void TestTheNotesLaneIsFourTimesAsTallWhenThereIsRoom() {
	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kNotesLane] = true;
	shown[CDisplay::kVelocityLane] = true;
	shown[CDisplay::kModWheelLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	// Two dividers of 3 + 2 x 10; 1337 left for 4 + 1 + 1 lane heights.
	const float other = 1337.0f / 6.0f;
	CHECK(Near(lanes[CDisplay::kNotesLane].fBottom - lanes[CDisplay::kNotesLane].fTop, 4.0f * other));
	CHECK(Near(lanes[CDisplay::kVelocityLane].fTop, 4.0f * other + 23.0f));
	CHECK(Near(lanes[CDisplay::kVelocityLane].fBottom - lanes[CDisplay::kVelocityLane].fTop, other));
	CHECK(Near(lanes[CDisplay::kModWheelLane].fBottom, 1383.0f));
	CHECK(Near(lanes[CDisplay::kAftertouchLane].fTop, 0.0f) && Near(lanes[CDisplay::kAftertouchLane].fBottom, 0.0f));
}

void TestWithAllLanesTheOthersKeepTheirMinimumHeight() {
	bool shown[CDisplay::kLaneCount];
	for (int lane = 0; lane < CDisplay::kLaneCount; ++lane) {
		shown[lane] = true;
	}
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	// 1383 - 23 x 23 = 854; 23 lanes of 35 leave 49 for the notes.
	CHECK(Near(lanes[CDisplay::kNotesLane].fBottom - lanes[CDisplay::kNotesLane].fTop, 49.0f));
	for (int lane = 1; lane < CDisplay::kLaneCount; ++lane) {
		CHECK(Near(lanes[lane].fBottom - lanes[lane].fTop, 35.0f));
	}
	CHECK(Near(lanes[CDisplay::kLaneCount - 1].fBottom, 1383.0f));
}

void TestWithoutNotesTheLanesShareTheHeight() {
	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kSustainLane] = true;
	shown[CDisplay::kPitchBendLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	CHECK(Near(lanes[CDisplay::kSustainLane].fBottom - lanes[CDisplay::kSustainLane].fTop, 680.0f));
	CHECK(Near(lanes[CDisplay::kPitchBendLane].fTop, 703.0f));
}

void TestNoteRowsAreAtMostTwentyPixelsAndCentred() {
	const CDisplay::TRows one = CDisplay::NoteRows(60, 60, 100.0f, 400.0f);
	CHECK(Near(one.fRowHeight, 20.0f));
	CHECK(Near(one.fTop, 240.0f));
	const CDisplay::TRows three = CDisplay::NoteRows(60, 62, 100.0f, 400.0f);
	CHECK(Near(three.fRowHeight, 20.0f));
	CHECK(Near(three.fTop, 220.0f));
	const CDisplay::TRows wide = CDisplay::NoteRows(30, 89, 100.0f, 400.0f);
	CHECK(Near(wide.fRowHeight, 5.0f));
	CHECK(Near(wide.fTop, 100.0f));
}

void TestAnEmptyPatternPaintsNothing() {
	CRecorder recorder;
	CDisplay::Paint("", 0, "", 0, kLength, kArea, recorder);
	CHECK(recorder.fRectCount == 0);
	CHECK(recorder.fLabelCount == 0);
}

void TestNotesPaintAPianoRollAndVelocityBars() {
	CPattern pattern;
	pattern.Add(Note(0, kLength / 4, 60, 127));
	pattern.Add(Note(kLength / 2, kLength, 62, 64));
	CRecorder recorder;
	CDisplay::Paint(pattern.Text(), pattern.TextLength(), "", 0, kLength, kArea, recorder);
	CHECK(recorder.fLabelCount == 2);
	CHECK(std::strcmp(recorder.fLabels[0], "NOTES") == 0);
	CHECK(std::strcmp(recorder.fLabels[1], "VELOCITY") == 0);
	CHECK(Near(recorder.fLabelTops[0], 0.0f));
	CHECK(Near(recorder.fLabelLefts[0], 0.0f));

	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kNotesLane] = true;
	shown[CDisplay::kVelocityLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	const CDisplay::TRows rows = CDisplay::NoteRows(60, 62, lanes[0].fTop, lanes[0].fBottom);
	// The divider between the lanes.
	CHECK(recorder.HasRect(0.0f, lanes[1].fTop - 13.0f, 2689.0f, lanes[1].fTop - 10.0f));
	// Note 60 is the bottom row, a quarter of the width; note 62, which
	// runs past the end, is cut off there.
	CHECK(recorder.HasRect(300.0f, rows.fTop + 40.0f, 300.0f + 2389.0f / 4.0f, rows.fTop + 60.0f));
	CHECK(recorder.HasRect(300.0f + 2389.0f / 2.0f, rows.fTop, 2689.0f, rows.fTop + 20.0f));
	const float velocityHeight = lanes[1].fBottom - lanes[1].fTop;
	CHECK(recorder.HasRect(300.0f, lanes[1].fTop, 305.0f, lanes[1].fBottom));
	CHECK(recorder.HasRect(300.0f + 2389.0f / 2.0f, lanes[1].fBottom - velocityHeight * 64.0f / 127.0f, 305.0f + 2389.0f / 2.0f, lanes[1].fBottom));
}

void TestNotesArePaintedWhereTheirQuantisationPlaysThem() {
	CPattern pattern;
	pattern.Add(Note(kLength / 2 + 100, kLength / 4, 60, 127));
	TQuantisation quarters;
	quarters.fGrid = TQuantisation::kGridQuarter;
	pattern.SetQuantisation(quarters);
	CRecorder recorder;
	CDisplay::Paint(pattern.Text(), pattern.TextLength(), "", 0, kLength, kArea, recorder);
	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kNotesLane] = true;
	shown[CDisplay::kVelocityLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	CHECK(recorder.HasRect(300.0f + 2389.0f / 2.0f, lanes[1].fTop, 305.0f + 2389.0f / 2.0f, lanes[1].fBottom));
}

void TestATakesNotesArePaintedWhereTheyWerePlayed() {
	CPattern pattern;
	pattern.Add(Note(kLength / 2 + 100, kLength / 4, 60, 127));
	TQuantisation quarters;
	quarters.fGrid = TQuantisation::kGridQuarter;
	pattern.SetQuantisation(quarters);
	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kNotesLane] = true;
	shown[CDisplay::kVelocityLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	// The take begins with the first note: not where its quantisation puts it.
	CRecorder take;
	CDisplay::Paint(pattern.Text(), pattern.TextLength(), "", 0, kLength, kArea, take, 0);
	CHECK(take.fRectCount > 0);
	CHECK(!take.HasRect(300.0f + 2389.0f / 2.0f, lanes[1].fTop, 305.0f + 2389.0f / 2.0f, lanes[1].fBottom));
	// A take beginning after it leaves it quantised.
	CRecorder after;
	CDisplay::Paint(pattern.Text(), pattern.TextLength(), "", 0, kLength, kArea, after, 1);
	CHECK(after.HasRect(300.0f + 2389.0f / 2.0f, lanes[1].fTop, 305.0f + 2389.0f / 2.0f, lanes[1].fBottom));
}

void TestBakedNotesArePaintedWhereTheyAre() {
	CPattern pattern;
	pattern.Add(Note(kLength / 4 + 100, kLength / 8, 60, 127));
	TQuantisation quarters;
	quarters.fGrid = TQuantisation::kGridQuarter;
	pattern.SetQuantisation(quarters);
	pattern.Bake();
	// Bars with a 75% shuffle would move it on by half a bar.
	TQuantisation bars;
	bars.fGrid = TQuantisation::kGridBar;
	bars.fShuffle = 6;
	pattern.SetQuantisation(bars);
	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kNotesLane] = true;
	shown[CDisplay::kVelocityLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	CRecorder recorder;
	CDisplay::Paint(pattern.Text(), pattern.TextLength(), "", 0, kLength, kArea, recorder);
	CHECK(recorder.HasRect(300.0f + 2389.0f / 4.0f, lanes[1].fTop, 305.0f + 2389.0f / 4.0f, lanes[1].fBottom));
	CHECK(!recorder.HasRect(300.0f + 2389.0f * 3.0f / 8.0f, lanes[1].fTop, 305.0f + 2389.0f * 3.0f / 8.0f, lanes[1].fBottom));
}

void TestNotesBeyondThePatternAreLeftOut() {
	CPattern pattern;
	pattern.Add(Note(kLength, 100, 60, 100));
	CRecorder recorder;
	CDisplay::Paint(pattern.Text(), pattern.TextLength(), "", 0, kLength, kArea, recorder);
	CHECK(recorder.fRectCount == 0);
	CHECK(recorder.fLabelCount == 0);
}

void TestControllersPaintGraphsAndBlocks() {
	CControllers controllers;
	// Mod wheel at 127 in step 0 and 0 in step 1, nothing after; pitch bend
	// at rest in step 0 and fully down in step 2; switch 1 on in step 3.
	controllers.SetStep(0, CControllers::kModWheel, 0, 127);
	controllers.SetStep(0, CControllers::kModWheel, 1, 0);
	controllers.SetStep(0, CControllers::kPitchBend, 0, CControllers::kPitchBendRest);
	controllers.SetStep(0, CControllers::kPitchBend, 2, 0);
	controllers.SetStep(0, CControllers::kFirstSwitch, 3, 127);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(0, text);
	CRecorder recorder;
	CDisplay::Paint("", 0, text, length, kLength, kArea, recorder);
	CHECK(recorder.fLabelCount == 3);
	CHECK(std::strcmp(recorder.fLabels[0], "PITCH BEND") == 0);
	CHECK(std::strcmp(recorder.fLabels[1], "MOD WHEEL") == 0);
	CHECK(std::strcmp(recorder.fLabels[2], "SWITCH 1") == 0);

	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kPitchBendLane] = true;
	shown[CDisplay::kModWheelLane] = true;
	shown[CDisplay::kFirstSwitchLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	const float step = 2389.0f / 128.0f;
	const CDisplay::TLane& bend = lanes[CDisplay::kPitchBendLane];
	const float middle = (bend.fTop + bend.fBottom) / 2.0f;
	// Pitch bend rests in steps 0 and 1 and is fully down from step 2 to the
	// end, as nothing moves it again.
	CHECK(recorder.HasRect(300.0f + 2.0f * step, middle, 2689.0f, bend.fBottom));
	// The mod wheel is at 127 in step 0 and at 0 from step 1 on.
	const CDisplay::TLane& wheel = lanes[CDisplay::kModWheelLane];
	CHECK(recorder.HasRect(300.0f, wheel.fTop, 300.0f + step, wheel.fBottom));
	// Switch 1 is on from step 3 on, and since nothing turns it off, all the
	// way round the pattern.
	const CDisplay::TLane& switch1 = lanes[CDisplay::kFirstSwitchLane];
	CHECK(recorder.HasRect(300.0f, switch1.fTop, 2689.0f, switch1.fBottom));
	// Two dividers, a bend bar, a wheel bar, a switch block: rest, 0 and off
	// draw nothing.
	CHECK(recorder.fRectCount == 5);
}

void TestASwitchStaysOnUntilItGoesOff() {
	CControllers controllers;
	// The foot switch goes on in step 10 and off in step 20; switch 2 goes
	// off in step 5 and on in step 100, so it is on round the end of the
	// pattern until step 5.
	controllers.SetStep(0, CControllers::kFootSwitch, 10, 127);
	controllers.SetStep(0, CControllers::kFootSwitch, 20, 0);
	controllers.SetStep(0, CControllers::kFirstSwitch + 1, 5, 0);
	controllers.SetStep(0, CControllers::kFirstSwitch + 1, 100, 127);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(0, text);
	CRecorder recorder;
	CDisplay::Paint("", 0, text, length, kLength, kArea, recorder);

	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kFootSwitchLane] = true;
	shown[CDisplay::kFirstSwitchLane + 1] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	const float step = 2389.0f / 128.0f;
	const CDisplay::TLane& foot = lanes[CDisplay::kFootSwitchLane];
	CHECK(recorder.HasRect(300.0f + 10.0f * step, foot.fTop, 300.0f + 20.0f * step, foot.fBottom));
	const CDisplay::TLane& switch2 = lanes[CDisplay::kFirstSwitchLane + 1];
	CHECK(recorder.HasRect(300.0f, switch2.fTop, 300.0f + 5.0f * step, switch2.fBottom));
	CHECK(recorder.HasRect(300.0f + 100.0f * step, switch2.fTop, 2689.0f, switch2.fBottom));
	// One divider and the three blocks.
	CHECK(recorder.fRectCount == 4);
}

void TestAControllerKeepsItsValueRoundTheEnd() {
	CControllers controllers;
	// Expression goes to 64 in step 10 and to 127 in step 100: it is 127
	// from step 100 round the end to step 10.
	controllers.SetStep(0, CControllers::kExpression, 10, 64);
	controllers.SetStep(0, CControllers::kExpression, 100, 127);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(0, text);
	CRecorder recorder;
	CDisplay::Paint("", 0, text, length, kLength, kArea, recorder);
	const float step = 2389.0f / 128.0f;
	CHECK(recorder.HasRect(300.0f, 0.0f, 300.0f + 10.0f * step, 1383.0f));
	CHECK(recorder.HasRect(300.0f + 10.0f * step, 1383.0f - 1383.0f * 64.0f / 127.0f, 300.0f + 100.0f * step, 1383.0f));
	CHECK(recorder.HasRect(300.0f + 100.0f * step, 0.0f, 2689.0f, 1383.0f));
	CHECK(recorder.fRectCount == 3);
}

void TestSustainIsPaintedInItsFinerSteps() {
	CControllers controllers;
	controllers.SetStep(0, CControllers::kSustain, 5, 127);
	controllers.SetStep(0, CControllers::kSustain, 6, 0);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(0, text);
	CRecorder recorder;
	CDisplay::Paint("", 0, text, length, kLength, kArea, recorder);
	const float step = 2389.0f / 512.0f;
	CHECK(recorder.fLabelCount == 1);
	CHECK(recorder.fRectCount == 1);
	CHECK(recorder.HasRect(300.0f + 5.0f * step, 0.0f, 300.0f + 6.0f * step, 1383.0f));
}

void TestEveryLaneHasALabelAndController() {
	CHECK(CDisplay::Controller(CDisplay::kNotesLane) == -1);
	CHECK(CDisplay::Controller(CDisplay::kVelocityLane) == -1);
	CHECK(CDisplay::Controller(CDisplay::kAftertouchLane) == CControllers::kAftertouch);
	CHECK(CDisplay::Controller(CDisplay::kFirstControlLane + 7) == CControllers::kFirstControl + 7);
	CHECK(CDisplay::Controller(CDisplay::kFirstSwitchLane) == CControllers::kFirstSwitch);
	CHECK(std::strcmp(CDisplay::Label(CDisplay::kFootSwitchLane), "FOOT SWITCH") == 0);
	CHECK(std::strcmp(CDisplay::Label(CDisplay::kLaneCount - 1), "SWITCH 8") == 0);
}

void TestASixteenBarPatternIsPaintedInItsOwnSteps() {
	CControllers controllers;
	controllers.SetBars(0, 16);
	// The mod wheel at 127 in step 500 of 512 only, and 0 in 501.
	controllers.SetStep(0, CControllers::kModWheel, 500, 127);
	controllers.SetStep(0, CControllers::kModWheel, 501, 0);
	char text[CControllers::kMaxTextLength + 1];
	const int length = controllers.Encode(0, text);
	CRecorder recorder;
	CDisplay::Paint("", 0, text, length, 16 * 4 * 15360, kArea, recorder);

	bool shown[CDisplay::kLaneCount] = {};
	shown[CDisplay::kModWheelLane] = true;
	CDisplay::TLane lanes[CDisplay::kLaneCount];
	CDisplay::Arrange(shown, 0.0f, 1383.0f, lanes);
	const float step = 2389.0f / 512.0f;
	const CDisplay::TLane& wheel = lanes[CDisplay::kModWheelLane];
	CHECK(recorder.HasRect(300.0f + 500.0f * step, wheel.fTop, 300.0f + 501.0f * step, wheel.fBottom));
}

void TestTheNotesOfAOneBarPatternSpanTheDisplay() {
	CPattern pattern;
	pattern.SetBars(1);
	pattern.Add(Note(0, 2 * 15360, 60, 127));
	CRecorder recorder;
	CDisplay::Paint(pattern.Text(), pattern.TextLength(), "", 0, 4 * 15360, kArea, recorder);
	// Half the bar.
	bool found = false;
	for (int i = 0; i < recorder.fRectCount; ++i) {
		found = found || (Near(recorder.fRects[i].fLeft, 300.0f) && Near(recorder.fRects[i].fRight, 300.0f + 2389.0f / 2.0f));
	}
	CHECK(found);
}

} // namespace

int main() {
	TestOnlyNotesFillTheContent();
	TestTheNotesLaneIsFourTimesAsTallWhenThereIsRoom();
	TestWithAllLanesTheOthersKeepTheirMinimumHeight();
	TestWithoutNotesTheLanesShareTheHeight();
	TestNoteRowsAreAtMostTwentyPixelsAndCentred();
	TestAnEmptyPatternPaintsNothing();
	TestNotesPaintAPianoRollAndVelocityBars();
	TestNotesArePaintedWhereTheirQuantisationPlaysThem();
	TestATakesNotesArePaintedWhereTheyWerePlayed();
	TestBakedNotesArePaintedWhereTheyAre();
	TestNotesBeyondThePatternAreLeftOut();
	TestControllersPaintGraphsAndBlocks();
	TestASwitchStaysOnUntilItGoesOff();
	TestAControllerKeepsItsValueRoundTheEnd();
	TestSustainIsPaintedInItsFinerSteps();
	TestEveryLaneHasALabelAndController();
	TestASixteenBarPatternIsPaintedInItsOwnSteps();
	TestTheNotesOfAOneBarPatternSpanTheDisplay();
	return ReportChecks("Display");
}
