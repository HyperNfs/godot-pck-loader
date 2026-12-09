// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <sys/stat.h>

// Inputs are absolute, lexically normalized paths, not process-cwd-relative names.
inline bool ps4_directory_accessible(const std::string &path, const std::string &root) {
	if (path.empty() || path[0] != '/') {
		return false;
	}
	if (!root.empty() && root != "/" && path != root && path.compare(0, root.size() + 1, root + "/") != 0) {
		return false;
	}
	// shortcut: PS4's compatibility lstat follows links; virtual roots are not a symlink security boundary there.
	struct stat info;
	if (lstat("/", &info) != 0 || !S_ISDIR(info.st_mode)) {
		return false;
	}
	std::string prefix;
	size_t begin = 1;
	while (begin < path.size()) {
		size_t end = path.find('/', begin);
		if (end == std::string::npos) {
			end = path.size();
		}
		std::string part = path.substr(begin, end - begin);
		if (part.empty() || part == "." || part == "..") {
			return false;
		}
		prefix += "/" + part;
		if (lstat(prefix.c_str(), &info) != 0 || !S_ISDIR(info.st_mode)) {
			return false;
		}
		begin = end + 1;
	}
	return true;
}
