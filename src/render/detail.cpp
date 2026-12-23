#include "detail.h"
#include "textures.h"
#include "gl/gl_includes.h"
#include "../core/logger.h"
#include "../core/paths.h"
#include <algorithm>
#include <array>
#include <future>
#include <vector>

namespace {
// The pictures in the arrays' order; tools/textures/details.py makes them.
constexpr std::array PICTURES = {"wood", "plank", "brick", "stone", "tile", "plaster"};
Detail::Mode gMode = Detail::Mode::Mix;
GLuint gColour = 0, gNormal = 0;
bool gFailed = false;

void filter(GLuint id) {
	glBindTexture(GL_TEXTURE_2D_ARRAY, id);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	if (anisotropy() > 1.f)
		glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, anisotropy());
}
} // namespace

// Layers 0 (none) to 9: wood, plank, brick, brick with a pattern of headers (cells of half a brick), fieldstone, tile,
// plaster, rock, painted wood (tools/blender/models/common.py, DETAIL). Cells 0: no pattern.
const char* const Detail::GLSL = R"(
const int DETAIL_PICTURE[10] = int[10](0, 0, 1, 2, 2, 3, 4, 5, 3, 0);
const vec2 DETAIL_CELLS[10] = vec2[10](vec2(0.0), vec2(0.0), vec2(5.0, 0.0), vec2(4.0, 8.0), vec2(8.0, 8.0), vec2(0.0),
	vec2(4.0, 4.0), vec2(0.0), vec2(0.0), vec2(0.0));
const float DETAIL_SHIFT[10] = float[10](0.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0);
const float DETAIL_STRENGTH[10] = float[10](1.0, 1.0, 1.0, 1.0, 1.0, 0.75, 1.0, 0.6, 0.75, 0.45);
const int DETAIL_FIELDSTONE = 5;
)";

Detail::Mode Detail::mode() { return gMode; }
void Detail::setMode(Mode m) { gMode = m; }
std::string Detail::next() {
	gMode = gMode == Mode::Off ? Mode::Grain : gMode == Mode::Grain ? Mode::Mix : Mode::Off;
	return gMode == Mode::Off	  ? "Walls 0: as before"
		   : gMode == Mode::Grain ? "Walls A: fine grain"
								  : "Walls B: sharp bricks and joints";
}

bool Detail::load() {
	if (gColour != 0 || gFailed)
		return gColour != 0;
	std::array<std::array<std::future<DecodedImage>, 2>, PICTURES.size()> jobs;
	for (std::size_t i = 0; i < jobs.size(); i++)
		for (std::size_t k = 0; k < 2; k++) {
			const std::string file = Paths::find(
				MEDIA_DIR "textures/detail",
				PICTURES[i] + std::string(k == 0 ? ".png" : "_n.png")
			);
			const TexFilter kind = k == 0 ? TexFilter::Mipmapped : TexFilter::Relief;
			jobs[i][k] = std::async(std::launch::async, [file, kind] {
				return Texture::Decode(file.c_str(), nullptr, kind);
			});
		}
	std::array<std::array<DecodedImage, 2>, PICTURES.size()> images;
	for (std::size_t i = 0; i < jobs.size(); i++)
		for (std::size_t k = 0; k < 2; k++) {
			images[i][k] = jobs[i][k].get();
			const DecodedImage& image = images[i][k];
			if (image.pixels == nullptr || image.width != images[0][0].width || image.height != images[0][0].height ||
				(k == 0 ? image.components != 4 : image.relief.empty())) {
				LOG_ERRORF("texture", "Detail picture %s: %s", PICTURES[i], image.error.c_str());
				gFailed = true;
			}
		}
	if (gFailed)
		return false;
	const int size = images[0][0].width, layers = static_cast<int>(PICTURES.size());
	glGenTextures(1, &gColour);
	filter(gColour);
	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, size, size, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	for (int i = 0; i < layers; i++)
		glTexSubImage3D(
			GL_TEXTURE_2D_ARRAY,
			0,
			0,
			0,
			i,
			size,
			size,
			1,
			GL_RGBA,
			GL_UNSIGNED_BYTE,
			images[static_cast<std::size_t>(i)][0].pixels.get()
		);
	glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
	glGenTextures(1, &gNormal);
	filter(gNormal);
	for (std::size_t level = 0; level < images[0][1].relief.size(); level++) {
		std::vector<std::uint8_t> blocks;
		for (const auto& image : images)
			blocks.insert(blocks.end(), image[1].relief[level].blocks.begin(), image[1].relief[level].blocks.end());
		const int side = images[0][1].relief[level].width;
		glCompressedTexImage3D(
			GL_TEXTURE_2D_ARRAY,
			static_cast<GLint>(level),
			GL_COMPRESSED_RG_RGTC2,
			side,
			side,
			layers,
			0,
			static_cast<GLsizei>(blocks.size()),
			blocks.data()
		);
	}
	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
	return true;
}

void Detail::bind(int colourUnit, int normalUnit) {
	glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(colourUnit));
	glBindTexture(GL_TEXTURE_2D_ARRAY, gColour);
	glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(normalUnit));
	glBindTexture(GL_TEXTURE_2D_ARRAY, gNormal);
	glActiveTexture(GL_TEXTURE0);
}

void Detail::release() {
	glDeleteTextures(1, &gColour);
	glDeleteTextures(1, &gNormal);
	gColour = gNormal = 0;
}
