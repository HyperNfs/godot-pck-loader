extends SceneTree

# Run against the exported PCK, without mounting the source tree.
func _initialize() -> void:
	_run.call_deferred()

func _run() -> void:
	const SONG_DIR := "res://game/data/maps/Songs/TheFatRat_Timelapse/"
	var parser: Script = load("res://game/Map.gd")
	var info: RefCounted = parser.call("load_map_info", SONG_DIR)
	if info == null or info.get("difficulty_beatmaps").is_empty():
		push_error("Song pack self-test: original song metadata/difficulties missing")
		quit(1)
		return
	var chart: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(SONG_DIR + "EasyStandard.dat"))
	if not parser.call("load_beatmap", info, info.get("difficulty_beatmaps")[0], chart):
		push_error("Song pack self-test: original beatmap parser failed")
		quit(1)
		return
	if parser.get("note_stack").size() != 180 or parser.get("obstacle_stack").size() != 33:
		push_error("Song pack self-test: original note/obstacle counts changed")
		quit(1)
		return
	var audio := AudioStreamOggVorbis.load_from_file(SONG_DIR + info.get("song_filename"))
	if audio == null or audio.get_length() <= 0:
		push_error("Song pack self-test: original .egg audio was not included/readable")
		quit(1)
		return
	if not ResourceLoader.exists("res://game/BeepSaber_Game.tscn") or not ResourceLoader.exists("res://game/sabers/default/default_saber.tscn"):
		push_error("Song pack self-test: original game/saber scenes missing")
		quit(1)
		return
	print("Song pack self-test passed: original parser, 180 notes, 33 obstacles, .egg audio, original game/saber scenes")
	quit(0)
