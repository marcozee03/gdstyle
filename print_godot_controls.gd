#!/usr/bin/env -S godot --headless -s
extends SceneTree


func _init():
	var frontier: PackedStringArray = ["Control"]
	while !frontier.is_empty():
		var control: String = frontier[frontier.size() - 1]
		frontier.remove_at(frontier.size() - 1)
		printraw("\"%s\" " % control)
		frontier.append_array(ClassDB.get_inheriters_from_class(control))
	quit()
