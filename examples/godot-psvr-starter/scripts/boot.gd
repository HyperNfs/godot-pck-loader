extends Node
# BodyLink entry point.
#
# On PS4 the native PSVR backend cannot take over scanout until the engine has drawn
# one ordinary TV frame (the Mesa WSI leases the VideoOut handle between frames), so the
# first thing we do is wait for RenderingServer.frame_post_draw. Skipping this await is
# what makes a "PSVR interface not available" failure look like a tracking bug.

const RIG := preload("res://scripts/bodylink_rig.gd")

func _ready() -> void:
	await RenderingServer.frame_post_draw

	var picked := _pick_interface()
	if picked == "":
		push_error("BodyLink: no XR interface. On PS4 this means Vulkan + single-threaded "
			+ "rendering + xr/shaders/enabled were not all satisfied.")
		return

	var xr := XRServer.find_interface(picked)
	if xr == null or not xr.initialize():
		push_error("BodyLink: %s failed to initialize." % picked)
		return

	get_viewport().use_xr = true
	var rig := RIG.new()
	rig.name = "BodyLink"
	get_tree().root.add_child(rig)
	print("BodyLink: interface=%s runtime=%s" % [picked, xr.get_name()])
	queue_free()

# Console first: the editor on a PC still works because OpenXR is the fallback.
func _pick_interface() -> String:
	for candidate in ["PSVR", "OpenXR"]:
		if XRServer.find_interface(candidate) != null:
			return candidate
	return ""
