extends SceneTree

# Run with Godot 4.3: --headless --xr-mode off --path . --script port/tests/logging_test.gd
func _initialize() -> void:
	_run.call_deferred()

func _run() -> void:
	if not ProjectSettings.get_setting("debug/file_logging/enable_file_logging", false):
		push_error("Logging self-test: file logging is disabled")
		quit(1)
		return
	const LOG_PATH := "user://logs/opensaber.log"
	if ProjectSettings.get_setting("debug/file_logging/log_path", "") != LOG_PATH:
		push_error("Logging self-test: unexpected log path")
		quit(1)
		return
	const STDOUT_MARKER := "OPENSABER_LOG_STDOUT_SELFTEST"
	const WARNING_MARKER := "OPENSABER_LOG_WARNING_SELFTEST"
	const VR_MARKER := "OPENSABER_VR_LOG_SELFTEST"
	var vr_logger := root.get_node_or_null("vr")
	if vr_logger == null:
		push_error("Logging self-test: VR autoload did not start")
		quit(1)
		return
	vr_logger.call("log_info", VR_MARKER)
	print(STDOUT_MARKER)
	push_warning(WARNING_MARKER) # Godot flushes the file logger when logging a warning/error.
	var log_file := FileAccess.open(LOG_PATH, FileAccess.READ)
	if log_file == null:
		push_error("Logging self-test: cannot read log: %s" % error_string(FileAccess.get_open_error()))
		quit(1)
		return
	var contents := log_file.get_as_text()
	log_file.close()
	if not contents.contains(STDOUT_MARKER) or not contents.contains(WARNING_MARKER) or not contents.contains(VR_MARKER):
		push_error("Logging self-test: stdout, warning or existing VR logger was not captured")
		quit(1)
		return
	print("Logging self-test passed: " + ProjectSettings.globalize_path(LOG_PATH))
	quit(0)
