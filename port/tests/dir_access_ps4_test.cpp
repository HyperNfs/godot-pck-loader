#include "../engine/ps4/dir_access_ps4.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <unistd.h>

int main() {
	namespace fs = std::filesystem;
	const auto cwd = fs::current_path();
	const auto base = fs::canonical(fs::temp_directory_path()) / ("ps4-dir-test-" + std::to_string(getpid()));
	assert(!fs::exists(base));
	fs::create_directories(base / "root/child/曲");
	fs::create_directory(base / "root-sibling");
	std::ofstream(base / "root/file") << "not a directory";
	fs::create_directory_symlink(base / "root-sibling", base / "root/escape");
	const auto root = (base / "root").string();
	assert(ps4_directory_accessible(root, root));
	assert(ps4_directory_accessible(root + "/child", root));
	assert(ps4_directory_accessible(root + "/child/曲", root));
	assert(!ps4_directory_accessible(root + "/missing", root));
	assert(!ps4_directory_accessible(root + "/file", root));
	assert(!ps4_directory_accessible(root + "-sibling", root));
	assert(!ps4_directory_accessible(root + "/../root-sibling", root));
	assert(!ps4_directory_accessible(root + "/escape", root));
	assert(!ps4_directory_accessible("relative/path", root));
	assert(!ps4_directory_accessible("", root));
	assert(ps4_directory_accessible((base / "root-sibling").string(), ""));
	assert(fs::current_path() == cwd);
	fs::remove_all(base);
	puts("PASS: PS4 directory validation, UTF-8, missing/file paths, root boundary, symlink rejection; no process chdir");
}
