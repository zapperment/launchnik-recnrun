format_version = "1.0"

rtc_bindings = {
	{ source = "/environment/system_sample_rate", dest = "/global_rtc/init_instance" },
}

global_rtc = {
	init_instance = function(source_property_path, new_value)
		local sample_rate = jbox.load_property("/environment/system_sample_rate")
		local new_no = jbox.make_native_object_rw("Instance", { sample_rate })
		jbox.store_property("/custom_properties/instance", new_no)
	end,
}

local notify = {
	"/note_states/*",
	"/transport/pattern_index",
	"/transport/playing",
	"/transport/request_run",
	"/transport/request_stop",
	"/environment/player_bypassed",
	"/custom_properties/on",
	"/custom_properties/run",
	"/custom_properties/rec",
	"/custom_properties/pattern_clicks",
	"/custom_properties/undo",
}

-- The kept patterns and their controllers: a change is a keep, an undo or a
-- patch being loaded.
for pattern = 1, 8 do
	table.insert(notify, "/custom_properties/pattern_" .. pattern)
	table.insert(notify, "/custom_properties/controllers_" .. pattern)
end
-- Controls and switches through Remote.
for index = 1, 8 do
	table.insert(notify, "/custom_properties/control_" .. index)
	table.insert(notify, "/custom_properties/switch_" .. index)
end

rt_input_setup = {
	notify = notify,
}

sample_rate_setup = {
	native = {
		22050,
		44100,
		48000,
		88200,
		96000,
		192000,
	},
}
