#!/usr/bin/env -S godot --headless -s
extends SceneTree


func _init():
	printraw('"Control"')
	for child in ClassDB.get_inheriters_from_class("Control"):
		printraw('"%s" ' % child)
	quit()
