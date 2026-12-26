#include "saves.h"
#include "scenario.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include "../render/gl/gl_includes.h"
#include "../rules/save_slots.h"
#include "../world/links.h"
#include "../../external/stb/stb_image_write.h"
#include "../world/monster_row.h"
#include <SDL3/SDL_timer.h>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <filesystem>

std::string SavesDir() {
	if (Scenario::running())
		return Scenario::outDir() + "/saves";
	return savesPath(std::getenv("XDG_DATA_HOME"), std::getenv("HOME"));
}

SavePicture GrabSavePicture(int w, int h) {
	SavePicture picture;
	if (w <= 0 || h <= 0)
		return picture;
	std::vector<unsigned char> frame(static_cast<size_t>(w) * static_cast<size_t>(h) * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, frame.data());
	// The middle 16:9 of the frame, each picture pixel the mean of the frame pixels under it.
	constexpr int W = SavePicture::WIDTH, H = SavePicture::HEIGHT;
	const int cutW = std::min(w, h * 16 / 9), cutH = std::min(h, w * 9 / 16);
	const int x0 = (w - cutW) / 2, y0 = (h - cutH) / 2;
	picture.rgb.resize(static_cast<size_t>(W) * H * 3);
	for (int py = 0; py < H; py++)
		for (int px = 0; px < W; px++) {
			const int fx0 = x0 + px * cutW / W, fx1 = std::max(fx0 + 1, x0 + (px + 1) * cutW / W);
			// GL's rows go up: the picture's top row is the frame's top.
			const int fy1 = y0 + cutH - py * cutH / H, fy0 = std::min(fy1 - 1, y0 + cutH - (py + 1) * cutH / H);
			std::array<int, 3> sum{};
			int n = 0;
			for (int fy = fy0; fy < fy1; fy++)
				for (int fx = fx0; fx < fx1; fx++, n++)
					for (size_t c = 0; c < 3; c++)
						sum[c] +=
							frame[(static_cast<size_t>(fy) * static_cast<size_t>(w) + static_cast<size_t>(fx)) * 3 + c];
			for (size_t c = 0; c < 3; c++)
				picture.rgb[(static_cast<size_t>(py) * W + static_cast<size_t>(px)) * 3 + c] =
					static_cast<unsigned char>(sum[c] / std::max(n, 1));
		}
	return picture;
}

bool WriteSaveGame(
	const GameState& game,
	const World& world,
	int slot,
	const std::string& name,
	const SavePicture& picture
) {
	const std::string dir = SavesDir();
	if (dir.empty()) {
		LOG_ERROR("save", "no saves folder: neither XDG_DATA_HOME nor HOME is set");
		return false;
	}
	SaveHead head;
	head.name = name;
	head.map = mapName(game.mapDir);
	head.title = common(world).header.name.value;
	head.savedAt = std::time(nullptr);
	head.played = game.played;
	head.minutes = game.time.minutes;
	for (size_t i = 0; i < head.portraits.size(); i++)
		head.portraits[i] = game.party.members[i].portrait;
	const std::string path = slotFile(dir, slot);
	if (!writeFileSafely(path, writeSave(game, head))) {
		LOG_ERROR("save", "could not write " + path);
		return false;
	}
	const std::string png = slotPicture(dir, slot);
	std::error_code ec;
	if (picture.rgb.empty())
		std::filesystem::remove(png, ec); // an old save's picture would be wrong
	else {
		stbi_flip_vertically_on_write(0);
		if (stbi_write_png(
				png.c_str(),
				SavePicture::WIDTH,
				SavePicture::HEIGHT,
				3,
				picture.rgb.data(),
				SavePicture::WIDTH * 3
			) == 0)
			LOG_WARNING("save", "could not write " + png);
	}
	LOG_INFO("save", "saved " + path);
	return true;
}

std::unique_ptr<GameState> ReadSaveGame(const SaveTables& tables, const std::string& path, std::string& error) {
	std::vector<std::string> warnings;
	std::unique_ptr<GameState> game = loadSaveFile(path, tables, warnings, error);
	for (const std::string& w : warnings)
		LOG_WARNING("save", path + ": " + w);
	if (!game) {
		LOG_ERROR("save", path + ": can't load: " + error);
		return nullptr;
	}
	game->mapDir = Paths::findDir(CONTENT_DIR "maps", game->mapDir); // saved by name: its group folder may move
	const bool run = Scenario::running();
	game->fight = FightState(run ? 1U : SDL_GetTicksNS()); // as NewGameState seeds it
	if (run)
		game->sky = SkyKind::Clear;
	LOG_INFO("save", "loaded " + path);
	return game;
}
