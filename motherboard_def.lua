format_version = "4.0"

-- Vocabulary follows CONTEXT.md.
--
-- Reason's own selection is /transport/pattern_index (see `patterns`
-- below); the pattern input's is held by the realtime code (docs/adr/0002).
--
-- Property tags, as used by Tags.h:
--   ON:                                    1
--   RUN, pressed (a change either way is one press):  2
--   REC, pressed (a change either way is one press):  3
--   pattern button clicks, counted:        4
--   UNDO clicks, counted:                  5
--   film strip frame of the pattern buttons:  10
--   film strip frame of the RUN button:       11
--   film strip frame of the REC button:       12
--   patterns with notes not yet kept, one bit each:  13
--   film strip frame of the KEEP button:      14
--   where the display's playhead is:          15
--   film strip frame of the UNDO button:      16
--   kept patterns 1 to 8:                  21 to 28
--   kept controllers of patterns 1 to 8:   31 to 38
--   controls 1 to 8 (Remote):              41 to 48
--   switches 1 to 8 (Remote):              51 to 58
--
-- Recorded notes are kept in the strings pattern_1 to pattern_8, which only a
-- click on the panel can write (display.lua): the realtime code shows each
-- pattern as it holds it in the strings pattern_<n>_part_<k>, and a click
-- copies those over. RecNRun.h describes the text.
--
-- Recorded controllers are kept the same way, in the strings controllers_1 to
-- controllers_8, shown in controllers_<n>_part_<k>; Controllers.h describes
-- their text, at most 15,046 characters for 16 bars, so eight parts each.

local PATTERN_COUNT = 8
-- A pattern's text has at most 2 + 1,000 x 10 characters. Recon allows at
-- most 2,048 characters in a realtime string, so it is shown in five parts.
local PART_COUNT = 5
local PART_SIZE = 2048
local CONTROLLER_PART_COUNT = 8

local document_properties = {
	on = jbox.boolean{
		property_tag = 1,
		default = true,
		persistence = "song",
		ui_name = jbox.ui_text("text_on"),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off_value"), jbox.ui_text("text_on_value") },
	},
	-- Running is the realtime code's to decide (it follows Reason's
	-- transport), so this only carries presses of the RUN button: each
	-- change, either way, is one press. Not automatable, as the SDK
	-- requires for Run.
	run = jbox.boolean{
		property_tag = 2,
		default = false,
		persistence = "none",
		ui_name = jbox.ui_text("text_run"),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off_value"), jbox.ui_text("text_on_value") },
	},
	-- Like RUN, this only carries presses of the REC button: each change,
	-- either way, is one press. Whether REC is on is the realtime code's to
	-- decide, since Launchnik's record messages switch it too, and a press
	-- also ends a recording Launchnik started. Kept while the device is off
	-- or bypassed, when REC is inactive.
	rec = jbox.boolean{
		property_tag = 3,
		default = false,
		persistence = "none",
		ui_name = jbox.ui_text("text_rec"),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off_value"), jbox.ui_text("text_on_value") },
	},
	-- Counts clicks on the pattern buttons, round and round, so that the
	-- realtime code notices a click on the pattern Reason already holds,
	-- which wins over the pattern input all the same (docs/adr/0002).
	pattern_clicks = jbox.number{
		property_tag = 4,
		default = 0,
		steps = 128,
		persistence = "none",
		ui_name = jbox.ui_text("text_pattern_clicks"),
		ui_type = jbox.ui_linear{ min = 0, max = 127, units = { { decimals = 0 } } },
	},
	-- Counts clicks on UNDO round and round, 0, 1, 2: a click counts on by
	-- one. Like every click that reaches the realtime code, it is a step of
	-- Reason's undo history; undoing it in Reason counts back by one, which
	-- the realtime code ignores, as an undo cannot be undone, and redoing it
	-- counts on again, which undoes once more.
	undo = jbox.number{
		property_tag = 5,
		default = 0,
		steps = 3,
		persistence = "none",
		ui_name = jbox.ui_text("text_undo"),
		ui_type = jbox.ui_linear{ min = 0, max = 2, units = { { decimals = 0 } } },
	},
}

-- Saved with the song and the patch.
for pattern = 1, PATTERN_COUNT do
	document_properties["pattern_" .. pattern] = jbox.string{
		property_tag = 20 + pattern,
		default = "",
		ui_name = jbox.ui_text("text_pattern_" .. pattern),
	}
end

