class_name PS4RuntimeTest
extends SceneTree

# Hardware diagnostic, not a replacement game. Run with --script and the game PCK.
func _initialize() -> void:
	call_deferred("_run")

func _check(condition: bool, description: String) -> bool:
	if not condition:
		push_error("PS4 runtime self-test failed: " + description)
		print("Diagnostic stopped; automatic process exit is disabled pending the lifecycle fix.")
	return condition

func _run() -> void:
	if OS.get_name() != "PS4":
		print("SKIP: PS4 runtime self-test requires console hardware")
		quit(77)
		return
	if not _check(DisplayServer.get_name().to_lower() == "ps4", "native display driver"):
		return
	var device := RenderingServer.get_rendering_device()
	if not _check(device != null, "Vulkan rendering device"):
		return
	if not _check(not device.get_device_name().is_empty(), "physical device name"):
		return
	for delay_usec in [0, 2_000, 20_000]:
		var before := Time.get_ticks_usec()
		OS.delay_usec(delay_usec)
		if not _check(Time.get_ticks_usec() - before >= delay_usec, "native microsecond sleep"):
			return

	var scene := Node3D.new()
	var camera := Camera3D.new()
	camera.current = true
	scene.add_child(camera)
	var mesh := MeshInstance3D.new()
	mesh.mesh = BoxMesh.new()
	mesh.position.z = -3.0
	var material := StandardMaterial3D.new()
	material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	material.albedo_color = Color.RED
	mesh.material_override = material
	scene.add_child(mesh)
	root.add_child(scene)
	for _frame in range(3):
		await process_frame
	var image := root.get_texture().get_image()
	if not _check(image != null and not image.is_empty(), "GPU framebuffer readback"):
		return
	var center := image.get_pixel(image.get_width() >> 1, image.get_height() >> 1)
	if not _check(center.r > 0.8 and center.g < 0.2 and center.b < 0.2, "rendered 3D material"):
		return
	print("PASS: PS4 native timing and Vulkan 3D draw/readback on ", device.get_device_name())
	print("Cube test complete. Staying open; automatic process exit is disabled pending the lifecycle fix.")
