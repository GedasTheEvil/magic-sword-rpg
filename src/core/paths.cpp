#include "paths.h"
#include <filesystem>
#include <system_error>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace {
fs::path launchDir; // the working directory before enterRootDir(); empty when it did not move

// The running executable's path; empty when unknown. Windows (plan windows-release): wide characters, so a folder
// named outside the code page (Žaidimas) still works.
fs::path exePath() {
#ifdef _WIN32
	std::wstring buffer(MAX_PATH, L'\0');
	for (;;) {
		const DWORD size = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
		if (size == 0)
			return {};
		if (size < buffer.size())
			return fs::path(buffer.substr(0, size));
		buffer.resize(buffer.size() * 2);
	}
#else
	std::error_code error;
	fs::path exe = fs::read_symlink("/proc/self/exe", error);
	return error ? fs::path() : exe;
#endif
}

// The parent of the executable's bin/; empty when it is not in a bin/.
fs::path rootPath() {
	const fs::path exe = exePath();
	if (exe.parent_path().filename() != "bin")
		return {};
	return exe.parent_path().parent_path();
}
} // namespace

std::string Paths::rootDir() { return rootPath().string(); }

void Paths::enterRootDir() {
	const fs::path root = rootPath();
	std::error_code error;
	const fs::path start = fs::current_path(error);
	if (root.empty() || error || fs::equivalent(start, root, error))
		return;
	fs::current_path(root, error);
	if (!error)
		launchDir = start;
}

std::string Paths::fromLaunchDir(const std::string& path) {
	const fs::path p(path);
	if (launchDir.empty() || p.is_absolute() || fs::exists(p))
		return path;
	const fs::path fromStart = launchDir / p;
	return fs::exists(fromStart) ? fromStart.string() : path;
}
