extends Node3D

var xr: XRInterface
var owns_interface := false
var running := false
var anchored := false
var tracking := false
@onready var markers: Node3D = $Markers
@onready var hud: CanvasLayer = $HUD
@onready var status: Label = $HUD/Status

func _ready() -> void:
	# Static world-space markers at different depths; no artificial camera motion.
	marker(Vector3(-0.5, 0, -2), Color(0.9, 0.12, 0.1))
	marker(Vector3(0, 0, -3), Color(0.15, 0.9, 0.25))
	marker(Vector3(0.65, 0, -4), Color(0.15, 0.4, 1.0))
	report("Preparing the first display frame before native PSVR startup.")
	# Godot creates the real Vulkan swapchain lazily, during the first TV draw.
	RenderingServer.frame_post_draw.connect(start_vr, CONNECT_ONE_SHOT)

func marker(at: Vector3, color: Color) -> void:
	var box := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = Vector3.ONE * 0.25
	var material := StandardMaterial3D.new()
	material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	material.albedo_color = color
	mesh.material = material
	box.mesh = mesh
	box.position = at
	markers.add_child(box)

func report(message: String) -> void:
	status.text = "PSVR STEREO DEMO\n\n%s\n\nCross / Enter: start or retry\nCircle / Escape: stop VR" % message
	print("PSVR DEMO: ", message)

func start_vr() -> void:
	if running or owns_interface:
		return
	xr = XRServer.find_interface("PSVR")
	if xr == null:
		report("Native PSVR XR interface is not registered. No headset output is active.")
		return
	if XRServer.primary_interface != null or xr.is_initialized():
		report("An XR session is already in use; it was not changed.")
		return
	if (xr.get_capabilities() & XRInterface.XR_STEREO) == 0:
		report("Native PSVR interface does not support stereo. VR was not started.")
		return

	# Retain ownership even on failed initialization so rollback can be retried.
	owns_interface = true
	if not xr.initialize():
		if stop_vr():
			report("Native PSVR startup failed; VR is off. Check the native log.")
		return
	if xr.get_view_count() != 2:
		if stop_vr():
			report("Native PSVR did not provide two eye views. VR was stopped.")
		return

	XRServer.primary_interface = xr
	get_viewport().use_xr = true
	running = true
	anchored = false
	hud.visible = false
	report("VR started; waiting for native head tracking. Red is left, green is centre, blue is right.")

func stop_vr() -> bool:
	if RenderingServer.frame_post_draw.is_connected(start_vr):
		RenderingServer.frame_post_draw.disconnect(start_vr)
	if owns_interface:
		running = false
		tracking = false
		markers.visible = false
		# Native shutdown must finish using eye textures before the viewport releases them.
		xr.uninitialize()
		if xr.is_initialized():
			report("Native VR shutdown is incomplete. Ownership retained; press Circle to retry.")
			return false
		if XRServer.primary_interface == xr:
			XRServer.primary_interface = null
		owns_interface = false
	else:
		return true
	get_viewport().use_xr = false
	running = false
	tracking = false
	anchored = false
	markers.visible = false
	hud.visible = true
	report("VR stopped.")
	return true

func _process(_delta: float) -> void:
	if not running:
		return
	if not xr.is_initialized() or XRServer.primary_interface != xr:
		stop_vr()
		return
	var tracked := xr.get_tracking_status() == XRInterface.XR_NORMAL_TRACKING
	if tracked and not anchored:
		# Anchor once using the real initial head pose; never invent IPD or FoV.
		markers.transform = $Origin.transform * XRServer.get_hmd_transform()
		anchored = true
	if tracking != tracked:
		tracking = tracked
		markers.visible = tracked
		print("PSVR DEMO: ", "tracking acquired" if tracked else "tracking lost; scene blacked out")

func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("ui_accept"):
		start_vr()
	elif event.is_action_pressed("ui_cancel"):
		stop_vr()

func _exit_tree() -> void:
	stop_vr()
