extends SceneTree

# Test fixture only: never exported with the demo and never presented as hardware tracking.
class FakePSVR extends XRInterfaceExtension:
	var started := false
	var init_ok := true
	var partial_init := false
	var stop_ok := true
	var interface_name: StringName = &"PSVR"
	var viewport_during_stop: Array[bool] = []
	var starts := 0
	var stops := 0
	var views := 2
	var caps := XRInterface.XR_STEREO | XRInterface.XR_VR
	var tracking_status := XRInterface.XR_NORMAL_TRACKING
	var head_pose := Transform3D(Basis(Vector3.UP, 0.2), Vector3(1, 1.4, 0))

	func _get_name() -> StringName:
		return interface_name
	func _get_capabilities() -> int:
		return caps
	func _is_initialized() -> bool:
		return started
	func _initialize() -> bool:
		starts += 1
		started = init_ok or partial_init
		return init_ok
	func _uninitialize() -> void:
		stops += 1
		viewport_during_stop.append((Engine.get_main_loop() as SceneTree).root.use_xr)
		if stop_ok:
			started = false
	func _get_view_count() -> int:
		return views
	func _get_render_target_size() -> Vector2:
		return Vector2(960, 1080)
	func _get_tracking_status() -> XRInterface.TrackingStatus:
		return tracking_status
	func _get_camera_transform() -> Transform3D:
		return head_pose
	func _pre_draw_viewport(_target: RID) -> bool:
		return false

func _initialize() -> void:
	call_deferred("run_test")

func mount() -> Node3D:
	var scene := load("res://main.tscn").instantiate() as Node3D
	root.add_child(scene)
	assert(not scene.running and not scene.owns_interface)
	RenderingServer.force_draw()
	return scene

func drop(scene: Node3D) -> void:
	scene.queue_free()
	await process_frame

func press(action: StringName) -> void:
	var event := InputEventAction.new()
	event.action = action
	event.pressed = true
	root.push_input(event)
	event = InputEventAction.new()
	event.action = action
	event.pressed = false
	root.push_input(event)

