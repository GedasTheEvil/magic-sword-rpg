// The bone palette's uploads (plan skin-buffer-stall), against fake GL functions: no GL context.
#include "../../external/doctest/doctest.h"
#include "../../src/render/gl/skin.h"
#include <vector>

namespace {
constexpr GLsizeiptr BLOCK_BYTES = GLsizeiptr{Skin::MAX_JOINTS} * 16 * GLsizeiptr{sizeof(float)};

struct Upload {
	bool newStore; // the bytes went into a store no earlier palette was written to
	GLsizeiptr store; // the store's size
	GLsizeiptr bytes;
};
std::vector<Upload> gUploads;
GLsizeiptr gStore = 0;
bool gStoreWritten = false;

void fakeGenBuffers(GLsizei n, GLuint* ids) {
	for (GLsizei i = 0; i < n; i++)
		ids[i] = 1;
}
void fakeBindBuffer(GLenum /*target*/, GLuint /*buffer*/) {}
void fakeBindBufferBase(GLenum /*target*/, GLuint /*index*/, GLuint /*buffer*/) {}
void fakeBufferData(GLenum /*target*/, GLsizeiptr size, const void* data, GLenum /*usage*/) {
	gStore = size;
	gStoreWritten = data != nullptr;
	if (data != nullptr)
		gUploads.push_back({true, size, size});
}
void fakeBufferSubData(GLenum /*target*/, GLintptr /*offset*/, GLsizeiptr size, const void* /*data*/) {
	gUploads.push_back({!gStoreWritten, gStore, size});
	gStoreWritten = true;
}

// Puts value in place of a GL function pointer for a scope.
template <class T> class Swapped {
  public:
	Swapped(T& place, T value) : place_(place), old_(place) { place = value; }
	~Swapped() { place_ = old_; }
	Swapped(const Swapped&) = delete;
	Swapped& operator=(const Swapped&) = delete;

  private:
	T& place_;
	T old_;
};
} // namespace

// Written over the store that earlier, still queued draws read, a palette made the driver wait for the GPU: 4 to 5 ms
// a frame.
TEST_CASE("Skin: each palette goes into a new store, as large as the shader's block (plan skin-buffer-stall)") {
	const Swapped gen(glad_glGenBuffers, &fakeGenBuffers);
	const Swapped bind(glad_glBindBuffer, &fakeBindBuffer);
	const Swapped base(glad_glBindBufferBase, &fakeBindBufferBase);
	const Swapped data(glad_glBufferData, &fakeBufferData);
	const Swapped sub(glad_glBufferSubData, &fakeBufferSubData);
	const std::vector<float> palette(size_t{Skin::MAX_JOINTS} * 16, 1.f);

	gUploads.clear();
	Skin::set(palette.data(), 20);
	Skin::set(palette.data(), 30);
	Skin::set(palette.data(), Skin::MAX_JOINTS);
	REQUIRE(gUploads.size() == 3);
	for (const Upload& u : gUploads) {
		CHECK(u.newStore);
		CHECK(u.store == BLOCK_BYTES); // a smaller store than the block: undefined reads
	}
	CHECK(gUploads[0].bytes >= 20 * 16 * GLsizeiptr{sizeof(float)});
	CHECK(Skin::on() == 1.f);

	Skin::set(nullptr, 0); // no skinning: nothing to upload
	CHECK(gUploads.size() == 3);
	CHECK(Skin::on() == 0.f);
}
