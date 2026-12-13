#include "Display.h"

#include "Controllers.h"
#include "Pattern.h"

const float CDisplay::kLineThickness = 3.0f;
const float CDisplay::kLineMargin = 10.0f;
const float CDisplay::kMinLaneHeight = 35.0f;
const float CDisplay::kMaxNoteRowHeight = 20.0f;
const float CDisplay::kVelocityBarWidth = 5.0f;

namespace {

const char* const kLabels[CDisplay::kLaneCount] = {
	"NOTES", "VELOCITY", "CHANNEL AT", "SUSTAIN", "PITCH BEND", "MOD WHEEL", "EXPRESSION", "FOOT SWITCH",
	"CONTROL 1", "CONTROL 2", "CONTROL 3", "CONTROL 4", "CONTROL 5", "CONTROL 6", "CONTROL 7", "CONTROL 8",
	"SWITCH 1", "SWITCH 2", "SWITCH 3", "SWITCH 4", "SWITCH 5", "SWITCH 6", "SWITCH 7", "SWITCH 8",
};

// The lane of each controller (CControllers::EController).
int LaneOf(int iController) {
	switch (iController) {
		case CControllers::kPitchBend:
			return CDisplay::kPitchBendLane;
		case CControllers::kModWheel:
			return CDisplay::kModWheelLane;
		case CControllers::kAftertouch:
			return CDisplay::kAftertouchLane;
		case CControllers::kSustain:
			return CDisplay::kSustainLane;
		case CControllers::kExpression:
			return CDisplay::kExpressionLane;
		case CControllers::kFootSwitch:
			return CDisplay::kFootSwitchLane;
		default:
			break;
	}
	if (iController >= CControllers::kFirstSwitch) {
		return CDisplay::kFirstSwitchLane + iController - CControllers::kFirstSwitch;
	}
	return CDisplay::kFirstControlLane + iController - CControllers::kFirstControl;
}

// The quantisation a notes' text gives its pattern; off if it cannot be read.
TQuantisation ReadQuantisation(const char iNotes[], int iLength) {
	CPattern::TTextInfo info;
	return CPattern::ReadInfo(iNotes, iLength, info) ? info.fQuantisation : TQuantisation();
}

// Calls iVisit for each note of a text that can be read, where it is played
// in a pattern iPatternLength ticks long: as its quantisation puts it, the
// baked ones and those of a take going on, from the iTakeFrom-th on, where
// they are.
template <typename TVisit>
void ForEachNote(const char iNotes[], int iLength, int iPatternLength, int iTakeFrom, TVisit iVisit) {
	CPattern::TTextInfo info;
	if (!CPattern::ReadInfo(iNotes, iLength, info)) {
		return;
	}
	const TJBox_Int32 barLength = iPatternLength / info.fBars;
	int index = 0;
	for (int at = info.fFirstNoteAt; at + CPattern::kNoteTextLength <= iLength; at += CPattern::kNoteTextLength, ++index) {
		TRecordedNote note;
		if (CPattern::ReadNote(iNotes + at, info, note)) {
			const bool asPlayed = index < info.fBaked || (iTakeFrom >= 0 && index >= iTakeFrom);
			iVisit(CPattern::PlayedNote(note, asPlayed ? TQuantisation() : info.fQuantisation, iPatternLength, barLength));
		}
	}
}

// Calls iVisit with each controller of a text, its steps and the length of
// the text in bars, until the text cannot be read. Sustain's steps are those
// played back in a pattern iPatternLength ticks long with iQuantisation.
template <typename TVisit>
void ForEachController(const char iControllers[], int iLength, const TQuantisation& iQuantisation, int iPatternLength, TVisit iVisit) {
	// iVisit may change the steps it gets.
	int bars = 0;
	int at = 0;
	if (!CControllers::ReadHeader(iControllers, iLength, bars, at)) {
		return;
	}
	short steps[CControllers::kMaxSustainStepCount];
	int controller = 0;
	while (CControllers::ReadController(iControllers, iLength, bars, at, controller, steps)) {
		if (controller == CControllers::kSustain && iQuantisation.IsOn()) {
			short played[CControllers::kMaxSustainStepCount];
			const int stepCount = CControllers::StepCount(controller, bars);
			CControllers::QuantiseSustainSteps(steps, stepCount, iPatternLength, static_cast<double>(iPatternLength) / bars, iQuantisation, played);
			for (int step = 0; step < stepCount; ++step) {
				steps[step] = played[step];
			}
		}
		iVisit(controller, steps, bars);
	}
}

// A controller's output holds its value through steps that hold nothing, as
// it is played back: such a step takes the value of the last step before it
// that holds something, from the end of the pattern round to its start, as
// it loops. Sustain does not: in a step that holds nothing, the live pedal is
// in charge.
void HoldValues(int iController, int iBars, short ioSteps[]) {
	if (iController == CControllers::kSustain) {
		return;
	}
	const int stepCount = CControllers::StepCount(iController, iBars);
	short held = -1;
	for (int step = 0; step < stepCount; ++step) {
		if (ioSteps[step] >= 0) {
			held = ioSteps[step];
		}
	}
	for (int step = 0; step < stepCount; ++step) {
		if (ioSteps[step] >= 0) {
			held = ioSteps[step];
		}
		else {
			ioSteps[step] = held;
		}
	}
}

// A graph of steps: a bar for each run of steps of one value, from the
// bottom of the lane, or for pitch bend from its middle; a switch is a block
// wherever it is on. Steps that hold nothing show the value held, except for
// sustain, where they draw nothing.
void PaintSteps(int iController, int iBars, short iSteps[], const CDisplay::TArea& iArea, const CDisplay::TLane& iLane, CDisplay::IPainter& ioPainter) {
	HoldValues(iController, iBars, iSteps);
	const int stepCount = CControllers::StepCount(iController, iBars);
	const float stepWidth = (iArea.fRight - iArea.fDataLeft) / static_cast<float>(stepCount);
	const float height = iLane.fBottom - iLane.fTop;
	const float middle = iLane.fTop + height / 2.0f;
	int runStart = 0;
	for (int step = 1; step <= stepCount; ++step) {
		if (step < stepCount && iSteps[step] == iSteps[runStart]) {
			continue;
		}
		const int value = iSteps[runStart];
		const float left = iArea.fDataLeft + stepWidth * static_cast<float>(runStart);
		const float right = iArea.fDataLeft + stepWidth * static_cast<float>(step);
		runStart = step;
		if (value < 0) {
			continue;
		}
		if (CControllers::IsSwitch(iController)) {
			if (value > 0) {
				ioPainter.FillRect(left, iLane.fTop, right, iLane.fBottom);
			}
			continue;
		}
		if (iController == CControllers::kPitchBend) {
			const float offset = static_cast<float>(value - CControllers::kPitchBendRest) / static_cast<float>(CControllers::kPitchBendRest) * height / 2.0f;
			if (offset > 0.0f) {
				ioPainter.FillRect(left, middle - offset, right, middle);
			}
			else if (offset < 0.0f) {
				ioPainter.FillRect(left, middle, right, middle - offset);
			}
			continue;
		}
		if (value > 0) {
			ioPainter.FillRect(left, iLane.fBottom - height * static_cast<float>(value) / 127.0f, right, iLane.fBottom);
		}
	}
}

} // namespace

