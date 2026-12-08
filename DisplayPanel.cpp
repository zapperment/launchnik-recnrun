#include "DisplayPanel.h"

#include "Display.h"
#include "Playhead.h"
#include "RecNRun.h"

namespace {

// The places of the values in the display's list in hdgui_2D.lua: the parts
// of the notes, those of the controllers, then the pattern's length.
const TJBox_UInt32 kParam_FirstNotes = 0;
const TJBox_UInt32 kParam_FirstControllers = kParam_FirstNotes + CRecNRun::kPartCount;
const TJBox_UInt32 kParam_Length = kParam_FirstControllers + CRecNRun::kControllerPartCount;
const TJBox_UInt32 kParamCount = kParam_Length + 1;

// The layout, in pixels of the panel from the top left corner of the
// display's image; the display counts in units of five pixels, which
// Rect() converts to.
const TJBox_Float32 kPixelsPerUnit = 5.0f;

// What is drawn of the image starts 11 pixels in and 6 down, and is 2789 x
// 1483 pixels; the content keeps 50 pixels from its edges.
const TJBox_Float32 kPadding = 50.0f;
const TJBox_Float32 kContentLeft = 11.0f + kPadding;
const TJBox_Float32 kContentTop = 6.0f + kPadding;
const TJBox_Float32 kContentRight = 11.0f + 2789.0f - kPadding;
const TJBox_Float32 kContentBottom = 6.0f + 1483.0f - kPadding;

// The labels' column is as wide as the longest, "FOOT SWITCH", in the host's
// small LCD font; the data starts 10 pixels right of it.
const TJBox_Float32 kLabelWidth = 275.0f;
const TJBox_Float32 kLabelGap = 10.0f;

// A row of text is 50 pixels high; the host centres the text in it, which
// puts the top of a capital letter 5 pixels below the top of the row.
const TJBox_Float32 kRowHeight = 50.0f;
const TJBox_Float32 kCapitalOffset = 5.0f;

// The playhead is as thick as the lines between the lanes. Its display
// lists where the realtime code says it is (0 hides it, 1 to kLastPosition
// run from the pattern's first beat to its end), how long the pattern lasts
// in microseconds, and the native object that keeps where it is drawn.
const TJBox_UInt32 kPlayheadParam_Position = 0;
const TJBox_UInt32 kPlayheadParam_Duration = 1;
const TJBox_UInt32 kPlayheadParam_Object = 2;
const TJBox_UInt32 kPlayheadParamCount = 3;
const TJBox_Float32 kPlayheadWidth = 3.0f;
const int kLastPosition = 4096;

// Everything is drawn in the green of a monochrome display.
const TJBox_Color kGreen = JBOX_COLOR_O(0x62, 0xfe, 0x66);

TJBox_Rect Rect(TJBox_Float32 iLeft, TJBox_Float32 iTop, TJBox_Float32 iRight, TJBox_Float32 iBottom) {
	TJBox_Rect rect;
	rect.fLeft = iLeft / kPixelsPerUnit;
	rect.fTop = iTop / kPixelsPerUnit;
	rect.fRight = iRight / kPixelsPerUnit;
	rect.fBottom = iBottom / kPixelsPerUnit;
	return rect;
}

class CPainter : public CDisplay::IPainter {
public:
	void FillRect(float iLeft, float iTop, float iRight, float iBottom) override {
		const TJBox_Rect rect = Rect(iLeft, iTop, iRight, iBottom);
		TJBox_PathStyle fill;
		fill.fThickness = 0.0f;
		fill.fCap = kJBox_Cap_Butt;
		fill.fJoin = kJBox_Join_Miter;
		JBox_DrawRect(&rect, kGreen, &fill, nullptr);
	}

