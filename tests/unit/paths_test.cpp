// Files found in their group folders (plan media-groups): code names a file without its group.
#include "../../src/core/paths.h"
#include "../../external/doctest/doctest.h"
#include <algorithm>
#include <string>
#include <vector>

TEST_CASE("paths: a file is found in its group folder") {
	CHECK(Paths::find(MEDIA_DIR "textures/inventory", "dagger.png") == "media/textures/inventory/weapons/dagger.png");
	CHECK(Paths::find(MEDIA_DIR "textures/", "inventory/dagger.png") == "media/textures/inventory/weapons/dagger.png");
	CHECK(Paths::find(MEDIA_DIR "textures/ui", "wood-iron/field.png") == "media/textures/ui/wood-iron/field.png");
	CHECK(Paths::find(MEDIA_DIR "textures/inventory", "no_such.png") == "media/textures/inventory/no_such.png");
}

TEST_CASE("paths: a model's stem, its maps") {
	CHECK(Paths::modelStem(MEDIA_DIR "models/monsters", "bat") == "media/models/monsters/animals/bat");
	CHECK(Paths::modelStem(MEDIA_DIR "models/monsters", "rat") == "media/models/monsters/animals/rat"); // a .glb
	CHECK(Paths::modelStem(MEDIA_DIR "models/monsters", "nothing") == "media/models/monsters/nothing");
	CHECK(Paths::findDir(CONTENT_DIR "maps", "pagirys") == "content/maps/regions/pagirys");
	const std::vector<std::string> maps = Paths::mapDirs(CONTENT_DIR "maps");
	CHECK(std::ranges::contains(maps, "content/maps/dungeons/bat-cave"));
	CHECK(std::ranges::none_of(maps, [](const std::string& m) { return m.ends_with("/regions"); }));
}