const char* CDisplay::Label(int iLane) {
	return kLabels[iLane];
}

int CDisplay::Controller(int iLane) {
	for (int controller = 0; controller < CControllers::kControllerCount; ++controller) {
		if (LaneOf(controller) == iLane) {
			return controller;
		}
	}
	return -1;
}

void CDisplay::Arrange(const bool iShown[kLaneCount], float iTop, float iBottom, TLane oLanes[kLaneCount]) {
	int shown = 0;
	for (int lane = 0; lane < kLaneCount; ++lane) {
		oLanes[lane].fTop = 0.0f;
		oLanes[lane].fBottom = 0.0f;
		if (iShown[lane]) {
			++shown;
		}
	}
	if (shown == 0) {
		return;
	}
	const float lanesHeight = iBottom - iTop - static_cast<float>(shown - 1) * (kLineThickness + 2.0f * kLineMargin);
	float notesHeight = 0.0f;
	float otherHeight = lanesHeight / static_cast<float>(shown);
	if (iShown[kNotesLane] && shown > 1) {
		const int others = shown - 1;
		otherHeight = lanesHeight / static_cast<float>(4 + others);
		if (otherHeight < kMinLaneHeight) {
			otherHeight = kMinLaneHeight;
		}
		notesHeight = lanesHeight - otherHeight * static_cast<float>(others);
	}
	else if (iShown[kNotesLane]) {
		notesHeight = lanesHeight;
	}
	float top = iTop;
	for (int lane = 0; lane < kLaneCount; ++lane) {
		if (!iShown[lane]) {
			continue;
		}
		oLanes[lane].fTop = top;
		oLanes[lane].fBottom = top + (lane == kNotesLane ? notesHeight : otherHeight);
		top = oLanes[lane].fBottom + kLineThickness + 2.0f * kLineMargin;
	}
}

