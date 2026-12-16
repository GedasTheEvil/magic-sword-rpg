#ifndef PATHS_H
#define PATHS_H
#include <string>
#include <vector>

// The repo's data roots (plan directory-layout), relative to the repo root, the working directory of the game and
// the tools. Macros, so a path is one literal: MEDIA_DIR "textures/items/%s.png".
// media/: what the game shows and plays (textures, fonts under textures/, models, sounds).
#define MEDIA_DIR "media/"
// content/: what the game reads as data (levels, inscriptions, riddles).
#define CONTENT_DIR "content/"

namespace Paths {
// The repo root: the parent of the bin/ the running executable is in. Empty when the executable is not in a bin/.
std::string rootDir();
// Makes the repo root the working directory, so a program started from elsewhere (cd /tmp && ~/repo/bin/game) finds
// media/, content/, saves/ and game.log as from the root. Call first in main, before anything opens a file.
void enterRootDir();
// A file named on the command line, relative to where the program was started: the same path once enterRootDir()
// moved there, made absolute when it names a file from the start directory and not from the root.
std::string fromLaunchDir(const std::string& path);

// Media and content files lie in group folders (plan media-groups, docs/development.md Media groups):
// media/textures/inventory/weapons/dagger.png. Code and tables name them without the group: find(MEDIA_DIR
// "textures/inventory", "dagger.png") is the file of that name anywhere below the folder (a subfolder in `file`,
// "indoor/wall_stone.png", narrows the folder). Not found: dir/file, for the error message. Each folder is scanned
// once, then cached (thread-safe).
std::string find(const std::string& dir, const std::string& file);
// The directory of that name anywhere below `dir` (a map: findDir(CONTENT_DIR "maps", "pagirys")); not found: dir/name.
std::string findDir(const std::string& dir, const std::string& name);
// A model's path without its extension, in its group folder (dir/<group>/<model>): where its .glb is, else its .md3
// (its clips beside it: <stem>_att.md3).
std::string modelStem(const std::string& dir, const std::string& model);
// Every map directory below `dir` (one with region.map or indoor.map), sorted.
std::vector<std::string> mapDirs(const std::string& dir);
} // namespace Paths
#endif
