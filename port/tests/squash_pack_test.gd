extends SceneTree

var scene: Node
var player: CharacterBody3D
var initial_x: float
var frame := 0
var jumped := false
var spawned := false

func _initialize() -> void:
	call_deferred("start_test")

func start_test() -> void:
	assert(ProjectSettings.get_setting("rendering/renderer/rendering_method") == "mobile")
	assert(ProjectSettings.get_setting("autoload/MusicPlayer") == "*res://MusicPlayer.tscn")
	assert(get_root().has_node("MusicPlayer"))
	assert(get_root().get_node("MusicPlayer").stream.get_length() > 1.0)
	assert(InputMap.has_action("move_right") and InputMap.has_action("jump"))
	var stick_binding := false
	for event in InputMap.action_get_events("move_right"):
		if event is InputEventJoypadMotion and event.axis == JOY_AXIS_LEFT_X:
			stick_binding = true
	assert(stick_binding)
	var packed := load("res://Main.tscn") as PackedScene
	assert(packed != null)
	scene = packed.instantiate()
	get_root().add_child(scene)
	current_scene = scene
	scene.get_node("MobTimer").stop()
	player = scene.get_node("Player")
	initial_x = player.position.x

func _physics_process(_delta: float) -> bool:
	if scene == null:
		return false
	frame += 1
	if frame == 30:
		assert(player.is_on_floor())
		Input.action_press("move_right")
		Input.action_press("jump")
	elif frame > 30 and frame < 70:
		jumped = jumped or player.position.y > 0.5
	elif frame == 70:
		Input.action_release("move_right")
		Input.action_release("jump")
		assert(player.position.x > initial_x + 0.2)
		assert(jumped)
		player.position = Vector3(0, 0.1, 0)
		player.velocity = Vector3.ZERO
	elif frame == 100:
		scene.call("_on_mob_timer_timeout")
		assert(get_nodes_in_group("mob").size() == 1)
		spawned = true
	elif frame == 110:
		assert(spawned)
		for mob in get_nodes_in_group("mob"):
			mob.queue_free()
		player.call("die")
		assert(scene.get_node("UserInterface/Retry").visible)
	elif frame == 115:
		call_deferred("finish_test")
	return false

func finish_test() -> void:
	scene.queue_free()
	scene = null
	player = null
	get_root().get_node("MusicPlayer").queue_free()
	await process_frame
	await process_frame
	print("SQUASH_PACK_TEST PASS: packed scene, autoload, Vorbis, stick binding, physics, movement, jump, spawn and loss UI")
	quit(0)
