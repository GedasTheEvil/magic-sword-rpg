#include "party_path.h"

#include "reputation.h"
#include <array>
#include <cstddef>

std::string pathName(Path path) {
	constexpr std::array<const char*, 3> NAMES = {"", "the Christian path", "the Pagan path"};
	return NAMES[static_cast<size_t>(path)];
}

std::string pathTitle(Path path) {
	std::string title = pathName(path);
	if (!title.empty())
		title.front() = 'T';
	return title;
}

std::string pathInfo(Path path) {
	constexpr std::array<const char*, 3> TEXTS = {
		"",
		"The whole party's choice, never changed. Its own masters teach it every school of magic, and only here do "
		"spirit, mind and body reach grandmaster.",
		"The whole party's choice, never changed. Its own masters teach it every school of magic, and only here do "
		"fire, air, water and earth reach grandmaster."
	};
	return TEXTS[static_cast<size_t>(path)];
}

std::vector<std::string> choosePath(const Tables& tables, Party& party, Path path) {
	if (path == Path::None || party.path != Path::None)
		return {};
	party.path = path;
	std::vector<std::string> said = pathChosen(tables, party, path);
	said.insert(said.begin(), "The party takes " + pathName(path));
	return said;
}
