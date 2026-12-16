# Media and content grouped in sub-folders

Status: solved 2026-12-16. Was: draft 2026-12-16, size L, needs nothing first.

## Problem

`media/` and `content/` folders held every file flat (75 item textures, 101 monster model files in one folder each):
hard to browse, and it gets worse with every new model. The user's examples:
`media/textures/villagers/woman_basket_1.png` to `villagers/baltic/`, `inventory/dagger.png` to `inventory/weapons/`,
`inventory/bilberry.png` to `inventory/alchemy/`, `inventory/book_fire_normal.png` to `inventory/magic/`; the same for
the other kinds (models, sounds, talk, maps).

## Plan

* Group folders one level deep; code, tables, maps and scenarios keep naming a file without its group. The game
  finds it below its folder: `Paths::find`, `Paths::findDir`, `Paths::modelStem`, `Paths::mapDirs`
  (`src/core/paths.h`, one cached scan per folder); the tools: `tools/media_paths.py` (`find`, `placed`: an export
  writes over the grouped file). A regroup is a `git mv` only.
* Every loader, check and tool that built `media/<folder>/<name>` uses them (fight, villagers, world scene, inventory
  pictures, spell icons, portraits, talk, quests' maps, links' sibling maps, `--map NAME`, scenarios' `map NAME`,
  tablecheck, mapcheck, the model viewer, the Blender exporters and texture tools).
* The rules and the group table in [development.md](../../development.md#media-groups); `tools/media_check.py` (with
  `media_check_test.py`, in `make check`) enforces them: no loose file in a grouped folder, known groups only, a name
  once below a folder, a model and its texture in the same group.
* The move: 658 files (`git mv`), maps into `regions/`, `dungeons/`, `test/`.
