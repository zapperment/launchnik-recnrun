#pragma once

#include "Jukebox.h"

// Draws the display of the front panel: what CDisplay paints of the selected
// pattern, at the places of the screen design. It keeps nothing between two
// calls; everything it shows comes from the values listed for the display in
// hdgui_2D.lua.
void DrawDisplay(const TJBox_DisplayArgs& iArgs);

// Draws the playhead, the line across the display that shows where the
// selected pattern plays or records, in a display of its own on top, and
// tells whether it moves, so that it is drawn again.
void DrawDisplayPosition(const TJBox_DisplayArgs& iArgs);
bool IsPlayheadMoving(const TJBox_DisplayArgs& iArgs);

// The displays' display_id in hdgui_2D.lua.
const TJBox_DisplayID kDisplayID_Display = 1;
const TJBox_DisplayID kDisplayID_DisplayPosition = 2;
