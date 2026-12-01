format_version = "1.0"

texts = {
	["text_on"] = "On",
	["text_on_short"] = "On",
	["text_on_shortest"] = "On",
	["text_run"] = "Run",
	["text_run_short"] = "Run",
	["text_run_shortest"] = "Run",
	["text_rec"] = "Rec",
	["text_off_value"] = "Off",
	["text_on_value"] = "On",
	["text_pattern_light_frame"] = "Pattern Light",
	["text_run_light_frame"] = "Run Light",
	["text_rec_light_frame"] = "Rec Light",
	["text_select_pattern"] = "Select Pattern",
	["text_keep_recording"] = "Keep Recording",
	["text_unkept"] = "Unkept Patterns",
	["text_pattern_1"] = "Pattern 1",
	["text_pattern_2"] = "Pattern 2",
	["text_pattern_3"] = "Pattern 3",
	["text_pattern_4"] = "Pattern 4",
	["text_pattern_5"] = "Pattern 5",
	["text_pattern_6"] = "Pattern 6",
	["text_pattern_7"] = "Pattern 7",
	["text_pattern_8"] = "Pattern 8",
	["text_live_gate_in"] = "Live Gate In",
	["text_live_note_in"] = "Live Note In",
	["text_live_control_in"] = "Live Control In",
	["text_pitch_bend_out"] = "Pitch Bend Out",
	["text_mod_wheel_out"] = "Mod Wheel Out",
	["text_channel_aftertouch_out"] = "Channel AT Out",
	["text_sustain_out"] = "Sustain Out",
	["text_expression_out"] = "Expression Out",
	["text_foot_switch_out"] = "Foot Switch Out",
}

for index = 1, 8 do
	texts["text_controllers_" .. index] = "Pattern " .. index .. " Controllers"
	texts["text_control_" .. index] = "Control " .. index
	texts["text_control_" .. index .. "_short"] = "Ctrl " .. index
	texts["text_control_" .. index .. "_shortest"] = "C" .. index
	texts["text_control_" .. index .. "_out"] = "Control " .. index .. " Out"
	texts["text_switch_" .. index] = "Switch " .. index
	texts["text_switch_" .. index .. "_short"] = "Swtch " .. index
	texts["text_switch_" .. index .. "_shortest"] = "S" .. index
	texts["text_switch_" .. index .. "_out"] = "Switch " .. index .. " Out"
end