-- Saved with the song and the patch, like the notes.
for pattern = 1, PATTERN_COUNT do
	document_properties["controllers_" .. pattern] = jbox.string{
		property_tag = 30 + pattern,
		default = "",
		ui_name = jbox.ui_text("text_controllers_" .. pattern),
	}
end

-- Controls and switches from a keyboard assigned to the player itself,
-- through Remote, for those who connect it directly rather than through
-- Launchnik. Not saved and not automatable.
for index = 1, 8 do
	document_properties["control_" .. index] = jbox.number{
		property_tag = 40 + index,
		default = 0,
		steps = 128,
		persistence = "none",
		ui_name = jbox.ui_text("text_control_" .. index),
		ui_type = jbox.ui_linear{ min = 0, max = 127, units = { { decimals = 0 } } },
	}
	document_properties["switch_" .. index] = jbox.boolean{
		property_tag = 50 + index,
		default = false,
		persistence = "none",
		ui_name = jbox.ui_text("text_switch_" .. index),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off_value"), jbox.ui_text("text_on_value") },
	}
end

-- Film strip frames and the patterns as the realtime code holds them.
local realtime_properties = {
	-- 0 when no pattern is selected, else 1 to 8 for the selected one.
	pattern_light_frame = jbox.number{
		property_tag = 10,
		default = 1,
		steps = 9,
		ui_name = jbox.ui_text("text_pattern_light_frame"),
		ui_type = jbox.ui_linear{ min = 0, max = 8, units = { { decimals = 0 } } },
	},
	-- 0 not running, 1 running, 2 inactive (while the device is off or
	-- bypassed).
	run_light_frame = jbox.number{
		property_tag = 11,
		default = 0,
		steps = 3,
		ui_name = jbox.ui_text("text_run_light_frame"),
		ui_type = jbox.ui_linear{ min = 0, max = 2, units = { { decimals = 0 } } },
	},
	-- 0 not recording, 1 recording, 2 inactive (while the device is off
	-- or bypassed).
	rec_light_frame = jbox.number{
		property_tag = 12,
		default = 0,
		steps = 3,
		ui_name = jbox.ui_text("text_rec_light_frame"),
		ui_type = jbox.ui_linear{ min = 0, max = 2, units = { { decimals = 0 } } },
	},
	-- 0 unlit, 1 lit, 2 inactive (while everything is kept); flashes
	-- between 0 and 1 while anything is not yet kept.
	keep_light_frame = jbox.number{
		property_tag = 14,
		default = 2,
		steps = 3,
		ui_name = jbox.ui_text("text_keep_light_frame"),
		ui_type = jbox.ui_linear{ min = 0, max = 2, units = { { decimals = 0 } } },
	},
	-- 0 unlit (a step to undo), 1 lit (for 200 ms after an undo), 2
	-- inactive (no step to undo).
	undo_light_frame = jbox.number{
		property_tag = 16,
		default = 2,
		steps = 3,
		ui_name = jbox.ui_text("text_undo_light_frame"),
		ui_type = jbox.ui_linear{ min = 0, max = 2, units = { { decimals = 0 } } },
	},
	-- Where the display's playhead is: 0 while the device is not
	-- running or no pattern is selected, otherwise 1 at the pattern's first
	-- beat to 4096 at its end.
	display_position = jbox.number{
		property_tag = 15,
		default = 0,
		steps = 4097,
		ui_name = jbox.ui_text("text_display_position"),
		ui_type = jbox.ui_linear{ min = 0, max = 4096, units = { { decimals = 0 } } },
	},
	-- Bit n - 1 is set while pattern n has notes not yet kept.
	unkept = jbox.number{
		property_tag = 13,
		default = 0,
		steps = 256,
		ui_name = jbox.ui_text("text_unkept"),
		ui_type = jbox.ui_linear{ min = 0, max = 255, units = { { decimals = 0 } } },
	},
}

for pattern = 1, PATTERN_COUNT do
	for part = 1, PART_COUNT do
		realtime_properties["pattern_" .. pattern .. "_part_" .. part] = jbox.string{
			max_size = PART_SIZE,
		}
	end
	for part = 1, CONTROLLER_PART_COUNT do
		realtime_properties["controllers_" .. pattern .. "_part_" .. part] = jbox.string{
			max_size = PART_SIZE,
		}
	end
end

-- The display shows the selected pattern from strings of its own, which the
-- realtime code writes: the parts of its notes and of its controllers, as in
-- the strings above, and its length in ticks as digits, followed, while a
-- take goes on, by "/" and the index of the take's first note, whose notes it
-- shows as they were played (docs/adr/0003).
-- The controllers of a 16-bar pattern take up to eight parts (docs/adr/0004).
for part = 1, PART_COUNT do
	realtime_properties["display_notes_" .. part] = jbox.string{
		max_size = PART_SIZE,
	}
