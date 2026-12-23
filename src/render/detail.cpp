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
constexpr std::array PICTURES =
	{"wood", "plank", "brick", "stone", "tile", "plaster", "net", "clay", "shingle", "straw", "turf", "cloth"};
GLuint gColour = 0, gNormal = 0;
bool gFailed = false;
float gAnisotropy = 0.f; // the arrays'

void filter(GLuint id) {
	glBindTexture(GL_TEXTURE_2D_ARRAY, id);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	if (anisotropy() > 1.f || gAnisotropy > 1.f)
		glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, anisotropy());
	gAnisotropy = anisotropy();
}
} // namespace

// Layers 0 (none) to 15: wood, plank, brick, the castle's brick with its net of burnt headers (cells of half a brick),
// fieldstone, tile, plaster, rock, painted wood, moulded brick, shingle, straw, turf, cloth, iron
// (tools/blender/models/common.py, DETAIL). Cells 0: no pattern.
const char* const Detail::GLSL = R"(
const int DETAIL_LAYERS = 16;
const int DETAIL_PICTURE[16] = int[16](0, 0, 1, 2, 6, 3, 4, 5, 3, 0, 7, 8, 9, 10, 11, 7);
const vec2 DETAIL_CELLS[16] = vec2[16](vec2(0.0), vec2(0.0), vec2(5.0, 0.0), vec2(4.0, 8.0), vec2(10.0), vec2(0.0), vec2(4.0),
	vec2(0.0), vec2(0.0), vec2(0.0), vec2(0.0), vec2(4.0), vec2(0.0), vec2(0.0), vec2(0.0), vec2(0.0));
const float DETAIL_SHIFT[16] = float[16](0.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0, 0.5, 0.0, 0.0, 0.0, 0.0);
const float DETAIL_STRENGTH[16] = float[16](1.0, 1.0, 1.0, 1.0, 1.0, 0.75, 1.0, 1.0, 0.75, 0.45, 1.0, 1.0, 1.0, 1.0, 1.0, 0.4);
const int DETAIL_NET = 4; // the castle's diaper: burnt headers are meant to be dark
const int DETAIL_FIELDSTONE = 5;
)";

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
			jobs[i][k] = std::async(std::launch::async, [file] {
				return Texture::Decode(file.c_str(), nullptr, TexFilter::Relief);
			});
		}
	std::array<std::array<DecodedImage, 2>, PICTURES.size()> images;
	for (std::size_t i = 0; i < jobs.size(); i++)
		for (std::size_t k = 0; k < 2; k++) {
			images[i][k] = jobs[i][k].get();
			const DecodedImage& image = images[i][k];
			if (image.relief.empty() || image.width != images[0][0].width || image.height != images[0][0].height) {
				LOG_ERRORF("texture", "Detail picture %s: %s", PICTURES[i], image.error.c_str());
				gFailed = true;
			}
		}
	if (gFailed)
		return false;
	for (std::size_t k = 0; k < 2; k++) {
		GLuint& id = k == 0 ? gColour : gNormal;
		glGenTextures(1, &id);
		filter(id);
		for (std::size_t level = 0; level < images[0][k].relief.size(); level++) {
			std::vector<std::uint8_t> blocks;
			for (const auto& image : images)
				blocks.insert(blocks.end(), image[k].relief[level].blocks.begin(), image[k].relief[level].blocks.end());
			const int side = images[0][k].relief[level].width;
			glCompressedTexImage3D(
				GL_TEXTURE_2D_ARRAY,
				static_cast<GLint>(level),
				GL_COMPRESSED_RG_RGTC2,
				side,
				side,
				static_cast<GLsizei>(images.size()),
				0,
				static_cast<GLsizei>(blocks.size()),
				blocks.data()
			);
		}
	}
	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
	return true;
}

void Detail::bind(int colourUnit, int normalUnit) {
	if (const float was = gAnisotropy; was != anisotropy()) // the option changed
		for (const GLuint id : {gColour, gNormal}) {
			gAnisotropy = was;
			filter(id);
		}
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
