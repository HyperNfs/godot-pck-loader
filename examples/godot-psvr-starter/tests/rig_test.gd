extends SceneTree
# Headless structural test: proves the rig builds without XR hardware.
# Run: godot --headless --path starter --script res://tests/rig_test.gd

func _init() -> void:
	var rig = preload("res://scripts/bodylink_rig.gd").new()
	root.add_child(rig)
	await process_frame

	var head := rig.get_node_or_null("Head")
	var left := rig.get_node_or_null("LeftHand")
	var right := rig.get_node_or_null("RightHand")
	assert(head is XRCamera3D, "head must be an XRCamera3D")
	assert(left is XRController3D and left.tracker == &"left_hand", "left hand tracker")
	assert(right is XRController3D and right.tracker == &"right_hand", "right hand tracker")
	assert(rig.get_node_or_null("Avatar") != null, "avatar root")
	assert(head.get_node_or_null("HUD") != null, "HUD is parented to the head")
	print("BODYLINK_RIG_TEST PASS: head + left_hand + right_hand + avatar + HUD")
	quit(0)
