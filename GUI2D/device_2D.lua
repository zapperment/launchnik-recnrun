format_version = "2.0"

-- Positions are taken to the pixel from the screen designs (3770 x 2070, like
-- the panel images). Players have no folded panels.
panel_type = "note_player"

-- The pattern buttons are one film strip, frame 0 with none lit and frames 1
-- to 8 with that one lit, with a transparent click area on top of each
-- button. The buttons are 100 pixels apart.
local PATTERN_LEFT = 2169
local PATTERN_TOP = 29
local PATTERN_PITCH = 100

-- The REC, RUN and KEEP buttons are film strips with an inactive frame, each
-- with a transparent click area on top, 218 pixels apart. The patch browser,
-- these buttons, the pattern buttons and the logo are evenly spaced: 153 or
-- 154 pixels between what is drawn of them.
local BUTTON_TOP = 25
local BUTTON_PITCH = 218
local REC_LEFT = 1368
local RUN_LEFT = REC_LEFT + BUTTON_PITCH
local KEEP_LEFT = RUN_LEFT + BUTTON_PITCH

front = {
	Bg = {
		{ path = "Player_Panel_Front_6U" },
	},
	PatchBrowserBg = {
		offset = { 324, 30 },
		{ path = "Patch_Browser_BG_Player_1frame" },
	},
	PatchBrowseGroup = {
		offset = { 330, 39 },
		{ path = "PatchBrowseGroup" },
	},
	PatchName = {
		offset = { 615, 50 },
		{ size = { 600, 80 } },
	},
	DeviceName = {
		offset = { 704, 175 },
		{ path = "Tape_Horizontal_1frames" },
	},
	OnButton = {
		offset = { 152, 30 },
		{ path = "Button_Player_On_2frames", frames = 2 },
	},
	RecLight = {
		offset = { REC_LEFT, BUTTON_TOP },
		{ path = "Button_Player_Rec_3frames", frames = 3 },
	},
	RecClick = {
		offset = { REC_LEFT + 10, BUTTON_TOP + 10 },
		{ size = { 210, 215 } },
	},
	RunLight = {
		offset = { RUN_LEFT, BUTTON_TOP },
		{ path = "Button_Player_Run_3frames", frames = 3 },
	},
	RunClick = {
		offset = { RUN_LEFT + 10, BUTTON_TOP + 10 },
		{ size = { 210, 215 } },
	},
	KeepLight = {
		offset = { KEEP_LEFT, BUTTON_TOP },
		{ path = "Button_Player_Keep_3frames", frames = 3 },
	},
	KeepClick = {
		offset = { KEEP_LEFT + 10, BUTTON_TOP + 10 },
		{ size = { 210, 215 } },
	},
	PatternLights = {
		offset = { PATTERN_LEFT, PATTERN_TOP },
		{ path = "Button_Player_Pattern_9frames", frames = 9 },
	},
	PatternLabel = {
		offset = { PATTERN_LEFT + 307, 232 },
		{ path = "Label_Pattern_1frame" },
	},
	Logo = {
		offset = { 3125, 29 },
		{ path = "Logo_RecNRun_1frame" },
	},
}

-- An invisible strip at the foot of the panel for the Remote items of the
-- controls and switches (see hdgui_2D.lua).
front.RemoteItems = {
	offset = { 1000, 2055 },
	{ size = { 160, 10 } },
}

for pattern = 1, 8 do
	front["PatternClick" .. pattern] = {
		offset = { PATTERN_LEFT + 10 + (pattern - 1) * PATTERN_PITCH, PATTERN_TOP + 10 },
		{ size = { 100, 180 } },
	}
end

back = {
	Bg = {
		{ path = "Player_Panel_Back_6U" },
	},
	DeviceName = {
		offset = { 1685, 1982 },
		{ path = "Tape_Horizontal_1frames" },
	},
}

-- The live inputs, gate, note and control from the top, and the controller
-- outputs below them: pitch bend, mod wheel, channel aftertouch and the
-- pedals, then the controls and then the switches, 250 pixels apart across and 200 down.
local LIVE_LEFT = 1208
local LIVE_TOP = 561
local OUTPUT_LEFT = 828
local OUTPUT_TOP = 1291
local OUTPUT_PITCH = 250
local ROW_PITCH = 200
-- The pattern input, in the CV In section right of the controller outputs,
-- level with the controls.
local PATTERN_INPUT_LEFT = 2855
for index, kind in ipairs({ "gate", "note", "control" }) do
	back["live_" .. kind] = {
		offset = { LIVE_LEFT, LIVE_TOP + ROW_PITCH * (index - 1) },
		{ path = "SharedCVJack", frames = 3 },
	}
end
for index, name in ipairs({ "pitch_bend", "mod_wheel", "channel_aftertouch", "sustain", "expression", "foot_switch" }) do
	back[name] = {
		offset = { OUTPUT_LEFT + OUTPUT_PITCH * (index - 1), OUTPUT_TOP },
		{ path = "SharedCVJack", frames = 3 },
	}
end
back.pattern = {
	offset = { PATTERN_INPUT_LEFT, OUTPUT_TOP + ROW_PITCH },
	{ path = "SharedCVJack", frames = 3 },
}
for row, kind in ipairs({ "control", "switch" }) do
	for index = 1, 8 do
		back[kind .. "_" .. index] = {
			offset = { OUTPUT_LEFT + OUTPUT_PITCH * (index - 1), OUTPUT_TOP + ROW_PITCH * row },
			{ path = "SharedCVJack", frames = 3 },
		}
	end
end
