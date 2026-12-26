#include "save_slots.h"
#include "../world/monster_row.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace {

std::string slotStem(const std::string& dir, int slot) {
	return slot == QUICK_SLOT ? dir + "/quicksave" : std::format("{}/slot{}", dir, slot + 1);
}

SlotInfo slotInfo(const std::string& dir, int slot) {
	SlotInfo info;
	info.slot = slot;
	info.path = slotFile(dir, slot);
	std::string text;
	info.used = readWholeFile(info.path, text);
	info.broken = info.used && !readSaveHead(text, info.head);
	return info;
}

std::string wallClock(std::time_t t) {
	std::tm tm{};
	localtime_r(&t, &tm);
	return std::format(
		"{:04}-{:02}-{:02} {:02}:{:02}",
		tm.tm_year + 1900,
		tm.tm_mon + 1,
		tm.tm_mday,
		tm.tm_hour,
		tm.tm_min
	);
}

} // namespace

std::string savesPath(const char* xdgDataHome, const char* home) {
	constexpr const char* DIR = "magic-sword-rpg/saves";
	if (xdgDataHome != nullptr && *xdgDataHome != '\0')
		return std::string(xdgDataHome) + "/" + DIR;
	if (home != nullptr && *home != '\0')
		return std::string(home) + "/.local/share/" + DIR;
	return "";
}

std::string slotFile(const std::string& dir, int slot) { return slotStem(dir, slot) + ".sav"; }
std::string slotPicture(const std::string& dir, int slot) { return slotStem(dir, slot) + ".png"; }

std::vector<SlotInfo> listSlots(const std::string& dir, bool saving) {
	std::vector<SlotInfo> slots;
	if (saving) {
		for (int i = 0; i < SAVE_SLOTS; i++)
			slots.push_back(slotInfo(dir, i));
		return slots;
	}
	for (int i = 0; i <= QUICK_SLOT; i++)
		if (SlotInfo info = slotInfo(dir, i); info.used)
			slots.push_back(std::move(info));
	std::ranges::stable_sort(slots, [](const SlotInfo& a, const SlotInfo& b) {
		return a.head.savedAt > b.head.savedAt; // a broken one (0) last
	});
	return slots;
}

std::string slotName(const SlotInfo& slot) {
	if (!slot.used)
		return "Empty";
	if (slot.broken)
		return "Can't load";
	return slot.slot == QUICK_SLOT && slot.head.name.empty() ? "Quick save" : slot.head.name;
}

std::string slotPlace(const SaveHead& head) {
	GameTime time{head.minutes};
	return std::format("{}, day {} {}", head.title.empty() ? head.map : head.title, time.day(), time.clockText());
}

std::string slotTimes(const SaveHead& head) {
	const auto minutes = static_cast<long long>(std::max(0.0, head.played) / 60.0);
	return std::format(
		"played {}:{:02}, saved {}",
		minutes / 60,
		minutes % 60,
		wallClock(static_cast<std::time_t>(head.savedAt))
	);
}

std::string defaultSaveName(const std::string& title, std::time_t now) {
	return std::format("{} {}", title, wallClock(now));
}

bool writeFileSafely(const std::string& path, const std::string& text) {
	std::error_code ec;
	if (const fs::path parent = fs::path(path).parent_path(); !parent.empty())
		fs::create_directories(parent, ec);
	const std::string tmp = path + ".tmp";
	{
		std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
		if (!out)
			return false;
		out << text;
		out.flush();
		if (!out) {
			out.close();
			fs::remove(tmp, ec);
			return false;
		}
	}
	fs::rename(tmp, path, ec);
	if (ec) {
		fs::remove(tmp, ec);
		return false;
	}
	return true;
}

bool readWholeFile(const std::string& path, std::string& text) {
	std::ifstream in(path, std::ios::binary);
	if (!in)
		return false;
	std::ostringstream all;
	all << in.rdbuf();
	text = std::move(all).str();
	return true;
}

std::unique_ptr<GameState> loadSaveFile(
	const std::string& path,
	const SaveTables& tables,
	std::vector<std::string>& warnings,
	std::string& error
) {
	std::string text;
	if (!readWholeFile(path, text)) {
		error = "no file " + path;
		return nullptr;
	}
	SaveHead head;
	return readSave(text, tables, head, warnings, error);
}
