#pragma once

#include "Jukebox.h"

// Property tags of /custom_properties, as listed in motherboard_def.lua.
const TJBox_Tag kOnTag = 1;
const TJBox_Tag kRunTag = 2;
const TJBox_Tag kRecTag = 3;
const TJBox_Tag kPatternClicksTag = 4;
const TJBox_Tag kUndoTag = 5;
const TJBox_Tag kPatternLightFrameTag = 10;
const TJBox_Tag kRunLightFrameTag = 11;
const TJBox_Tag kRecLightFrameTag = 12;
const TJBox_Tag kUnkeptTag = 13;
const TJBox_Tag kKeepLightFrameTag = 14;
// Where the display's playhead is (see CRecNRun::UpdateDisplayPosition()).
const TJBox_Tag kDisplayPositionTag = 15;
const TJBox_Tag kUndoLightFrameTag = 16;
// Kept pattern n (0 to 7) has tag kFirstKeptPatternTag + n.
const TJBox_Tag kFirstKeptPatternTag = 21;
// The kept controllers of pattern n (0 to 7) have tag kFirstKeptControllersTag + n.
const TJBox_Tag kFirstKeptControllersTag = 31;
// Control n and switch n (0 to 7) through Remote.
const TJBox_Tag kFirstControlTag = 41;
const TJBox_Tag kFirstSwitchTag = 51;

// Frames of the RUN, REC, KEEP and UNDO buttons' film strips.
const int kButtonFrameUnlit = 0;
const int kButtonFrameLit = 1;
const int kButtonFrameInactive = 2;
