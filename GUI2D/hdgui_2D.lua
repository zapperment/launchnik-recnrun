format_version = "2.0"

-- The values a click area needs to keep what has been recorded, after its
-- own (see display.lua): unkept, the realtime strings showing the patterns,
-- the kept patterns, the realtime strings showing the patterns' controllers,
-- the kept controllers.
local function with_keep_values(own)
	local values = {}
	for _, value in ipairs(own) do
		table.insert(values, value)
	end
	table.insert(values, "/custom_properties/unkept")
	for pattern = 1, 8 do
		for part = 1, 5 do
			table.insert(values, "/custom_properties/pattern_" .. pattern .. "_part_" .. part)
		end
	end
	for pattern = 1, 8 do
		table.insert(values, "/custom_properties/pattern_" .. pattern)
	end
	for pattern = 1, 8 do
		for part = 1, 8 do
			table.insert(values, "/custom_properties/controllers_" .. pattern .. "_part_" .. part)
		end
	end
	for pattern = 1, 8 do
		table.insert(values, "/custom_properties/controllers_" .. pattern)
	end
	return values
end

-- Lights first, the click areas afterwards: later widgets are on top.
local front_widgets = {
	jbox.device_name{
		graphics = { node = "DeviceName" },
	},
	jbox.patch_name{
		graphics = { node = "PatchName" },
		text_style = "Arial medium bold font",
		fg_color = { 85, 85, 85 },
		loader_alt_color = { 160, 160, 160 },
		center = true,
	},
	jbox.patch_browse_group{
		graphics = { node = "PatchBrowseGroup" },
	},
	jbox.toggle_button{
		graphics = { node = "OnButton" },
		value = "/custom_properties/on",
	},
	jbox.sequence_meter{
		graphics = { node = "RecLight" },
		value = "/custom_properties/rec_light_frame",
	},
	jbox.custom_display{
		graphics = { node = "RecClick" },
		background = "transparent",
		display_width_pixels = 210,
		display_height_pixels = 215,
		draw_function = "Transparent_Draw",
		gesture_function = "RecButton_Gesture",
		values = with_keep_values({ "/custom_properties/rec", "/custom_properties/on", "/environment/player_bypassed" }),
	},
	jbox.sequence_meter{
		graphics = { node = "RunLight" },
		value = "/custom_properties/run_light_frame",
	},
	jbox.custom_display{
		graphics = { node = "RunClick" },
		background = "transparent",
		display_width_pixels = 210,
		display_height_pixels = 215,
		draw_function = "Transparent_Draw",
		gesture_function = "RunButton_Gesture",
		values = with_keep_values({ "/custom_properties/run", "/custom_properties/on", "/environment/player_bypassed" }),
	},
	jbox.sequence_meter{
		graphics = { node = "KeepLight" },
		value = "/custom_properties/keep_light_frame",
	},
	jbox.custom_display{
		graphics = { node = "KeepClick" },
		background = "transparent",
		display_width_pixels = 210,
		display_height_pixels = 215,
		draw_function = "Transparent_Draw",
		gesture_function = "KeepButton_Gesture",
		values = with_keep_values({}),
	},
	jbox.sequence_meter{
		graphics = { node = "UndoLight" },
		value = "/custom_properties/undo_light_frame",
	},
	-- Unlike the other buttons, UNDO keeps nothing.
	jbox.custom_display{
		graphics = { node = "UndoClick" },
		background = "transparent",
		display_width_pixels = 210,
		display_height_pixels = 215,
		draw_function = "Transparent_Draw",
		gesture_function = "UndoButton_Gesture",
		values = { "/custom_properties/undo", "/custom_properties/undo_light_frame" },
	},
	jbox.sequence_meter{
		graphics = { node = "PatternLights" },
		value = "/custom_properties/pattern_light_frame",
	},
}

for pattern = 1, 8 do
	table.insert(front_widgets, jbox.custom_display{
		graphics = { node = "PatternClick" .. pattern },
		background = "transparent",
		display_width_pixels = 100,
		display_height_pixels = 180,
		draw_function = "Transparent_Draw",
		gesture_function = "PatternButton" .. pattern .. "_Gesture",
		values = with_keep_values({ "/transport/pattern_index", "/custom_properties/pattern_clicks" }),
	})
end

-- An invisible strip that stands for the controls and switches, since the
-- host wants a widget on the front panel for every Remote item.
-- The display is drawn by DisplayPanel.cpp, which finds its values by their
-- place in this list: the selected pattern's length, the revision of the
-- mirror of it, and room for its texts; it loads the mirror itself, so that
-- it lists few values (docs/adr/0003). One unit of its coordinate system is
-- five pixels of the panel.
local display_values = {
	"/custom_properties/display_length",
	"/custom_properties/display_revision",
	"/custom_properties/display_texts",
}
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "DisplayArea" },
	background = "transparent",
	display_width_pixels = 562,
	display_height_pixels = 299,
	display_id = 1,
	values = display_values,
	show_remote_box = false,
	show_automation_rect = false,
})
-- The playhead, on top of the display, drawn by DisplayPanel.cpp too, which
-- finds its values by their place: where the realtime code says it is, how
-- long the pattern lasts at the current tempo, and the native object that
-- keeps where it is drawn (see Playhead.h). A custom display can only list
-- the device's own properties, so not the tempo.
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "DisplayPositionArea" },
	background = "transparent",
	display_width_pixels = 562,
	display_height_pixels = 299,
	display_id = 2,
	values = { "/custom_properties/display_position", "/custom_properties/display_duration", "/custom_properties/playhead" },
	show_remote_box = false,
	show_automation_rect = false,
})

local remote_values = {}
for index = 1, 8 do
	table.insert(remote_values, "/custom_properties/control_" .. index)
end
for index = 1, 8 do
	table.insert(remote_values, "/custom_properties/switch_" .. index)
end
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "RemoteItems" },
	background = "transparent",
	display_width_pixels = 160,
	display_height_pixels = 10,
	draw_function = "Transparent_Draw",
	values = remote_values,
})

front = jbox.panel{
	graphics = { node = "Bg" },
	widgets = front_widgets,
}

local back_widgets = {
	jbox.device_name{
		graphics = { node = "DeviceName" },
	},
}
for _, kind in ipairs({ "gate", "note", "control" }) do
	table.insert(back_widgets, jbox.cv_input_socket{
		graphics = { node = "live_" .. kind },
		socket = "/cv_inputs/live_" .. kind,
	})
end
table.insert(back_widgets, jbox.cv_input_socket{
	graphics = { node = "pattern" },
	socket = "/cv_inputs/pattern",
})
for _, name in ipairs({ "pitch_bend", "mod_wheel", "channel_aftertouch", "sustain", "expression", "foot_switch" }) do
	table.insert(back_widgets, jbox.cv_output_socket{
		graphics = { node = name },
		socket = "/cv_outputs/" .. name,
	})
end
for _, kind in ipairs({ "control", "switch" }) do
	for index = 1, 8 do
		table.insert(back_widgets, jbox.cv_output_socket{
			graphics = { node = kind .. "_" .. index },
			socket = "/cv_outputs/" .. kind .. "_" .. index,
		})
	end
end

back = jbox.panel{
	graphics = { node = "Bg" },
	widgets = back_widgets,
}
