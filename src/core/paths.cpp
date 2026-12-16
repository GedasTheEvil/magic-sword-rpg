#include "paths.h"
#include <algorithm>
#include <filesystem>
#include <map>
#include <mutex>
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

namespace {
// A folder's entries by name (the first one met when two share a name: tools/media_check.py forbids that).
struct Index {
	std::map<std::string, std::string, std::less<>> files;
	std::map<std::string, std::string, std::less<>> dirs;
};

const Index& indexOf(const std::string& dir) {
	static std::mutex mutex;
	static std::map<std::string, Index, std::less<>> cache;
	const std::scoped_lock lock(mutex);
	if (const auto it = cache.find(dir); it != cache.end())
		return it->second;
	Index& index = cache[dir];
	std::error_code error;
	std::vector<fs::path> entries;
	for (fs::recursive_directory_iterator it(dir, error), end; !error && it != end; it.increment(error))
		entries.push_back(it->path());
	std::ranges::sort(entries); // the same pick on every system
	for (const fs::path& p : entries) {
		auto& names = fs::is_directory(p, error) ? index.dirs : index.files;
		names.try_emplace(p.filename().string(), p.generic_string());
	}
	return index;
}

std::string lookUp(const std::string& dir, const std::string& name, bool directory) {
	const fs::path rel(name);
	const std::string folder = rel.has_parent_path() ? (fs::path(dir) / rel.parent_path()).generic_string() : dir;
	const Index& index = indexOf(folder);
	const auto& names = directory ? index.dirs : index.files;
	if (const auto it = names.find(rel.filename().string()); it != names.end())
		return it->second;
	return (fs::path(dir) / rel).generic_string();
}
} // namespace

std::string Paths::find(const std::string& dir, const std::string& file) { return lookUp(dir, file, false); }

std::string Paths::findDir(const std::string& dir, const std::string& name) { return lookUp(dir, name, true); }

std::string Paths::modelStem(const std::string& dir, const std::string& model) {
	std::string path = find(dir, model + ".glb");
	if (!fs::exists(path))
		path = find(dir, model + ".md3");
	return path.substr(0, path.size() - 4);
}

std::vector<std::string> Paths::mapDirs(const std::string& dir) {
	std::vector<std::string> maps;
	std::error_code error;
	for (fs::recursive_directory_iterator it(dir, error), end; !error && it != end; it.increment(error))
		if (it->is_directory(error) && (fs::exists(it->path() / "region.map") || fs::exists(it->path() / "indoor.map")))
			maps.push_back(it->path().generic_string());
	std::ranges::sort(maps);
	return maps;
}
