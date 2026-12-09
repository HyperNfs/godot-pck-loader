extends SceneTree

func _initialize() -> void:
	call_deferred("_run")

func _run() -> void:
	if OS.get_name() == "PS4":
		push_error("Host-only demo self-test; not running automatic shutdown on console.")
		return
	var demo = load("res://main.tscn").instantiate()
	root.add_child(demo)
	for _frame in range(240):
		await physics_frame
	assert(demo.elapsed > 3.0, "Demo did not keep running")
	assert(demo.contacts > 0, "Rigid body did not collide with floor")
	assert(demo.ball.position.y >= 0.45, "Rigid body fell through floor")
	assert(demo.cube.rotation.length() > 0.1, "Cube animation did not advance")
	assert(demo.camera.position.length() > 8.0, "Camera orbit did not initialize")
	assert("Floor contacts:" in demo.status.text, "HUD was not updated")
	print("PASS: demo scene, animation, camera, real rigid-body collisions, floor and HUD")
	demo.queue_free()
	await process_frame
	quit(0)
