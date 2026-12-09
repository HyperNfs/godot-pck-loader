extends XROrigin3D
# BodyLink tracking rig: one tracked head, two tracked PS Move wands, one simple avatar.
#
# Data path on PS4 (all inside the engine, see vendor/psvr/xr_interface_psvr.cpp):
#   sceVrTrackerGetResult -> XRServer tracker "head" / "left_hand" / "right_hand"
#   -> XRCamera3D / XRController3D transforms -> this scene.
# Nothing here talks to the PS4 SDK directly, which is why the same scene also runs on a
# desktop with OpenXR.

var _camera: XRCamera3D
var _left: XRController3D
var _right: XRController3D
var _avatar: Node3D
var _hud: Label3D
var _head_live_logged := false
var _hand_live := {"left": false, "right": false}
var _frames := 0
var _rate_window := 0.0
var _rate := 0.0
var _hud_window := 0.0

func _ready() -> void:
	_build_avatar()
	_build_hands()
	_build_hud()
	print("BodyLink: rig ready; waiting for tracker data")

func _process(delta: float) -> void:
	_frames += 1
	_rate_window += delta
	if _rate_window >= 0.5:
		_rate = _frames / _rate_window
		_frames = 0
		_rate_window = 0.0

	var head_ok := _pose_valid(&"head")
	if head_ok and not _head_live_logged:
		_head_live_logged = true
		print("BodyLink: head tracking live (interface=%s)" % _interface_name())

	_note_hand("left", _left)
	_note_hand("right", _right)
	_face_body(delta)

	_hud_window += delta
	if _hud_window >= 0.2:
		_hud_window = 0.0
		_update_hud(head_ok)

func _interface_name() -> String:
	var xr := XRServer.primary_interface
	return xr.get_name() if xr != null else "none"

# --- construction -----------------------------------------------------------

func _build_avatar() -> void:
	_avatar = Node3D.new()
	_avatar.name = "Avatar"
	add_child(_avatar)

	var torso := MeshInstance3D.new()
	var capsule := CapsuleMesh.new()
	capsule.radius = 0.20
	capsule.height = 0.95
	torso.mesh = capsule
	torso.position = Vector3(0, 0.78, 0)
	torso.material_override = _material(Color(0.30, 0.48, 0.82))
	_avatar.add_child(torso)

	var neck := MeshInstance3D.new()
	var neck_mesh := CylinderMesh.new()
	neck_mesh.top_radius = 0.055
	neck_mesh.bottom_radius = 0.075
	neck_mesh.height = 0.12
	neck.mesh = neck_mesh
	neck.position = Vector3(0, 1.30, 0)
	neck.material_override = _material(Color(0.86, 0.72, 0.62))
	_avatar.add_child(neck)

	_camera = XRCamera3D.new()
	_camera.name = "Head"
	_camera.current = true
	add_child(_camera)

	# Head mesh sits 0.12 m behind the camera plane: outside the near plane, so it never
	# blocks the view, but the avatar still has a head for mirror/spectator rendering.
	var skull := MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = 0.105
	sphere.height = 0.21
	skull.mesh = sphere
	skull.position = Vector3(0, 0.02, 0.12)
	skull.material_override = _material(Color(0.86, 0.72, 0.62))
	_camera.add_child(skull)

func _build_hands() -> void:
	_left = _make_controller("LeftHand", &"left_hand", Color(0.25, 0.75, 0.45))
	_right = _make_controller("RightHand", &"right_hand", Color(0.85, 0.45, 0.25))

func _make_controller(node_name: String, tracker: StringName, tint: Color) -> XRController3D:
	var controller := XRController3D.new()
	controller.name = node_name
	controller.tracker = tracker
	add_child(controller)

	var grip := MeshInstance3D.new()
	var ball := SphereMesh.new()
	ball.radius = 0.035
	ball.height = 0.07
	grip.mesh = ball
	grip.material_override = _material(tint)
	controller.add_child(grip)

	# Move wand points along -Z; seeing it turn is the proof that rotation (not only
	# position) is reaching the scene.
	var wand := MeshInstance3D.new()
	var rod := CylinderMesh.new()
	rod.top_radius = 0.016
	rod.bottom_radius = 0.022
	rod.height = 0.19
	wand.mesh = rod
	wand.rotate_object_local(Vector3.RIGHT, -PI * 0.5)
	wand.position = Vector3(0, 0, -0.10)
	wand.material_override = _material(tint.darkened(0.35))
	controller.add_child(wand)
	return controller

func _build_hud() -> void:
	_hud = Label3D.new()
	_hud.name = "HUD"
	_hud.text = "BodyLink"
	_hud.font_size = 40
	_hud.pixel_size = 0.0012
	_hud.modulate = Color(1, 1, 1, 0.9)
	_hud.no_depth_test = true
	_hud.position = Vector3(0, -0.32, -0.9)
	_camera.add_child(_hud)

func _material(color: Color) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.roughness = 0.7
	return material

# --- tracking helpers -------------------------------------------------------

func _pose_valid(tracker_name: StringName) -> bool:
	var tracker := XRServer.get_tracker(tracker_name)
	if tracker == null:
		return false
	var pose: XRPose = tracker.get_pose(&"default")
	return pose.has_tracking_data and pose.basis.determinant() != 0.0 \
		and is_finite(pose.origin.x) and is_finite(pose.origin.y) and is_finite(pose.origin.z)

func _note_hand(side: String, controller: XRController3D) -> void:
	var ok := controller.get_is_active() and _pose_valid(controller.tracker)
	if ok and not _hand_live[side]:
		_hand_live[side] = true
		print("BodyLink: %s hand tracking live" % side)
	elif not ok and _hand_live[side]:
		_hand_live[side] = false
		print("BodyLink: %s hand tracking lost" % side)

func _face_body(delta: float) -> void:
	# Keep the avatar's shoulders under the head without rotating the tracking space.
	var forward := -_camera.global_transform.basis.z
	var yaw := atan2(-forward.x, -forward.z)
	_avatar.rotation.y = lerp_angle(_avatar.rotation.y, yaw, clampf(delta * 6.0, 0.0, 1.0))

func _update_hud(head_ok: bool) -> void:
	var trigger := []
	for side in [_left, _right]:
		var value := 0.0
		if side.get_is_active():
			value = side.get_float(&"trigger")
		trigger.append(value)
	_hud.text = "%s  %.0f fps\nhead %s\nL %s  R %s\ntrigger %.2f / %.2f" % [
		_interface_name(),
		_rate,
		"tracked" if head_ok else "waiting",
		"tracked" if _hand_live["left"] else "-",
		"tracked" if _hand_live["right"] else "-",
		trigger[0], trigger[1],
	]