end
for part = 1, CONTROLLER_PART_COUNT do
	realtime_properties["display_controllers_" .. part] = jbox.string{
		max_size = PART_SIZE,
	}
end
realtime_properties.display_length = jbox.string{
	max_size = 16,
}
-- How long the selected pattern lasts at the current tempo, in microseconds
-- as digits, so that the playhead can move on between reports of where the
-- pattern is (see Playhead.h); a custom display cannot list the tempo.
realtime_properties.display_duration = jbox.string{
	max_size = 16,
}
-- Changed once the realtime code has written the mirror after it changed, so
-- that the display, which lists only this and the length and loads the rest
-- itself, draws again (docs/adr/0003).
realtime_properties.display_revision = jbox.string{
	max_size = 16,
}

custom_properties = jbox.property_set{
	document_owner = {
		properties = document_properties,
	},

	rtc_owner = {
		properties = {
			instance = jbox.native_object{},
			-- Where the display draws the playhead; only the display touches
			-- it, which a native object bound to a custom display must say
			-- (see Playhead.h).
			playhead = jbox.native_object{
				default = { "Playhead", {} },
				access = "panel-only",
			},
			-- Room for the display's texts while it draws them (see
			-- DisplayPanel.h).
			display_texts = jbox.native_object{
				default = { "DisplayTexts", {} },
				access = "panel-only",
			},
		},
	},

	rt_owner = {
		properties = realtime_properties,
	},
}

patterns = {
	num_patterns = PATTERN_COUNT,
}

midi_implementation_chart = {
	midi_cc_chart = {},
}

-- Named as on Reason's own players. Reason adds Pattern Select, Device Name,
-- Patch Name and the patch selection items by itself.
remote_implementation_chart = {
	["/custom_properties/on"] = {
		internal_name = "On",
		short_ui_name = jbox.ui_text("text_on_short"),
		shortest_ui_name = jbox.ui_text("text_on_shortest"),
	},
	["/custom_properties/run"] = {
		internal_name = "Run",
		short_ui_name = jbox.ui_text("text_run_short"),
		shortest_ui_name = jbox.ui_text("text_run_shortest"),
	},
}
for index = 1, 8 do
	remote_implementation_chart["/custom_properties/control_" .. index] = {
		internal_name = "Control " .. index,
		short_ui_name = jbox.ui_text("text_control_" .. index .. "_short"),
		shortest_ui_name = jbox.ui_text("text_control_" .. index .. "_shortest"),
	}
	remote_implementation_chart["/custom_properties/switch_" .. index] = {
		internal_name = "Switch " .. index,
		short_ui_name = jbox.ui_text("text_switch_" .. index .. "_short"),
		shortest_ui_name = jbox.ui_text("text_switch_" .. index .. "_shortest"),
	}
end

-- The live inputs, which take Poly CV from Launchnik's live outputs or
-- ordinary gate and note CV (see LiveInput.h).
cv_inputs = {
	live_gate = jbox.cv_input{ ui_name = jbox.ui_text("text_live_gate_in") },
	live_note = jbox.cv_input{ ui_name = jbox.ui_text("text_live_note_in") },
	live_control = jbox.cv_input{ ui_name = jbox.ui_text("text_live_control_in") },
	-- The pattern input (PatternSelection.h).
	pattern = jbox.cv_input{ ui_name = jbox.ui_text("text_pattern_select_in") },
}

-- The controller outputs, one for each controller.
cv_outputs = {
	pitch_bend = jbox.cv_output{ ui_name = jbox.ui_text("text_pitch_bend_out") },
	mod_wheel = jbox.cv_output{ ui_name = jbox.ui_text("text_mod_wheel_out") },
	channel_aftertouch = jbox.cv_output{ ui_name = jbox.ui_text("text_channel_aftertouch_out") },
	sustain = jbox.cv_output{ ui_name = jbox.ui_text("text_sustain_out") },
	expression = jbox.cv_output{ ui_name = jbox.ui_text("text_expression_out") },
	foot_switch = jbox.cv_output{ ui_name = jbox.ui_text("text_foot_switch_out") },
}
for index = 1, 8 do
	cv_outputs["control_" .. index] = jbox.cv_output{ ui_name = jbox.ui_text("text_control_" .. index .. "_out") }
	cv_outputs["switch_" .. index] = jbox.cv_output{ ui_name = jbox.ui_text("text_switch_" .. index .. "_out") }
end
