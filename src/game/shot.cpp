#include "shot.h"
#include "../render/gl/gl_includes.h"
#include "../../external/stb/stb_image_write.h"
#include <cstddef>
#include <print>
#include <vector>

bool WriteShot(const std::string& path, int width, int height) {
	std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	stbi_flip_vertically_on_write(1);
	return stbi_write_png(path.c_str(), width, height, 3, pixels.data(), width * 3) != 0;
}

bool ShotTaken(const std::string& path, int frames, int& frame, int width, int height, int& status) {
	if (path.empty() || ++frame < frames)
		return false;
	const bool ok = WriteShot(path, width, height);
	std::println("{} {}", ok ? "Wrote" : "Failed to write", path);
	status = ok ? 0 : 1;
	return true;
}
