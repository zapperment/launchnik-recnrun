#include <cstring>
#include "DisplayPanel.h"
#include "Jukebox.h"
#include "Playhead.h"
#include "RecNRun.h"

void* JBox_Export_CreateNativeObject(const char iOperation[], const TJBox_Value iParams[], TJBox_UInt32 iCount) {
	if (std::strcmp(iOperation, "Instance") == 0 && iCount >= 1) {
		// iParams[0] is the sample rate, passed by init_instance in
		// realtime_controller.lua.
		return new CRecNRun(JBox_GetNumber(iParams[0]));
	}
	if (std::strcmp(iOperation, "Playhead") == 0) {
		return new CPlayhead();
	}
	if (std::strcmp(iOperation, "DisplayTexts") == 0) {
		return new TDisplayTexts();
	}
	return nullptr;
}

void JBox_Export_RenderRealtime(void* iPrivateState, const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	if (iPrivateState == nullptr) {
		return;
	}
	static_cast<CRecNRun*>(iPrivateState)->RenderBatch(iPropertyDiffs, iDiffCount);
}

// The custom displays are transparent click areas with Lua gestures
// (display.lua), which also keep recorded notes, except the display and its
// playhead, which are drawn here and only show.
void JBox_Export_Draw(const TJBox_DisplayArgs* iArgs) {
	if (iArgs->fDisplayInfo.fID == kDisplayID_Display) {
		DrawDisplay(*iArgs);
	}
	else if (iArgs->fDisplayInfo.fID == kDisplayID_DisplayPosition) {
		DrawDisplayPosition(*iArgs);
	}
}

void JBox_Export_Gesture(TJBox_GestureArgs* /*iArgs*/) {}

// The playhead is drawn again every 20 ms while the device runs.
void JBox_Export_DisplaySetup(const TJBox_DisplayArgs* iArgs) {
	if (iArgs->fDisplayInfo.fID == kDisplayID_DisplayPosition) {
		JBox_SetNotifyRequest(kJBox_NotifyPeriodical, kJBox_Periodical20MS);
	}
}

void JBox_Export_Notify(TJBox_NotifyArgs* iArgs) {
	if (iArgs->fDisplayArgs.fDisplayInfo.fID == kDisplayID_DisplayPosition && iArgs->fCall == kJBox_OnPeriodical) {
		iArgs->fDrawFlag = IsPlayheadMoving(iArgs->fDisplayArgs);
	}
}