	// Cut off at the end of the labels' column.
	void Label(const char* iText, float iLeft, float iTop) override {
		const TJBox_Float32 top = iTop - kCapitalOffset;
		const TJBox_Rect rect = Rect(iLeft, top, iLeft + kLabelWidth, top + kRowHeight);
		TJBox_ClipRegion region;
		region.fRectangles = &rect;
		region.fRectangleCount = 1;
		region.fPaths = nullptr;
		region.fPathCount = 0;
		JBox_SetClip(&region, nullptr, true);

		TJBox_Text text;
		text.fRect = rect;
		text.fHAlign = kJBox_HAlign_Left;
		text.fText = iText;
		text.fFont = kJBox_Font_SmallLCD;
		JBox_DrawText(&text, kGreen, nullptr);

		JBox_SetClip(nullptr, nullptr, true);
	}
};

// Appends the parts iFirst to iFirst + iCount - 1 to oText, which has room
// for iCount parts and a terminating zero; returns the text's length.
int LoadParts(const TJBox_DisplayArgs& iArgs, TJBox_UInt32 iFirst, int iCount, char oText[]) {
	int length = 0;
	for (int part = 0; part < iCount; ++part) {
		TJBox_UInt32 size = JBox_GetStringLength(iArgs.fParams[iFirst + part]);
		if (size > static_cast<TJBox_UInt32>(CRecNRun::kPartSize)) {
			size = CRecNRun::kPartSize;
		}
		JBox_GetSubstring(iArgs.fParams[iFirst + part], 0, size, oText + length);
		length += static_cast<int>(size);
	}
	oText[length] = 0;
	return length;
}

// A number written as digits: the pattern's length in ticks or how long it
// lasts in microseconds, or 0 without a selected pattern.
long long LoadDigits(const TJBox_Value& iValue) {
	char digits[17];
	TJBox_UInt32 size = JBox_GetStringLength(iValue);
	if (size > 16) {
		size = 16;
	}
	JBox_GetSubstring(iValue, 0, size, digits);
	long long number = 0;
	for (TJBox_UInt32 i = 0; i < size; ++i) {
		if (digits[i] < '0' || digits[i] > '9' || number > 100000000000000LL) {
			return 0;
		}
		number = number * 10 + (digits[i] - '0');
	}
	return number;
}

} // namespace

void DrawDisplay(const TJBox_DisplayArgs& iArgs) {
	if (iArgs.fDisplayInfo.fParamCount < kParamCount) {
		return;
	}
	char notes[CRecNRun::kPartCount * CRecNRun::kPartSize + 1];
	char controllers[CRecNRun::kControllerPartCount * CRecNRun::kPartSize + 1];
	const int notesLength = LoadParts(iArgs, kParam_FirstNotes, CRecNRun::kPartCount, notes);
	const int controllersLength = LoadParts(iArgs, kParam_FirstControllers, CRecNRun::kControllerPartCount, controllers);
	const CDisplay::TArea area = {
		kContentLeft, kContentTop, kContentRight, kContentBottom, kContentLeft + kLabelWidth + kLabelGap,
	};
	CPainter painter;
	CDisplay::Paint(notes, notesLength, controllers, controllersLength, static_cast<int>(LoadDigits(iArgs.fParams[kParam_Length])), area, painter);
}

bool IsPlayheadMoving(const TJBox_DisplayArgs& iArgs) {
	return iArgs.fDisplayInfo.fParamCount >= kPlayheadParamCount && JBox_GetNumber(iArgs.fParams[kPlayheadParam_Position]) >= 0.5;
}

void DrawDisplayPosition(const TJBox_DisplayArgs& iArgs) {
	if (iArgs.fDisplayInfo.fParamCount < kPlayheadParamCount) {
		return;
	}
	const int position = static_cast<int>(JBox_GetNumber(iArgs.fParams[kPlayheadParam_Position]) + 0.5);
	const double reported = position >= 1 && position <= kLastPosition ? static_cast<double>(position - 1) / static_cast<double>(kLastPosition - 1) : -1.0;
	const long long duration = LoadDigits(iArgs.fParams[kPlayheadParam_Duration]);
	const double speed = duration > 0 ? 1e6 / static_cast<double>(duration) : 0.0;
	CPlayhead* playhead = static_cast<CPlayhead*>(JBox_GetNativeObjectRW(iArgs.fParams[kPlayheadParam_Object]));
	if (playhead == nullptr) {
		return;
	}
	const double at = playhead->Update(reported, speed, iArgs.fTimeStamp.fSystemClockUS);
	if (at < 0.0) {
		return;
	}
	const TJBox_Float32 dataLeft = kContentLeft + kLabelWidth + kLabelGap;
	const TJBox_Float32 x = dataLeft + (kContentRight - dataLeft) * static_cast<TJBox_Float32>(at);
	// Centred on its place, but kept within the data.
	TJBox_Float32 left = x - kPlayheadWidth / 2.0f;
	if (left < dataLeft) {
		left = dataLeft;
	}
	if (left > kContentRight - kPlayheadWidth) {
		left = kContentRight - kPlayheadWidth;
	}
	CPainter painter;
	painter.FillRect(left, kContentTop, left + kPlayheadWidth, kContentBottom);
}