func run_test() -> void:
	assert(ProjectSettings.get_setting("xr/shaders/enabled"))
	assert(XRServer.find_interface("PSVR") == null)
	var scene := mount()
	assert("not registered" in scene.status.text)
	assert(not scene.running and not root.use_xr)
	assert(not scene.markers.visible)
	assert(scene.get_node("Origin/Camera") is XRCamera3D)
	assert(scene.markers.get_child_count() == 3)
	await drop(scene)

	var fake := FakePSVR.new()
	XRServer.add_interface(fake)
	var cancelled := load("res://main.tscn").instantiate() as Node3D
	root.add_child(cancelled)
	assert(fake.starts == 0)
	assert(cancelled.stop_vr())
	RenderingServer.force_draw()
	assert(fake.starts == 0 and not cancelled.running)
	await drop(cancelled)
	fake.caps = XRInterface.XR_MONO
	scene = mount()
	assert("does not support stereo" in scene.status.text)
	assert(fake.starts == 0 and not root.use_xr)
	await drop(scene)

	fake.caps = XRInterface.XR_STEREO | XRInterface.XR_VR
	fake.init_ok = false
	scene = mount()
	assert("startup failed" in scene.status.text)
	assert(fake.starts == 1 and fake.stops == 1)
	assert(not scene.owns_interface and not root.use_xr)
	await drop(scene)

	fake.init_ok = true
	fake.views = 1
	scene = mount()
	assert("two eye views" in scene.status.text)
	assert(not scene.owns_interface and not fake.started)
	assert(not root.use_xr)
	await drop(scene)

	fake.views = 2
	var other := FakePSVR.new()
	other.interface_name = &"Other"
	other.started = true
	XRServer.add_interface(other)
	XRServer.primary_interface = other
	scene = mount()
	assert("already in use" in scene.status.text)
	await drop(scene)
	assert(XRServer.primary_interface == other and other.started and other.stops == 0)
	XRServer.primary_interface = null
	XRServer.remove_interface(other)

	fake.init_ok = false
	fake.partial_init = true
	fake.stop_ok = false
	scene = mount()
	assert(scene.owns_interface and not scene.running and not root.use_xr)
	assert("shutdown is incomplete" in scene.status.text)
	var attempts := fake.starts
	scene.start_vr()
	assert(fake.starts == attempts)
	fake.stop_ok = true
	assert(scene.stop_vr() and not fake.started and not scene.owns_interface)
	await drop(scene)
	fake.partial_init = false
	fake.init_ok = true

	fake.started = true
	var starts_before := fake.starts
	var stops_before := fake.stops
	scene = mount()
	assert("already in use" in scene.status.text)
	await drop(scene)
	assert(fake.started and fake.starts == starts_before and fake.stops == stops_before)
	fake.started = false

	fake.tracking_status = XRInterface.XR_NOT_TRACKING
	scene = mount()
	assert(scene.running and scene.owns_interface and root.use_xr)
	assert(XRServer.primary_interface == fake)
	assert(not scene.markers.visible and not scene.hud.visible)
	scene._process(0.0)
	assert(not scene.anchored)
	fake.tracking_status = XRInterface.XR_NORMAL_TRACKING
	scene._process(0.0)
	assert(scene.markers.visible and scene.anchored)
	assert(scene.markers.transform.is_equal_approx(fake.head_pose))
	var anchor: Transform3D = scene.markers.transform
	fake.head_pose.origin.x += 0.1
	scene._process(0.0)
	assert(scene.markers.transform.is_equal_approx(anchor))
	fake.tracking_status = XRInterface.XR_NOT_TRACKING
	scene._process(0.0)
	assert(not scene.markers.visible)
	fake.tracking_status = XRInterface.XR_NORMAL_TRACKING
	scene._process(0.0)
	assert(scene.markers.visible and scene.markers.transform.is_equal_approx(anchor))

	# Actual XRController3D nodes follow measured default poses, not the head/markers.
	var left := scene.get_node("Origin/LeftHand") as XRController3D
	var right := scene.get_node("Origin/RightHand") as XRController3D
	assert(not left.visible and not right.visible)
	var hands: Array[XRPositionalTracker] = []
	for hand_name in [&"left_hand", &"right_hand"]:
		var hand := XRPositionalTracker.new()
		hand.type = XRServer.TRACKER_CONTROLLER
		hand.name = hand_name
		XRServer.add_tracker(hand)
		hands.append(hand)
	var left_pose := Transform3D(Basis(Vector3.UP, 0.5), Vector3(-0.3, 1.1, -0.7))
	var right_pose := Transform3D(Basis(Vector3.RIGHT, 0.2), Vector3(0.3, 1.0, -0.6))
	hands[0].set_pose(&"default", left_pose, Vector3.ZERO, Vector3.ZERO, XRPose.XR_TRACKING_CONFIDENCE_HIGH)
	hands[1].set_pose(&"default", right_pose, Vector3.ZERO, Vector3.ZERO, XRPose.XR_TRACKING_CONFIDENCE_HIGH)
	assert(left.visible and right.visible and left.get_has_tracking_data() and right.get_has_tracking_data())
	assert(left.transform.is_equal_approx(left_pose) and right.transform.is_equal_approx(right_pose))
	# Handle geometry goes behind the tracked point in local space, including when rotated.
	for hand in [left, right]:
		var marker := hand.get_node("Marker") as MeshInstance3D
		var box := marker.mesh as BoxMesh
		var half_length := box.size.z * 0.5
		assert((marker.transform * Vector3(0, 0, -half_length)).is_equal_approx(Vector3.ZERO))
		assert((marker.global_transform * Vector3(0, 0, -half_length)).is_equal_approx(hand.global_position))
		assert((marker.global_transform * Vector3(0, 0, half_length)).is_equal_approx(hand.global_transform * Vector3(0, 0, box.size.z)))
	hands[0].invalidate_pose(&"default")
	assert(not left.visible and right.visible and not left.get_has_tracking_data())
	hands[0].set_pose(&"default", left_pose, Vector3.ZERO, Vector3.ZERO, XRPose.XR_TRACKING_CONFIDENCE_HIGH)
	assert(left.visible and left.get_has_tracking_data())
	for hand in hands:
		XRServer.remove_tracker(hand)
	assert(not left.visible and not right.visible)

	fake.stop_ok = false
	press(&"ui_cancel")
	assert(scene.owns_interface and root.use_xr and fake.started)
	assert(fake.viewport_during_stop.back())
	assert(not scene.running and not scene.markers.visible)
	assert("shutdown is incomplete" in scene.status.text)
	fake.stop_ok = true
	press(&"ui_cancel")
	assert(not scene.owns_interface and not root.use_xr and not fake.started)
	assert(fake.viewport_during_stop.back())
	assert(XRServer.primary_interface == null and scene.hud.visible)
	press(&"ui_accept")
	assert(scene.running and root.use_xr)
	await drop(scene)
	assert(not root.use_xr and not fake.started and XRServer.primary_interface == null)
	XRServer.remove_interface(fake)
	print("VR_DEMO_TEST PASS: first-draw gating/cancel, missing/busy/failed/mono backends, stereo viewport, pose anchor, tracking loss, two Move poses/handle alignment/loss/reconnect, shutdown retry, input and exit cleanup")
	quit(0)
