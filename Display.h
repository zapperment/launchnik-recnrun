#pragma once

// Vocabulary follows CONTEXT.md: display, lane, selected pattern, controllers.
//
// What the display shows of a pattern, worked out from its texts (CPattern,
// CControllers) as rectangles and labels in pixels of the panel, from the top
// left corner of the display's content. Knows nothing of the host, so that it
// can be tested on the command line; DisplayPanel.cpp draws what it paints.
//
// The lanes are stacked in a fixed order, each shown only while the pattern
// holds something for it, separated by lines with a margin on either side.
// They share the content's height: the notes lane is four times as tall as
// each of the others, unless that would make those less than kMinLaneHeight;
// then they are that tall, and the notes lane takes the rest. The labels sit
// in a column of their own on the left, the data right of it, across the
// pattern's length. A controller is shown as its output holds it: a step
// that holds nothing shows the value of the step before it (sustain aside).
class CDisplay {
public:
	enum ELane {
		kNotesLane,
		kVelocityLane,
		kAftertouchLane,
		kSustainLane,
		kPitchBendLane,
		kModWheelLane,
		kExpressionLane,
		kFootSwitchLane,
		kFirstControlLane,
		kFirstSwitchLane = kFirstControlLane + 8,
		kLaneCount = kFirstSwitchLane + 8
	};

	static const float kLineThickness;
	static const float kLineMargin;
	static const float kMinLaneHeight;
	static const float kMaxNoteRowHeight;
	static const float kVelocityBarWidth;

	// The label of a lane, in capitals.
	static const char* Label(int iLane);
	// The controller of a lane (CControllers::EController), or -1 for the
	// notes and velocity lanes.
	static int Controller(int iLane);

	// Where a lane's data lies, top and bottom; a lane not shown has both 0.
	struct TLane {
		float fTop;
		float fBottom;
	};
	// Places the lanes shown between iTop and iBottom.
	static void Arrange(const bool iShown[kLaneCount], float iTop, float iBottom, TLane oLanes[kLaneCount]);

	// The rows of the piano roll for notes from iLowest to iHighest, in a lane
	// from iTop to iBottom: each row is as tall as the lane allows, at most
	// kMaxNoteRowHeight, and the rows are centred in the lane. fTop is the
	// top of the row of iHighest.
	struct TRows {
		float fTop;
		float fRowHeight;
	};
	static TRows NoteRows(int iLowest, int iHighest, float iTop, float iBottom);

	// What is drawn, in pixels of the panel.
	class IPainter {
	public:
		virtual ~IPainter() {}
		virtual void FillRect(float iLeft, float iTop, float iRight, float iBottom) = 0;
		// A label whose capitals start at iTop, left-aligned at iLeft.
		virtual void Label(const char* iText, float iLeft, float iTop) = 0;
	};

	// Where the content lies, and where the data of the lanes starts.
	struct TArea {
		float fLeft;
		float fTop;
		float fRight;
		float fBottom;
		float fDataLeft;
	};

	// Paints a pattern iLength ticks long from its notes' text and its
	// controllers' text; empty texts paint nothing. Notes that start at or
	// after iLength are left out, and those that run past it are cut off.
	// Notes of a take going on, from the iTakeFrom-th on, are painted where
	// they were played; -1 for none.
	static void Paint(const char iNotes[], int iNotesLength, const char iControllers[], int iControllersLength,
		int iLength, const TArea& iArea, IPainter& ioPainter, int iTakeFrom = -1);
};
