#pragma once

#include "Jukebox.h"
#include "RecNRun.h"

// Room for the selected pattern's texts while the display draws them, too
// large for the stack; a native object of the display's own (see
// motherboard_def.lua). It keeps nothing between two calls.
struct TDisplayTexts {
	char fNotes[CRecNRun::kPartCount * CRecNRun::kPartSize + 1];
	char fControllers[CRecNRun::kControllerPartCount * CRecNRun::kPartSize + 1];
};

// Draws the display of the front panel: what CDisplay paints of the selected
// pattern, at the places of the screen design, from the mirror the realtime
// code writes of it.
void DrawDisplay(const TJBox_DisplayArgs& iArgs);

// Draws the playhead, the line across the display that shows where the
// selected pattern plays or records, in a display of its own on top, and
// tells whether it moves, so that it is drawn again.
void DrawDisplayPosition(const TJBox_DisplayArgs& iArgs);
bool IsPlayheadMoving(const TJBox_DisplayArgs& iArgs);

// The displays' display_id in hdgui_2D.lua.
const TJBox_DisplayID kDisplayID_Display = 1;
const TJBox_DisplayID kDisplayID_DisplayPosition = 2;