CDisplay::TRows CDisplay::NoteRows(int iLowest, int iHighest, float iTop, float iBottom) {
	const int rows = iHighest - iLowest + 1;
	float rowHeight = (iBottom - iTop) / static_cast<float>(rows);
	if (rowHeight > kMaxNoteRowHeight) {
		rowHeight = kMaxNoteRowHeight;
	}
	TRows result;
	result.fRowHeight = rowHeight;
	result.fTop = iTop + ((iBottom - iTop) - rowHeight * static_cast<float>(rows)) / 2.0f;
	return result;
}

void CDisplay::Paint(const char iNotes[], int iNotesLength, const char iControllers[], int iControllersLength,
	int iLength, const TArea& iArea, IPainter& ioPainter, int iTakeFrom) {
	if (iLength <= 0) {
		return;
	}
	const TQuantisation quantisation = ReadQuantisation(iNotes, iNotesLength);
	bool shown[kLaneCount] = {};
	int lowest = 128;
	int highest = -1;
	ForEachNote(iNotes, iNotesLength, iLength, iTakeFrom, [&](const TRecordedNote& iNote) {
		if (iNote.fStart >= iLength) {
			return;
		}
		lowest = iNote.fNoteNumber < lowest ? iNote.fNoteNumber : lowest;
		highest = iNote.fNoteNumber > highest ? iNote.fNoteNumber : highest;
	});
	shown[kNotesLane] = highest >= 0;
	shown[kVelocityLane] = highest >= 0;
	ForEachController(iControllers, iControllersLength, quantisation, iLength, [&](int iController, const short iSteps[], int iBars) {
		for (int step = 0; step < CControllers::StepCount(iController, iBars); ++step) {
			if (iSteps[step] >= 0) {
				shown[LaneOf(iController)] = true;
				return;
			}
		}
	});

	TLane lanes[kLaneCount];
	Arrange(shown, iArea.fTop, iArea.fBottom, lanes);
	bool first = true;
	for (int lane = 0; lane < kLaneCount; ++lane) {
		if (!shown[lane]) {
			continue;
		}
		if (!first) {
			const float lineTop = lanes[lane].fTop - kLineMargin - kLineThickness;
			ioPainter.FillRect(iArea.fLeft, lineTop, iArea.fRight, lineTop + kLineThickness);
		}
		first = false;
		ioPainter.Label(kLabels[lane], iArea.fLeft, lanes[lane].fTop);
	}

	const float width = iArea.fRight - iArea.fDataLeft;
	const float length = static_cast<float>(iLength);
	if (shown[kNotesLane]) {
		const TLane& notesLane = lanes[kNotesLane];
		const TLane& velocityLane = lanes[kVelocityLane];
		const TRows rows = NoteRows(lowest, highest, notesLane.fTop, notesLane.fBottom);
		const float velocityHeight = velocityLane.fBottom - velocityLane.fTop;
		ForEachNote(iNotes, iNotesLength, iLength, iTakeFrom, [&](const TRecordedNote& iNote) {
			if (iNote.fStart >= iLength) {
				return;
			}
			const int end = iNote.fLength > iLength - iNote.fStart ? iLength : iNote.fStart + iNote.fLength;
			const float left = iArea.fDataLeft + width * static_cast<float>(iNote.fStart) / length;
			const float right = iArea.fDataLeft + width * static_cast<float>(end) / length;
			const float top = rows.fTop + rows.fRowHeight * static_cast<float>(highest - iNote.fNoteNumber);
			ioPainter.FillRect(left, top, right, top + rows.fRowHeight);
			float barRight = left + kVelocityBarWidth;
			if (barRight > iArea.fRight) {
				barRight = iArea.fRight;
			}
			ioPainter.FillRect(left, velocityLane.fBottom - velocityHeight * static_cast<float>(iNote.fVelocity) / 127.0f, barRight, velocityLane.fBottom);
		});
	}
	ForEachController(iControllers, iControllersLength, quantisation, iLength, [&](int iController, short iSteps[], int iBars) {
		PaintSteps(iController, iBars, iSteps, iArea, lanes[LaneOf(iController)], ioPainter);
	});
}
