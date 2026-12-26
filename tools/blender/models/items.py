"""Procedural items: the weapons (club, dagger, short sword, khopesh, epsilon and duckbill axes, mace, spear, the
bows, the crossbows, throwing stick, javelin, the lector priest's was-sceptre: plan lector-priest), the missiles in
flight (arrow, and the giant scarab's dung ball, plan scarab-dung-ball), the potion vessels (POTION_MODELS;
the game's potions all use potion_bottle, the empty bottle filled: plan alchemy-base), the hunter's joint of meat (meat, plan hunter-onuris: raw and cooked textures) and a scorpion's stinger (stinger, plan hunter-stingers: plain and great textures), the treasure chest and the amulets (one per AmuletType, its tiers
share it: amulet_strength, ..., amulet_regeneration, amulet_venom, amulet_fire, amulet_crushing, amulet_cleaving, amulet_piercing, amulet_shots, amulet_quick_shots).

    MCP:  p = ".../tools/blender/models/items.py"; g = {"__file__": p, "__name__": "items"}
          exec(open(p).read(), g); g["build"](bake=False)      # then g["export"](objs)
    CLI:  blender -b --python tools/blender/models/items.py -- [--export] [--bake] [--review out.png] [--only club,bow]

Blender space: Z up, real sizes in metres (the engine centres every item and scales its largest dimension to 1,
item::loadModel -> Centrify, then glScale item->scale). The weapons stand upright with the grip at the bottom and the
business end at the top (+Z): the engine draws the held weapon from its lowest point, tilted 45 deg towards the
facing direction (drawWeapon), and upright in the inventory. Flat faces (sword blade, bow) lie in the x-z plane,
so they face the camera (-Y); the bow's back bulges towards +x (the enemy when the player faces right).
The chest faces -Y with its lid opening towards +Y; the engine draws it at rotA 0 (or turned, its stance) with the tile's
item standing inside once open. It has CHEST_FRAMES frames, its opening clip (plan treasure-containers): frame 0 closed
(the engine's centring reference, the closed chest that hides the item), the last frame open as the mimic's shell
(mimic.py copies it). Texture and UVs come from the open chest. The other treasure containers: containers.py.

The bows (bow, composite_bow) have BOW_FRAMES frames, the draw: frame 0 at rest (as the inventory and the pickups show it), then the string
pulled further back each frame with an arrow on it (collapsed to the nock point in frame 0); the engine picks the frame
from the draw time (Item::Draw pose). Texture and UVs come from the fully drawn bow. The arrow alone (arrow.md3,
tip at +Z) is the one in flight; the engine draws it in metres, not centred (Dungeon::drawMissiles). The
throwing stick and the javelin fly as models in metres too, as their held models (the engine loads those twice, once centred for the hand).

Textures: one 512 PNG per item (media/textures/items/<name>.png), albedo x ambient occlusion like the monsters (no baked
light, the engine lights them). A potion vessel has no texture of its own: each potion bakes one on it (POTIONS,
media/textures/items/potion_<kind>.png) with its liquid colour; the engine draws it untinted. A glass vessel
(GLASS_VESSELS) also exports its glass shell, <vessel>_glass.md3 with <vessel>_glass.png, on the same origin: the
engine's see-through second part (PotionModelDef::glass, plan potion-glass-vessels).
"""

import importlib
import math
import os
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import common  # noqa: E402
import decor  # noqa: E402

importlib.reload(common)
importlib.reload(decor)
from common import REPO, Builder, cone, ellipsoid, metal, transform, tube  # noqa: E402
from decor import box, place, prism, revolve, rod, rot, stripes  # noqa: E402

COLL = "items_new"
ITEMS = ["club", "dagger", "sword", "khopesh", "epsilon_axe", "duckbill_axe", "mace", "spear", "leitis_spear", "bow", "composite_bow", "crossbow", "steel_crossbow", "throwing_stick", "javelin", "was_sceptre", "arrow", "dung_ball",
         "potion_flask", "potion_lotus", "potion_pilgrim", "potion_canopic", "potion_cobra", "potion_ankh", "potion_hes", "empty_bottle", "potion_bottle", "meat", "stinger", "chest"] + ["amulet_" + t for t in ("strength", "armor", "health", "poison", "traps", "blunt", "slash",
                                                          "pierce", "regeneration", "venom", "fire", "crushing", "cleaving", "piercing", "shots", "quick_shots")]
# Exported with frames, one shape key each on the baked object: the bows' draw, the chest's opening. Item: (keyword of
# its builder, frames); the builder's default is the last frame.
BOW_FRAMES = 8  # the draw, frame 0 at rest
CHEST_FRAMES = 12  # the opening, frame 0 closed (CONTAINER_DEFS in src/level/containers.h: 700 ms)
FRAMED = {"bow": ("draw", BOW_FRAMES), "composite_bow": ("draw", BOW_FRAMES), "chest": ("opening", CHEST_FRAMES)}
FILES = {"chest": "treasure_chest"}
GLASS_VESSELS = ("potion_flask", "potion_lotus", "potion_cobra")  # each with a glass shell <vessel>_glass (glass_vessel)  # model / texture stem when it differs from the item name
TEX_SIZE = 512
GLASS_TEX_SIZE = 128  # the glass shells' textures: one tint
# The bottles' necks, a hint what is in them beside the liquid's colour (plan alchemy-grey): milky glass on what the white
# potion made (the resistances), near black on what the dark one did (the oils), ash on the grey potion and its two, indigo and
# green on the falcon and the oak bark. The others keep the plain green glass.
MILKY = {"bottle_glass": (0.86, 0.88, 0.92), "bottle_glass_dark": (0.74, 0.77, 0.82)}
SOOTY = {"bottle_glass": (0.05, 0.05, 0.06), "bottle_glass_dark": (0.02, 0.02, 0.03)}
ASHEN = {"bottle_glass": (0.27, 0.40, 0.60), "bottle_glass_dark": (0.20, 0.30, 0.46)}  # the lamp's warm light greys it
# The potions, in ItemKind order: texture stem (media/textures/items/<stem>.png, PotionDef::texture in src/level/rules/items.cpp),
# vessel model (POTION_MODELS there) and the palette keys its texture overrides.
POTIONS = [
    ("potion_small_health", "potion_flask", {"liquid": (0.70, 0.04, 0.03), "liquid_dark": (0.38, 0.02, 0.02)}),
    ("potion_large_health", "potion_lotus", {"liquid": (0.55, 0.02, 0.20), "liquid_dark": (0.30, 0.01, 0.10)}),
    ("potion_might", "potion_pilgrim", {"liquid": (0.32, 0.06, 0.50), "liquid_dark": (0.16, 0.03, 0.28)}),
    ("potion_armor", "potion_canopic", {"liquid": (0.85, 0.36, 0.04), "liquid_dark": (0.48, 0.18, 0.02)}),
    ("potion_life", "potion_ankh", {"liquid": (0.85, 0.30, 0.06), "liquid_dark": (0.48, 0.15, 0.03)}),
    ("potion_small_stamina", "potion_flask", {"liquid": (0.36, 0.68, 0.18), "liquid_dark": (0.18, 0.36, 0.08)}),
    ("potion_large_stamina", "potion_lotus", {"liquid": (0.10, 0.60, 0.55), "liquid_dark": (0.05, 0.32, 0.30)}),
    ("potion_antidote", "potion_cobra", {"liquid": (0.04, 0.36, 0.15), "liquid_dark": (0.02, 0.20, 0.08)}),
    ("potion_lesser_resistance", "potion_cobra", {"liquid": (0.20, 0.45, 0.80), "liquid_dark": (0.10, 0.24, 0.48)}),
    ("potion_greater_resistance", "potion_cobra", {"liquid": (0.05, 0.12, 0.62), "liquid_dark": (0.02, 0.05, 0.34)}),
    ("potion_water_blessing", "potion_pilgrim", {"liquid": (0.06, 0.50, 0.66), "liquid_dark": (0.03, 0.27, 0.38)}),
    # The Dew of Tefnut (plan fire-ward-potion): pale dew silver-blue, deep turquoise-white with a gold band on the lid.
    ("potion_lesser_fire_ward", "potion_hes", {"liquid": (0.60, 0.72, 0.84), "liquid_dark": (0.30, 0.40, 0.52), "hes_band": (0.30, 0.40, 0.52)}),
    ("potion_greater_fire_ward", "potion_hes", {"liquid": (0.40, 0.84, 0.80), "liquid_dark": (0.10, 0.42, 0.42), "hes_band": metal((0.85, 0.60, 0.16))}),
    # The potions of plan alchemy-base, all in the bottle (potion_bottle, the empty bottle's shape): the basic colours
    # (sky-blue, rose, yellow, white, dark) and the mixes (healing red, mana deep blue, might purple, antidote green).
    ("bottle_essence_magic", "potion_bottle", {"liquid": (0.16, 0.58, 1.0), "liquid_dark": (0.07, 0.30, 0.64)}),
    ("bottle_essence_health", "potion_bottle", {"liquid": (0.92, 0.42, 0.55), "liquid_dark": (0.56, 0.20, 0.30)}),
    ("bottle_essence_poison", "potion_bottle", {"liquid": (0.90, 0.78, 0.06), "liquid_dark": (0.52, 0.42, 0.02)}),
    ("bottle_white", "potion_bottle", {"liquid": (0.97, 0.98, 1.0), "liquid_dark": (0.72, 0.74, 0.78)}),
    ("bottle_dark", "potion_bottle", {"liquid": (0.07, 0.04, 0.09), "liquid_dark": (0.02, 0.01, 0.03)}),
    ("bottle_healing", "potion_bottle", {"liquid": (0.70, 0.04, 0.03), "liquid_dark": (0.38, 0.02, 0.02)}),
    ("bottle_mana", "potion_bottle", {"liquid": (0.06, 0.14, 0.70), "liquid_dark": (0.02, 0.06, 0.38)}),
    ("bottle_might", "potion_bottle", {"liquid": (0.32, 0.06, 0.50), "liquid_dark": (0.16, 0.03, 0.28)}),
    ("bottle_antidote", "potion_bottle", {"liquid": (0.04, 0.36, 0.15), "liquid_dark": (0.02, 0.20, 0.08)}),
    # The weapon oils (plan weapon-oils): poison, a murky yellow-green.
    ("bottle_poison_oil", "potion_bottle", {**SOOTY, "liquid": (0.34, 0.42, 0.03), "liquid_dark": (0.12, 0.16, 0.01)}),
    # The elements (plan alchemy-elements), the three inks mixed: fire orange, earth green, body violet, water turquoise,
    # air indigo; with white (a resistance) the same pale, with dark (an oil) the same dark; the wasting oil a dark rose.
    ("bottle_essence_fire", "potion_bottle", {"liquid": (0.98, 0.38, 0.03), "liquid_dark": (0.49, 0.19, 0.01)}),
    ("bottle_essence_earth", "potion_bottle", {"liquid": (0.20, 0.62, 0.14), "liquid_dark": (0.10, 0.31, 0.07)}),
    ("bottle_essence_body", "potion_bottle", {"liquid": (0.42, 0.18, 0.98), "liquid_dark": (0.21, 0.09, 0.49)}),
    ("bottle_essence_water", "potion_bottle", {"liquid": (0.02, 0.66, 0.62), "liquid_dark": (0.01, 0.33, 0.31)}),
    ("bottle_essence_air", "potion_bottle", {"liquid": (0.13, 0.07, 0.50), "liquid_dark": (0.07, 0.04, 0.25)}),
    ("bottle_resist_fire", "potion_bottle", {**MILKY, "liquid": (0.98, 0.52, 0.24), "liquid_dark": (0.59, 0.31, 0.15)}),
    ("bottle_resist_earth", "potion_bottle", {**MILKY, "liquid": (0.38, 0.70, 0.33), "liquid_dark": (0.23, 0.42, 0.20)}),
    ("bottle_resist_body", "potion_bottle", {**MILKY, "liquid": (0.55, 0.36, 0.98), "liquid_dark": (0.33, 0.22, 0.59)}),
    ("bottle_resist_water", "potion_bottle", {**MILKY, "liquid": (0.24, 0.73, 0.70), "liquid_dark": (0.14, 0.44, 0.42)}),
    ("bottle_resist_air", "potion_bottle", {**MILKY, "liquid": (0.32, 0.27, 0.61), "liquid_dark": (0.19, 0.16, 0.37)}),
    ("bottle_fire_oil", "potion_bottle", {**SOOTY, "liquid": (0.35, 0.14, 0.01), "liquid_dark": (0.14, 0.05, 0.00)}),
    ("bottle_earth_oil", "potion_bottle", {**SOOTY, "liquid": (0.07, 0.22, 0.05), "liquid_dark": (0.03, 0.09, 0.02)}),
    ("bottle_body_oil", "potion_bottle", {**SOOTY, "liquid": (0.15, 0.06, 0.35), "liquid_dark": (0.06, 0.03, 0.14)}),
    ("bottle_water_oil", "potion_bottle", {**SOOTY, "liquid": (0.01, 0.24, 0.22), "liquid_dark": (0.00, 0.10, 0.09)}),
    ("bottle_air_oil", "potion_bottle", {**SOOTY, "liquid": (0.05, 0.03, 0.18), "liquid_dark": (0.02, 0.01, 0.07)}),
    ("bottle_wasting_oil", "potion_bottle", {**SOOTY, "liquid": (0.36, 0.07, 0.14), "liquid_dark": (0.14, 0.03, 0.06)}),
    # The master potions (plan alchemy-master): attack fire's orange red under air's indigo glass, damage a dark red, armour
    # bark brown under leaf-green glass, two resistances a pale sky, the tempering oil a dark steel blue.
    ("bottle_attack", "potion_bottle", {"liquid": (0.95, 0.24, 0.06), "liquid_dark": (0.48, 0.11, 0.03),
                                        "bottle_glass": (0.10, 0.08, 0.55), "bottle_glass_dark": (0.06, 0.05, 0.36)}),
    ("bottle_damage", "potion_bottle", {"liquid": (0.42, 0.01, 0.04), "liquid_dark": (0.18, 0.00, 0.02)}),
    ("bottle_armour", "potion_bottle", {"liquid": (0.24, 0.13, 0.05), "liquid_dark": (0.12, 0.06, 0.02),
                                        "bottle_glass": (0.16, 0.42, 0.07), "bottle_glass_dark": (0.10, 0.28, 0.04)}),
    ("bottle_steam", "potion_bottle", {"liquid": (0.52, 0.80, 1.0), "liquid_dark": (0.30, 0.50, 0.66)}),
    ("bottle_tempering", "potion_bottle", {"liquid": (0.08, 0.15, 0.26), "liquid_dark": (0.03, 0.06, 0.12)}),
    # The grey ones (plan alchemy-grey): ash, and the rose and the sky-blue essence under it.
    ("bottle_grey", "potion_bottle", {**ASHEN, "liquid": (0.37, 0.55, 0.82), "liquid_dark": (0.15, 0.23, 0.35)}),
    ("bottle_health_regen", "potion_bottle", {**ASHEN, "liquid": (0.95, 0.36, 0.52), "liquid_dark": (0.52, 0.19, 0.29)}),
    ("bottle_mana_regen", "potion_bottle", {**ASHEN, "liquid": (0.12, 0.38, 1.0), "liquid_dark": (0.06, 0.19, 0.60)}),
    # Meat (plan hunter-onuris): the joint raw, red with white fat, and cooked, browned with golden fat.
    ("meat_raw", "meat", {"meat": (0.60, 0.09, 0.08), "meat_dark": (0.38, 0.04, 0.05), "fat": (0.86, 0.78, 0.70)}),
    ("meat_cooked", "meat", {"meat": (0.42, 0.20, 0.07), "meat_dark": (0.24, 0.10, 0.03), "fat": (0.72, 0.48, 0.18)}),
    # Stingers (plan hunter-stingers): a scorpion's, amber chitin with a green bead of venom; the queen's, black and purple
    # with a bright green one.
    ("stinger", "stinger", {"sting": (0.55, 0.34, 0.12), "sting_dark": (0.28, 0.15, 0.05), "venom": (0.45, 0.78, 0.35)}),
    ("stinger_great", "stinger", {"sting": (0.20, 0.11, 0.22), "sting_dark": (0.08, 0.04, 0.10), "venom": (0.62, 0.95, 0.30)}),
]
SPACING = 1.0  # items are spread along X in the scene (bake/review only; export is at the origin)

COL = {
    "wood": (0.34, 0.19, 0.08),
    "wood_dark": (0.19, 0.10, 0.04),
    "ash": (0.55, 0.40, 0.22),
    "ash_dark": (0.38, 0.26, 0.13),
    "leather": (0.30, 0.15, 0.06),
    "leather_dark": (0.15, 0.07, 0.03),
    "bronze": metal((0.62, 0.40, 0.14)),
    "bronze_dark": metal((0.34, 0.20, 0.07)),
    "verdigris": (0.16, 0.36, 0.28),
    "blade": metal((0.40, 0.21, 0.07)),
    "blade_edge": metal((0.72, 0.48, 0.20)),
    "steel": metal((0.56, 0.58, 0.62)),
    "steel_edge": metal((0.80, 0.82, 0.86)),
    "steel_dark": metal((0.26, 0.27, 0.30)),
    "gold": metal((0.85, 0.60, 0.16)),
    "gold_dark": metal((0.48, 0.31, 0.08)),
    "ebony": (0.05, 0.035, 0.03),
    "ivory": (0.82, 0.76, 0.60),
    "linen": (0.78, 0.72, 0.58),
    "sinew": (0.72, 0.62, 0.44),
    "red": (0.55, 0.07, 0.04),
    "blue": (0.05, 0.16, 0.50),
    "lining": (0.30, 0.05, 0.04),
    "cedar": (0.45, 0.22, 0.09),
    "cedar_dark": (0.26, 0.12, 0.05),
    "glass": (0.78, 0.84, 0.82),
    # Old Egyptian glass (core-formed, from about 1500 BC): pale blue-green, cloudy; the engine draws it see-through
    # (Item::loadPart, PartStyle::Glass) with a faint shine.
    "glass_shell": metal((0.56, 0.76, 0.70), 0.8),
    "bottle_glass": metal((0.56, 0.74, 0.64), 0.7),  # the empty bottle (plan alchemy-base): green glass, opaque
    "bottle_glass_dark": metal((0.50, 0.68, 0.58), 0.7),
    "liquid": (0.72, 0.72, 0.72),  # each potion its own (POTIONS)
    "liquid_dark": (0.40, 0.40, 0.40),
    "hes_band": (0.40, 0.40, 0.40),  # the hes vase's lid band: the liquid's dark, gold on the greater Dew (POTIONS)
    "cork": (0.50, 0.36, 0.22),
    "cork_dark": (0.34, 0.23, 0.13),
    "cord": (0.70, 0.68, 0.64),
    "wax": (0.42, 0.08, 0.05),
    "gem": (0.62, 0.05, 0.02),
    "glint": (1.0, 0.62, 0.5),
    "enamel": (0.02, 0.015, 0.01),
    "reed": (0.62, 0.50, 0.28),
    "reed_dark": (0.36, 0.26, 0.12),
    "feather": (0.84, 0.80, 0.70),
    "horn": (0.16, 0.10, 0.06),
    "bark": (0.86, 0.80, 0.64),
    "bark_dark": (0.55, 0.48, 0.36),
    "redwood": (0.40, 0.14, 0.07),
    "redwood_dark": (0.24, 0.07, 0.03),
    "stone": (0.46, 0.44, 0.40),
    "stone_dark": (0.28, 0.27, 0.25),
    "flax": (0.66, 0.52, 0.36),
    "flax_dark": (0.44, 0.32, 0.20),
    "carnelian": (0.60, 0.11, 0.05),
    "jasper": (0.42, 0.06, 0.05),
    "turquoise": (0.10, 0.50, 0.42),
    "faience": (0.16, 0.48, 0.26),
    "faience_dark": (0.07, 0.26, 0.13),
    "ink": (0.04, 0.03, 0.025),
    "lapis": (0.06, 0.12, 0.45),
    "alabaster": (0.84, 0.78, 0.64),
    "alabaster_dark": (0.68, 0.61, 0.47),
    "falcon": (0.42, 0.28, 0.14),
    "falcon_dark": (0.22, 0.14, 0.07),
    "dung": (0.30, 0.20, 0.09),
    "dung_dark": (0.16, 0.10, 0.05),
    "meat": (0.60, 0.09, 0.08),  # each meat texture its own (POTIONS)
    "meat_dark": (0.38, 0.04, 0.05),
    "fat": (0.86, 0.78, 0.70),
    "bone": (0.86, 0.82, 0.70),
    "sting": (0.55, 0.34, 0.12),  # each stinger texture its own (POTIONS)
    "sting_dark": (0.28, 0.15, 0.05),
    "venom": (0.45, 0.78, 0.35),
}


def materials(palette=None):
    """palette: colours that replace COL's (a potion's liquid)."""
    pal = {**COL, **(palette or {})}
    specs = {
        "wood": stripes("u", 1 / 9, [(3, "wood"), (1, "wood_dark")], "LINEAR"),
        "ash": stripes("u", 1 / 7, [(3, "ash"), (1, "ash_dark")], "LINEAR"),
        "leather": stripes("v", 0.012, [(2, "leather"), (1, "leather_dark")]),
        "bronze": stripes("v", 0.04, [(4, "bronze"), (1, "verdigris")], "LINEAR"),
        "bronze_plain": ("solid", "bronze"),
        "bronze_dark": ("solid", "bronze_dark"),
        "blade": stripes("u", 1 / 4, [(1, "blade_edge"), (1, "blade")], "LINEAR"),
        "steel": ("solid", "steel"),
        "steel_dark": ("solid", "steel_dark"),
        "steel_blade": stripes("u", 1 / 4, [(1, "steel_edge"), (1, "steel")], "LINEAR"),
        "gold": ("solid", "gold"),
        "gold_heap": stripes("u", 0.03, [(3, "gold"), (1, "gold_dark")], "LINEAR"),
        "gold_band": stripes("v", 0.006, [(2, "gold"), (1, "gold_dark")]),
        "ebony": ("solid", "ebony"),
        "ivory": ("solid", "ivory"),
        "sinew": ("solid", "sinew"),
        "linen_red": stripes("v", 0.01, [(2, "red"), (1, "linen")]),
        "cedar": stripes("u", 1 / 12, [(3, "cedar"), (1, "cedar_dark")], "LINEAR"),
        "cedar_plain": ("solid", "cedar"),
        "cedar_grain": stripes("v", 0.03, [(3, "cedar"), (1, "cedar_dark")], "LINEAR"),
        "lining": ("solid", "lining"),
        "blue": ("solid", "blue"),
        "red": ("solid", "red"),
        "frieze": stripes("u", 0.05, [(2, "blue"), (1, "gold"), (2, "red"), (1, "gold")]),
        "glass": ("solid", "glass"),
        "glass_shell": ("solid", "glass_shell"),
        "bottle_glass": stripes("v", 0.02, [(5, "bottle_glass"), (1, "bottle_glass_dark")], "LINEAR"),
        "liquid": ("solid", "liquid"),
        "cork": stripes("u", 1 / 10, [(2, "cork"), (1, "cork_dark")], "LINEAR"),
        "cord": ("solid", "cord"),
        "wax": ("solid", "wax"),
        "gem": ("solid", "gem"),
        "glint": ("solid", "glint"),
        "enamel": ("solid", "enamel"),
        "reed": stripes("v", 0.14, [(14, "reed"), (1, "reed_dark")], "LINEAR"),
        "fletch": stripes("v", 0.025, [(2, "feather"), (1, "red")]),
        "redwood": stripes("u", 1 / 8, [(3, "redwood"), (1, "redwood_dark")], "LINEAR"),
        "horn": ("solid", "horn"),
        "bark": stripes("u", 1 / 5, [(3, "bark"), (1, "bark_dark")], "LINEAR"),
        "stone": stripes("v", 0.02, [(3, "stone"), (1, "stone_dark")], "LINEAR"),
        "flax": stripes("v", 0.008, [(2, "flax"), (1, "flax_dark")]),
        "carnelian": ("solid", "carnelian"),
        "jasper": ("solid", "jasper"),
        "turquoise": ("solid", "turquoise"),
        "faience": stripes("v", 0.01, [(3, "faience"), (1, "faience_dark")], "LINEAR"),
        # The potion vessels.
        "liquid_dark": ("solid", "liquid_dark"),
        "hes_band": ("solid", "hes_band"),
        "glyphs": stripes("u", 1 / 40, [(3, "gold"), (1, "ink"), (2, "gold"), (1, "lapis"), (1, "gold"), (2, "ink")]),
        "alabaster": stripes("v", 0.011, [(4, "alabaster"), (1, "alabaster_dark")], "LINEAR"),
        "wig": stripes("u", 1 / 18, [(1, "lapis"), (1, "gold")]),
        "feathers": stripes("v", 0.006, [(3, "falcon"), (1, "falcon_dark")], "LINEAR"),
        "beak": ("solid", "gold_dark"),
        "scales": stripes("v", 0.004, [(2, "gold"), (1, "gold_dark")]),
        "hood": stripes("v", 0.005, [(2, "gold"), (1, "lapis"), (2, "gold"), (1, "carnelian")]),
        "meat": stripes("v", 0.005, [(3, "meat"), (1, "meat_dark")], "LINEAR"),
        "fat": ("solid", "fat"),
        "bone": ("solid", "bone"),
        "sting": ("solid", "sting"),  # smooth chitin, no bands
        "sting_dark": ("solid", "sting_dark"),  # the barb
        "venom": ("solid", "venom"),
        "dung": stripes("u", 1 / 5, [(3, "dung"), (1, "dung_dark"), (5, "dung"), (2, "dung_dark"), (2, "dung"), (1, "dung_dark")], "LINEAR"),
    }
    return {name: common.make_material("item_" + name, spec, pal) for name, spec in specs.items()}


# ---------------------------------------------------------------- helpers


def diamond(th, a=0.0):
    """Lozenge cross-section (blades): radius multiplier for a unit ellipse."""
    return 1.0 / (abs(math.cos(th)) + abs(math.sin(th)))


def spindle(keys, n=12, ref=V((0, 1, 0)), shape=None, sub=2, bulge=(0.0, 0.0)):
    """Tube along Z through (z, rx[, ry]) keys."""
    return tube([(V((0, 0, k[0])), k[1], k[2] if len(k) > 2 else k[1]) for k in keys], sub=sub, n=n, ref=ref, shape=shape, bulge=bulge)


def band(b, mat, z, r, h, n=14):
    """Short ring around the Z axis (bindings, ferrules)."""
    b.add(spindle([(z - h / 2, r), (z + h / 2, r)], n=n, sub=1), mat, "root")


def wrap(b, mat, z0, z1, r, turns, n=6, steps=10):
    """Cord or leather strip wound round the Z axis from z0 to z1."""
    total = int(turns * steps)
    pts = [V((r * math.cos(2 * math.pi * k / steps), r * math.sin(2 * math.pi * k / steps), z0 + (z1 - z0) * k / total)) for k in range(total + 1)]
    b.add(tube([(p, 0.0035, 0.0035) for p in pts], sub=1, n=n, ref=V((0, 0, 1))), mat, "root")


def gem(b, M, centre, normal, rx, rz, depth, bezel=0.003, bone="root"):
    """Cabochon in an enamel bezel, domed along normal, with a glint (as in mechanism.gem)."""
    c, nrm = V(centre), V(normal).normalized()
    up = V((0, 0, 1)) if abs(nrm.z) < 0.9 else V((0, 1, 0))
    b.add(ellipsoid(c, (rx + bezel, rz + bezel, depth * 0.5), n=12, rings=4, axis=nrm, ref=up), M["enamel"], bone, "gem")
    b.add(ellipsoid(c, (rx, rz, depth), n=12, rings=5, axis=nrm, ref=up), M["gem"], bone, "gem")
    left = nrm.cross(up)
    g = c + nrm * (depth * 0.82) + up * (rz * 0.38) + left * (rx * 0.3)
    s = min(rx, rz) * 0.22
    b.add(ellipsoid(g, (s, s * 1.3, s * 0.5), n=6, rings=3, axis=nrm, ref=up), M["glint"], bone, "gem")


# ---------------------------------------------------------------- weapons


def build_club(b, M):
    """Knobbed acacia war club: leather-wrapped grip with a pommel knob, the shaft swelling into a knotty head
    set with bronze studs (the level 2 text: "Now with spikes"), a bronze band at the neck."""
    b.add(ellipsoid((0, 0, 0.012), (0.024, 0.024, 0.016), n=12, rings=5), M["wood"], "root")
    b.add(spindle([(0.02, 0.019), (0.2, 0.02)], n=12, sub=1), M["leather"], "root")
    wrap(b, M["leather"], 0.03, 0.19, 0.021, 9)

    def knots(th, a):
        return 1 + a * (0.08 * math.sin(5 * th + 1.0) + 0.05 * math.sin(3 * th + 2.2))

    head = [(0.19, 0.019, 0.019, 0.0), (0.3, 0.023, 0.023, 0.2), (0.42, 0.034, 0.034, 0.6), (0.52, 0.046, 0.044, 1.0), (0.585, 0.05, 0.048, 1.0),
            (0.63, 0.036, 0.035, 0.8)]
    b.add(tube([(V((0, 0, z)), rx, ry, a) for z, rx, ry, a in head], sub=3, n=16, ref=V((0, 1, 0)), shape=knots, caps=(False, True), bulge=(0, 0.02)),
          M["wood"], "root")
    band(b, M["bronze_plain"], 0.4, 0.035, 0.018, n=16)
    band(b, M["bronze_dark"], 0.39, 0.036, 0.004, n=16)
    band(b, M["bronze_dark"], 0.41, 0.036, 0.004, n=16)
    # Studs: three staggered rings of short pyramidal spikes.
    for ring_i, (z, r, k) in enumerate(((0.47, 0.041, 7), (0.53, 0.048, 8), (0.59, 0.049, 7))):
        for j in range(k):
            a = 2 * math.pi * (j + 0.5 * ring_i) / k
            d = V((math.cos(a), math.sin(a), 0.15))
            b.add(cone(V((0, 0, z)) + d.normalized() * (r - 0.004), d, 0.026, 0.008, n=4), M["bronze_plain"], "root")
    b.add(cone(V((0, 0, 0.64)), V((0, 0, 1)), 0.02, 0.009, n=4), M["bronze_plain"], "root")


def build_sword(b, M):
    """Bronze short sword of a tomb guard: a leaf blade with a gold-inlaid midrib, a gold-capped ebony grip with rivets
    and a lunate ivory pommel."""
    blade = [(0.13, 0.027, 0.0065), (0.16, 0.025, 0.0065), (0.3, 0.023, 0.006), (0.42, 0.024, 0.0055), (0.52, 0.019, 0.005), (0.58, 0.011, 0.004),
             (0.615, 0.0015, 0.0015)]
    b.add(spindle(blade, n=8, shape=diamond, sub=3), M["blade"], "root")
    for s in (-1, 1):  # midrib ridge on both faces
        b.add(tube([(V((0, s * 0.0035, 0.15)), 0.0035, 0.0018), (V((0, s * 0.0028, 0.5)), 0.0025, 0.0014), (V((0, s * 0.001, 0.6)), 0.001, 0.0008)],
                   sub=2, n=6, ref=V((0, 1, 0))), M["gold"], "root")
    # Guard: a gold crescent cupping the blade base.
    guard = [(V((x, 0, 0.13 + 0.25 * x * x / 0.04)), 0.008 - 0.1 * abs(x), 0.011) for x in (-0.04, -0.02, 0.0, 0.02, 0.04)]
    b.add(tube(guard, sub=3, n=8, ref=V((0, 1, 0)), bulge=(0.003, 0.003)), M["gold"], "root")
    # Grip: ebony, gold bands at both ends, three rivets through the tang.
    b.add(spindle([(0.035, 0.012, 0.009), (0.08, 0.014, 0.01), (0.125, 0.012, 0.009)], n=12), M["ebony"], "root")
    band(b, M["gold_band"], 0.04, 0.013, 0.012)
    band(b, M["gold_band"], 0.12, 0.013, 0.012)
    for z in (0.065, 0.08, 0.095):
        for s in (-1, 1):
            b.add(ellipsoid((0, s * 0.0095, z), (0.0035, 0.0035, 0.002), n=8, rings=3, axis=V((0, s, 0)), ref=V((0, 0, 1))), M["gold"], "root")
    # Lunate pommel: an ivory crescent with the horns pointing down.
    arc = []
    for k in range(9):
        a = math.radians(15 + 150 * k / 8)
        taper = math.sin(math.radians(15 + 150 * k / 8))
        arc.append((V((0.034 * math.cos(a), 0, 0.034 * math.sin(a) - 0.004)), 0.004 + 0.007 * taper, 0.008 + 0.002 * taper))
    b.add(tube(arc, sub=2, n=8, ref=V((0, 1, 0)), bulge=(0.002, 0.002)), M["ivory"], "root")


def build_dagger(b, M):
    """Bronze dagger: a narrow leaf blade with a midrib, a cord-bound grip and a round bronze pommel."""
    blade = [(0.12, 0.018, 0.0055), (0.15, 0.019, 0.0055), (0.24, 0.015, 0.005), (0.3, 0.008, 0.0035), (0.34, 0.0012, 0.0012)]
    b.add(spindle(blade, n=8, shape=diamond, sub=3), M["blade"], "root")
    for s in (-1, 1):
        b.add(tube([(V((0, s * 0.003, 0.125)), 0.003, 0.0015), (V((0, s * 0.002, 0.3)), 0.0015, 0.001)], sub=2, n=6, ref=V((0, 1, 0))),
              M["gold"], "root")
    b.add(spindle([(0.1, 0.026, 0.006), (0.125, 0.028, 0.006)], n=8, sub=1), M["bronze_plain"], "root")  # the guard
    b.add(spindle([(0.03, 0.01), (0.065, 0.012), (0.1, 0.01)], n=10), M["ebony"], "root")
    wrap(b, M["cord"], 0.035, 0.095, 0.0115, 6)
    b.add(ellipsoid((0, 0, 0.018), (0.02, 0.02, 0.018), n=12, rings=5), M["bronze_plain"], "root")


def build_khopesh(b, M):
    """The khopesh: an ebony grip with gold bands, a straight dark bronze shank and the hooked sickle blade curving
    forward (+x) and down, the edge on the outer curve."""
    b.add(spindle([(0.0, 0.012, 0.009), (0.06, 0.014, 0.011), (0.13, 0.012, 0.01)], n=12), M["ebony"], "root")
    for z in (0.01, 0.05, 0.09, 0.125):
        band(b, M["gold_band"], z, 0.0135, 0.008)
    path = [(0.0, 0.13), (0.005, 0.22), (0.015, 0.3), (0.04, 0.38), (0.09, 0.45), (0.15, 0.49), (0.21, 0.5), (0.26, 0.47), (0.285, 0.42)]
    widths = [0.012, 0.014, 0.02, 0.028, 0.034, 0.036, 0.034, 0.024, 0.003]
    keys = [(V((x, 0, z)), w, 0.0055 if k < 2 else 0.004) for k, ((x, z), w) in enumerate(zip(path, widths))]
    b.add(tube(keys, sub=3, n=8, ref=V((0, 1, 0)), shape=diamond), M["bronze_dark"], "root")
    # The sharpened outer curve: a lighter strip along the blade's back edge.
    edge = []
    for k in range(3, len(path)):
        x, z = path[k]
        px, pz = path[k - 1]
        tx, tz = x - px, z - pz
        n = math.hypot(tx, tz)
        nx, nz = -tz / n, tx / n  # left normal: out of the hook
        edge.append((V((x + nx * widths[k] * 0.8, 0, z + nz * widths[k] * 0.8)), 0.004, 0.0045))
    b.add(tube(edge, sub=3, n=6, ref=V((0, 1, 0))), M["blade"], "root")


def axe_haft(b, M, length, lashings):
    """Wooden haft along Z with a leather-wrapped grip and cord lashings at the given heights."""
    b.add(spindle([(0.0, 0.016), (length * 0.5, 0.017), (length, 0.015)], n=10), M["wood"], "root")
    wrap(b, M["leather"], 0.02, 0.16, 0.0175, 8)
    for z in lashings:
        wrap(b, M["cord"], z - 0.018, z + 0.018, 0.0175, 4)


def build_epsilon_axe(b, M):
    """Epsilon axe: a long haft, the bronze crescent blade on three tangs lashed to it near the top (the openings
    between the tangs give it the shape of the letter)."""
    axe_haft(b, M, 0.7, (0.5, 0.58, 0.66))
    cx, cz, r = 0.035, 0.58, 0.12
    arc = []
    for k in range(13):
        a = math.radians(-62 + 124 * k / 12)
        w = 0.016 * (1 - 0.6 * abs(k - 6) / 6) + 0.004
        arc.append((V((cx + r * math.cos(a), 0, cz + r * math.sin(a))), w, 0.005))
    b.add(tube(arc, sub=2, n=8, ref=V((0, 1, 0)), shape=diamond), M["bronze_plain"], "root")
    for z in (0.5, 0.58, 0.66):  # the tangs, from the haft to the blade
        a = math.asin(max(-1, min(1, (z - cz) / r)))
        x = cx + r * math.cos(a) - 0.012
        b.add(place(box(x - 0.01, 0.007, 0.022), loc=((x + 0.01) / 2, 0, z)), M["bronze_plain"], "root")


def build_duckbill_axe(b, M):
    """Duckbill axe: a haft with a bronze blade at its top, reaching forward (+x) and narrowing like a bill, two long
    openings through it."""
    axe_haft(b, M, 0.62, (0.5, 0.6))
    z0, z1 = 0.47, 0.63  # the blade's height at the haft
    x0, x1 = 0.012, 0.14
    t = 0.008

    def zz(x, top):  # the blade narrows towards its edge
        k = (x - x0) / (x1 - x0)
        mid = (z0 + z1) / 2
        half = (z1 - z0) / 2 * (1 - 0.35 * k)
        return mid + half if top else mid - half

    def bar(xa, xb, za, zb):
        b.add(place(box(xb - xa, t, zb - za), loc=((xa + xb) / 2, 0, (za + zb) / 2)), M["bronze_plain"], "root")

    # A frame round two openings: the back, the middle and the edge upright, the top and bottom rails.
    bar(x0, x0 + 0.022, zz(x0, False), zz(x0, True))
    xm = (x0 + x1) / 2
    bar(xm - 0.008, xm + 0.008, zz(xm, False), zz(xm, True))
    bar(x1 - 0.03, x1, zz(x1, False), zz(x1, True))
    for top in (False, True):
        pts = [(x, zz(x, top)) for x in (x0, xm, x1)]
        for (xa, za), (xb, zb) in zip(pts, pts[1:]):
            b.add(rod(V((xa, 0, za + (-0.012 if top else 0.012))), V((xb, 0, zb + (-0.012 if top else 0.012))), 0.012, n=4), M["bronze_plain"], "root")
    b.add(place(box(0.008, t * 1.4, zz(x1, True) - zz(x1, False)), loc=(x1, 0, (z0 + z1) / 2)), M["blade"], "root")  # the edge


def build_mace(b, M):
    """Mace: a pear-shaped stone head bound with crossed leather straps on a cord-wrapped wooden haft."""
    b.add(spindle([(0.0, 0.016), (0.25, 0.017), (0.46, 0.015)], n=10), M["wood"], "root")
    wrap(b, M["cord"], 0.02, 0.2, 0.0175, 12)
    wrap(b, M["leather"], 0.38, 0.45, 0.017, 5)
    head = transform(decor.rock(V((0, 0, 0.53)), (0.07, 0.065, 0.075), seed=11, amp=0.06, n=14, rings=8),
                     lambda v: V((v.x * (0.75 + 0.25 * (v.z - 0.455) / 0.15), v.y * (0.75 + 0.25 * (v.z - 0.455) / 0.15), v.z)))
    b.add(head, M["stone"], "root")
    for a in (0.0, math.pi / 2):  # two straps crossing over the top
        pts = []
        for k in range(11):
            th = math.pi * k / 10
            pts.append(V((0.074 * math.cos(th) * math.cos(a), 0.074 * math.cos(th) * math.sin(a), 0.53 + 0.077 * math.sin(th))))
        b.add(tube([(p, 0.009, 0.003) for p in pts], sub=2, n=6, ref=V((0, 0, 1))), M["leather"], "root")


def build_spear(b, M):
    """Ash-shafted spear: bronze leaf blade with a midrib on a socket, a leather lashing with a red linen pennant
    below it, a bronze butt spike."""
    b.add(tube([(V((0, 0, 0.0)), 0.002, 0.002), (V((0, 0, 0.03)), 0.009, 0.009), (V((0, 0, 0.07)), 0.014, 0.014)], sub=2, n=10, caps=(False, True)),
          M["bronze_plain"], "root")
    band(b, M["bronze_dark"], 0.072, 0.0155, 0.01, n=10)
    b.add(spindle([(0.07, 0.0135), (0.8, 0.0145), (1.5, 0.013)], n=10), M["ash"], "root")
    wrap(b, M["leather"], 1.42, 1.5, 0.015, 7)
    # Pennant: two red linen streamers tied under the socket, fluttering towards +x.
    for s, (length, phase) in enumerate(((0.26, 0.0), (0.2, 1.3))):
        pts = []
        for k in range(9):
            t = k / 8
            pts.append(V((0.012 + length * t * 0.55, 0.004 * (s * 2 - 1), 1.44 - length * t * 0.8 + 0.02 * math.sin(6 * t + phase))))
        b.add(tube([(p, 0.012 * (1 - 0.6 * k / 8), 0.0015) for k, p in enumerate(pts)], sub=2, n=6, ref=V((0, 1, 0))), M["linen_red"], "root")
    # Socket and blade.
    b.add(spindle([(1.49, 0.017), (1.56, 0.015), (1.6, 0.011)], n=12), M["bronze"], "root")
    band(b, M["bronze_dark"], 1.495, 0.0185, 0.012, n=12)
    blade = [(1.59, 0.012, 0.007), (1.63, 0.036, 0.007), (1.68, 0.042, 0.0065), (1.74, 0.034, 0.006), (1.8, 0.018, 0.005), (1.855, 0.0015, 0.0015)]
    b.add(spindle(blade, n=8, shape=diamond, sub=3), M["blade"], "root")
    for s in (-1, 1):
        b.add(tube([(V((0, s * 0.004, 1.6)), 0.006, 0.003), (V((0, s * 0.003, 1.72)), 0.004, 0.002), (V((0, s * 0.001, 1.84)), 0.001, 0.001)],
                   sub=2, n=6, ref=V((0, 1, 0))), M["bronze_dark"], "root")


def build_leitis_spear(b, M):
    """The duke's guards' spear (plan leitis-gear): a long ash shaft with a steel butt, a red leather-bound grip, a
    long socket with two langets and a narrow leaf blade with a midrib; no pennant."""
    b.add(spindle([(0.0, 0.002), (0.05, 0.010), (0.10, 0.0145)], n=10), M["steel_dark"], "root")
    b.add(spindle([(0.09, 0.0135), (0.9, 0.0145), (1.62, 0.013)], n=10), M["ash"], "root")
    wrap(b, M["red"], 0.80, 1.02, 0.0155, 24)
    for z in (0.79, 1.03):
        band(b, M["gold"], z, 0.0175, 0.012, n=12)
    b.add(spindle([(1.52, 0.0175), (1.62, 0.016), (1.70, 0.010)], n=12), M["steel"], "root")
    band(b, M["gold"], 1.525, 0.0195, 0.012, n=12)
    for s in (-1, 1):
        b.add(tube([(V((0, s * 0.0145, 1.36)), 0.005, 0.0025), (V((0, s * 0.0155, 1.53)), 0.006, 0.003)], sub=1, n=6, ref=V((0, 1, 0))), M["steel_dark"], "root")
    blade = [(1.69, 0.010, 0.007), (1.74, 0.024, 0.0075), (1.80, 0.030, 0.007), (1.90, 0.024, 0.006), (2.00, 0.012, 0.0045), (2.06, 0.0015, 0.0015)]
    b.add(spindle(blade, n=8, shape=diamond, sub=3), M["steel_blade"], "root")


BOW_H, BOW_DEPTH = 0.6, 0.15  # half height, belly depth
BOW_FLEX = 0.1  # the tips bend back this far at full draw
BOW_NOCK_DRAWN = -0.4  # x of the string's centre at full draw (the grip is at BOW_DEPTH)
ARROW_REST = V((0, -0.03, 0.025))  # the nocked arrow passes the grip on the camera side, just above the fist
ARROW_LEN = 0.75


COMPOSITE_H = 0.55  # half height: shorter than the self-bow


def bow_point(t, draw=0.0, composite=False):
    """Limb centre line, t in -1..1 (bottom to top): an arc bulging to +x with tips recurving back, bent further back
    as the bow is drawn (draw 0..1). The composite bow's grip sits back towards the string between two humps, its
    tips recurve harder."""
    if composite:
        hump = 0.55 + 0.45 * (1 - math.exp(-(t / 0.32) ** 2))
        x = 0.17 * (1 - t * t) * hump - 0.05 * t ** 10 - BOW_FLEX * draw * t * t
        return V((x, 0, COMPOSITE_H * t * (1 - 0.04 * t * t - 0.05 * draw * t * t)))
    x = BOW_DEPTH * (1 - t * t) - 0.02 * t ** 8 - BOW_FLEX * draw * t * t
    return V((x, 0, BOW_H * t * (1 - 0.04 * t * t - 0.05 * draw * t * t)))


def build_arrow(b, M):
    """Reed arrow along +Z, nock at 0: a bronze leaf head on a sinew-bound foreshaft, three red-barred fletches.
    Thicker than a real one so it reads at the game's zoom."""
    L = ARROW_LEN
    b.add(spindle([(0.0, 0.011), (0.3, 0.012), (L - 0.07, 0.011)], n=8), M["reed"], "root")
    b.add(spindle([(-0.006, 0.007), (0.004, 0.013), (0.016, 0.013)], n=8, sub=1), M["ebony"], "root")  # the nock
    for z in (0.03, 0.2, L - 0.085):
        band(b, M["sinew"], z, 0.0135, 0.014, n=8)
    b.add(spindle([(L - 0.08, 0.012, 0.007), (L - 0.055, 0.034, 0.007), (L - 0.03, 0.028, 0.005), (L, 0.001, 0.001)],
                  n=8, shape=diamond, sub=2), M["blade"], "root")
    for k in range(3):
        a = math.radians(90 + 120 * k)
        out = V((math.cos(a), math.sin(a), 0))
        vane = []
        for z, h in ((0.035, 0.005), (0.06, 0.02), (0.15, 0.024), (0.19, 0.005)):
            vane.append((out * (0.011 + h / 2) + V((0, 0, z)), 0.002, h / 2))
        b.add(tube(vane, sub=2, n=6, ref=out), M["fletch"], "root")


def build_bow(b, M, draw=1.0, composite=False):
    """Self bow of acacia: limbs tapering from a leather-wrapped grip to gold-capped nocks, gold bands on the limbs,
    a sinew string between the tips, pulled back to BOW_NOCK_DRAWN at draw 1 with an arrow on it (no arrow at 0:
    collapsed onto the nock point). The composite bow: red-brown wood and horn under birch bark bands, horn tips,
    the double curve of bow_point."""
    keys = []
    for k in range(25):
        t = -1 + 2 * k / 24
        w = 0.016 - 0.009 * abs(t) ** 1.3  # across the bow (y)
        d = 0.012 - 0.006 * abs(t) ** 1.3  # front to back (x)
        keys.append((bow_point(t, draw, composite), d, w))
    b.add(tube(keys, sub=2, n=10, ref=V((0, 1, 0))), M["redwood" if composite else "wood"], "root")
    # Grip wrap and limb bands (short tubes along the curve).
    def along(t0, t1, grow, mat, n=10):
        ks = []
        for k in range(5):
            t = t0 + (t1 - t0) * k / 4
            w = 0.016 - 0.009 * abs(t) ** 1.3 + grow
            d = 0.012 - 0.006 * abs(t) ** 1.3 + grow
            ks.append((bow_point(t, draw, composite), d, w))
        b.add(tube(ks, sub=1, n=n, ref=V((0, 1, 0))), mat, "root")

    along(-0.14, 0.14, 0.004, M["leather"])
    if composite:
        for t0, t1 in ((-0.5, -0.36), (0.36, 0.5), (-0.97, -0.84), (0.84, 0.97)):
            along(t0, t1, 0.002, M["bark"])
    else:
        for t in (-0.62, -0.2, 0.2, 0.62):
            along(t - 0.03, t + 0.03, 0.002, M["gold_band"])
    tips = []
    for t in (-1, 1):
        p = bow_point(t, draw, composite)
        b.add(ellipsoid(p + V((0, 0, 0.006 * t)), (0.009, 0.009, 0.014), n=10, rings=5), M["horn" if composite else "gold"], "root")
        tips.append(p + V((-0.004, 0, -0.006 * t)))
    rest_x = (tips[0].x + tips[1].x) / 2
    nock = V((rest_x + (BOW_NOCK_DRAWN - rest_x) * draw, 0, ARROW_REST.z))
    for tip in tips:  # two halves, so the string can bend at the nock
        b.add(rod(tip, nock, 0.0022, n=6), M["sinew"], "root")
    arrow = Builder()
    build_arrow(arrow, M)
    # Lying along +x from the string; frame 0 has it collapsed on the nock (same vertex count in every frame).
    arrow.verts = [nock + V((0, ARROW_REST.y, 0)) + (V((v.z, v.y, -v.x)) if draw > 0 else V((0, 0, 0))) for v in arrow.verts]
    merge(b, arrow)


def build_composite_bow(b, M, draw=1.0):
    build_bow(b, M, draw, composite=True)


DUNG_R = 0.04


def build_dung_ball(b, M):
    """The giant scarab's dung ball: a lumpy ball of dung with bits of straw sticking out. The engine draws it at the
    roller's RollRules::radius (its height is the diameter) and spins it as it rolls."""
    c = V((0, 0, DUNG_R * 1.25))  # no lump flattened on the floor: it rolls
    b.add(decor.rock(c, (DUNG_R, DUNG_R, DUNG_R), seed=11, amp=0.12, n=16, rings=10), M["dung"], "root")
    for k in range(14):  # clumps pressed on, so it reads as packed dung, not a stone
        a, e = 2.4 * k + 0.7, math.asin(-0.9 + 1.8 * ((k * 0.381 + 0.2) % 1.0))
        d = V((math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)))
        r = DUNG_R * (0.24 + 0.10 * ((k * 0.73) % 1.0))
        b.add(decor.rock(c + d * DUNG_R * 0.84, (r, r, r), seed=20 + k, amp=0.2, n=8, rings=5), M["dung"], "root")
    for k in range(9):  # straws: in through the surface, out at a slant
        a, e = 2.4 * k, math.asin(-0.8 + 1.6 * ((k * 0.618) % 1.0))
        d = V((math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)))
        side = d.cross(V((0, 0, 1)) if abs(d.z) < 0.9 else V((1, 0, 0))).normalized()
        out = (d + side * 0.6).normalized()
        b.add(decor.rod(c + d * DUNG_R * 0.8, c + d * DUNG_R * 0.95 + out * DUNG_R * 0.45, 0.0022, 0.0015, n=5), M["reed"], "root")


def build_crossbow(b, M, steel=False):
    """A crossbow (plan crossbow-skill), upright: the butt at the bottom, the bow and the stirrup at the top, its deck
    (groove, nut, string) to the camera (-y), the trigger lever behind. A yew stock and a red wooden bow, lashed
    with cord; `steel`: a steel bow on red wood, bone inlays and steel bands."""
    stock, y = M["redwood" if steel else "wood"], V((0, 1, 0))
    b.add(tube([(V((0, 0, z)), dx, dy) for z, dx, dy in ((0.0, 0.017, 0.03), (0.02, 0.02, 0.034), (0.2, 0.018, 0.03), (0.42, 0.02, 0.026),
                                                       (0.52, 0.024, 0.026), (0.6, 0.021, 0.023), (0.79, 0.019, 0.022), (0.8, 0.015, 0.018))],
               sub=2, n=12, ref=y), stock, "root")

    def limb(t):
        return V((0.33 * math.sin(1.15 * t) / math.sin(1.15), -0.02, 0.75 - 0.14 * t * t))
    keys = [(limb(-1 + 2 * k / 24), 0.013 - 0.006 * abs(-1 + 2 * k / 24), 0.017 - 0.008 * abs(-1 + 2 * k / 24)) for k in range(25)]
    b.add(tube(keys, sub=2, n=10, ref=y), M["steel" if steel else "redwood"], "root")
    for s in (-1, 1):
        tip = limb(s)
        b.add(ellipsoid(tip, (0.009, 0.009, 0.012), n=10, rings=5), M["steel_dark" if steel else "horn"], "root")
        b.add(rod(tip, V((0, -0.027, tip.z - 0.004)), 0.0032, n=6), M["sinew"], "root")
        # the lashing (steel: straps) that holds the bow to the stock
        b.add(tube([(V((s * 0.03, -0.02, 0.742)), 0.017, 0.021), (V((s * 0.012, -0.02, 0.75)), 0.019, 0.026)], sub=1, n=10, ref=y),
              M["steel_dark" if steel else "flax"], "root")
        b.add(rod(V((s * 0.022, -0.03, 0.775)), V((-s * 0.022, -0.03, 0.722)), 0.006, n=6), M["steel_dark" if steel else "flax"], "root")
    b.add(rod(V((0, -0.0235, 0.52)), V((0, -0.021, 0.71)), 0.0045, n=6), M["ebony"], "root")  # the bolt's groove
    b.add(ellipsoid(V((0, -0.024, 0.5)), (0.012, 0.012, 0.014), n=12, rings=6), M["ivory"], "root")  # the nut
    b.add(tube([(V((0, 0.024, 0.49)), 0.005, 0.004), (V((0, 0.05, 0.42)), 0.005, 0.004), (V((0, 0.05, 0.2)), 0.004, 0.004)], sub=3, n=6,
               ref=V((1, 0, 0))), M["steel_dark"], "root")
    ring = [(V((0.036 * math.cos(2 * math.pi * k / 16), 0, 0.832 + 0.04 * math.sin(2 * math.pi * k / 16))), 0.0045, 0.0045) for k in range(16)]
    b.add(tube(ring, sub=1, n=6, ref=y, closed=True), M["steel_dark"], "root")
    if steel:
        for z in (0.05, 0.36):  # bands
            b.add(tube([(V((0, 0, z - 0.008)), 0.0215, 0.0355), (V((0, 0, z + 0.008)), 0.0215, 0.0355)], sub=1, n=12, ref=y), M["steel"], "root")
        for z in (0.12, 0.17, 0.22, 0.27):
            b.add(ellipsoid(V((0, -0.03, z)), (0.007, 0.004, 0.016), n=10, rings=5), M["ivory"], "root")


def build_steel_crossbow(b, M):
    build_crossbow(b, M, steel=True)


def build_throwing_stick(b, M):
    """Hunting throwing stick of acacia, flat and gently bent, painted with red and blue bands and a gold tip band;
    the grip at the bottom, the bend towards +x."""
    keys = []
    for k in range(13):
        t = k / 12
        a = t * 1.15  # radians of bend
        r = 0.42
        p = V((r * (1 - math.cos(a)) * 0.8, 0, r * math.sin(a) * 1.25))
        w = 0.021 if 0.15 < t < 0.95 else 0.017
        keys.append((p, 0.022 if t > 0.1 else 0.018, w * 0.45))
    b.add(tube(keys, sub=2, n=10, ref=V((0, 1, 0))), M["wood"], "root")
    for t0, mat in ((0.0, "leather"), (0.48, "red"), (0.55, "blue"), (0.62, "red"), (0.93, "gold")):
        ks = []
        for k in range(3):
            t = t0 + 0.035 * k
            a = t * 1.15
            ks.append((V((0.42 * (1 - math.cos(a)) * 0.8, 0, 0.42 * math.sin(a) * 1.25)), 0.0245, 0.0115))
        if mat == "leather":
            ks = [(V((0, 0, z)), 0.021, 0.012) for z in (0.0, 0.05, 0.1)]
        b.add(tube(ks, sub=1, n=10, ref=V((0, 1, 0))), M[mat], "root")


JAVELIN_LEN = 1.3


def build_javelin(b, M):
    """Throwing javelin: a slim ash shaft, a long bronze head with a midrib on a socket, a cord grip at the balance
    point, a small bronze butt cap."""
    L = JAVELIN_LEN
    b.add(spindle([(0.0, 0.007), (0.02, 0.0105)], n=10, sub=1), M["bronze_plain"], "root")
    b.add(spindle([(0.015, 0.0105), (0.6, 0.0115), (L - 0.27, 0.0105)], n=10), M["ash"], "root")
    wrap(b, M["cord"], 0.52, 0.68, 0.012, 9)
    b.add(spindle([(L - 0.28, 0.0125), (L - 0.22, 0.011)], n=12), M["bronze"], "root")
    band(b, M["bronze_dark"], L - 0.275, 0.0135, 0.01, n=12)
    blade = [(L - 0.23, 0.01, 0.007), (L - 0.19, 0.03, 0.0075), (L - 0.12, 0.028, 0.0065), (L - 0.05, 0.015, 0.005), (L, 0.0015, 0.0015)]
    b.add(spindle(blade, n=8, shape=diamond, sub=3), M["blade"], "root")
    for s in (-1, 1):
        b.add(tube([(V((0, s * 0.004, L - 0.22)), 0.005, 0.0025), (V((0, s * 0.003, L - 0.1)), 0.0035, 0.0018), (V((0, s * 0.001, L - 0.01)), 0.001, 0.001)],
                   sub=2, n=6, ref=V((0, 1, 0))), M["bronze_dark"], "root")


SCEPTRE_LEN = 1.45


def build_was_sceptre(b, M):
    """The lector priest's was-sceptre (plan lector-priest), as the Anubis's (anubis.py): a straight ebony staff, a
    forked gold foot, gold and lapis bands under the head, and at the top the slanted head of the Seth animal, its long
    snout forward (+x, towards the enemy), two square ears up. The bolt leaves the snout."""
    L = SCEPTRE_LEN
    for s in (-1, 1):  # the fork, its tips the lowest point
        b.add(tube([(V((0, 0, 0.11)), 0.012, 0.012), (V((0.012 * s, 0, 0.05)), 0.009, 0.009), (V((0.032 * s, 0, 0.0)), 0.0055, 0.0055)],
                   sub=2, n=8, bulge=(0, 0.002)), M["gold"], "root")
    band(b, M["gold_band"], 0.115, 0.0135, 0.02, n=12)
    b.add(spindle([(0.105, 0.0115), (0.75, 0.0135), (L - 0.06, 0.012)], n=10), M["ebony"], "root")
    band(b, M["gold"], L - 0.075, 0.0145, 0.02, n=12)
    band(b, M["blue"], L - 0.055, 0.0145, 0.02, n=12)
    band(b, M["gold"], L - 0.035, 0.0145, 0.02, n=12)
    head = [(V((0, 0, L - 0.03)), 0.014, 0.014), (V((0.012, 0, L + 0.012)), 0.017, 0.02), (V((0.05, 0, L + 0.028)), 0.012, 0.016),
            (V((0.1, 0, L + 0.018)), 0.007, 0.009), (V((0.125, 0, L + 0.008)), 0.004, 0.005)]
    b.add(tube(head, sub=3, n=10, ref=V((0, 1, 0)), bulge=(0.004, 0.003)), M["gold"], "root")
    for s in (-1, 1):  # the ears, flat, up from the back of the head
        ear = [(V((-0.002, 0.007 * s, L + 0.025)), 0.008, 0.003), (V((-0.006, 0.008 * s, L + 0.06)), 0.009, 0.0025), (V((-0.008, 0.008 * s, L + 0.075)), 0.006, 0.002)]
        b.add(tube(ear, sub=1, n=6, ref=V((0, 1, 0))), M["gold_band"], "root")


# ---------------------------------------------------------------- potion and chest


# The potion vessels (POTION_MODELS), about the flask's size: up to 0.19 high, standing on z = 0. Several potions share
# a vessel; each potion bakes its own texture on it (POTIONS): the liquid colour ("liquid", "liquid_dark") and any
# palette key it overrides. The glass vessels (GLASS_VESSELS: flask, lotus jar, cobra vial; plan potion-glass-vessels)
# build their see-through glass shell into b.glass, its own mesh and texture (<vessel>_glass), which the engine draws as
# the item's second part over the opaque bits and the liquid, a closed mesh of its own up to the shoulder.
GLASS_THICK = 0.0016  # the shell's wall, so the rim reads
GLASS_GAP = 0.0006  # between the wall's inside and the liquid


def offset_profile(profile, d):
    """The (r, z) profile moved d to its left (inwards, for a profile running up its outside), r kept >= 0."""
    out = []
    for i, (r, z) in enumerate(profile):
        (r0, z0), (r1, z1) = profile[max(i - 1, 0)], profile[min(i + 1, len(profile) - 1)]
        tr, tz = r1 - r0, z1 - z0
        k = math.hypot(tr, tz) or 1.0
        out.append((max(r - d * tz / k, 0.0), z + d * tr / k))
    return out


def glass_vessel(b, M, outer, liquid_top, n=20, rim=0):
    """The glass shell over the outer profile (bottom to rim, running up) into b.glass, and the liquid inside it up to
    liquid_top into b: a closed lathe, its flat top the liquid line. The shell is one surface (one layer of glass over
    the liquid), its wall thick only in the last rim points, so an open mouth reads."""
    inner = offset_profile(outer, GLASS_THICK)
    shell = outer + list(reversed(inner[len(inner) - rim:])) if rim else outer
    revolve(b.glass, M, shell, ["glass_shell"] * (len(shell) - 1), n=n)
    wet = offset_profile(outer, GLASS_THICK + GLASS_GAP)
    pts = []
    for (r0, z0), (r1, z1) in zip(wet, wet[1:]):
        pts.append((r0, z0))
        if z0 <= liquid_top < z1:
            t = (liquid_top - z0) / (z1 - z0)
            pts.append((r0 + (r1 - r0) * t, liquid_top))
            break
    liquid = ([(0.0, pts[0][1])] if pts[0][0] > 0 else []) + pts + [(0.0, liquid_top)]
    revolve(b, M, liquid, ["liquid"] * (len(liquid) - 1), n=n)


def build_potion_flask(b, M):
    """Round-bottomed glass flask filled to the shoulder, a long neck with a rolled lip, a cork with a wax cap and a cord
    tied round the neck. Plain: the lesser potions."""
    body_r, body_c = 0.05, 0.055
    liquid_top = body_c + 0.034  # high: a chest hides the bottom
    outer = []
    for k in range(13):  # bottom pole to the shoulder
        a = math.radians(-90 + 150 * k / 12)
        outer.append((body_r * math.cos(a), body_c + body_r * math.sin(a)))
    outer = [(0.0, body_c - body_r)] + outer[1:] + [(0.016, 0.115), (0.014, 0.125), (0.014, 0.15), (0.019, 0.153), (0.019, 0.159), (0.0155, 0.161)]
    glass_vessel(b, M, outer, liquid_top, n=20, rim=4)  # the rolled lip
    # Cork and wax cap.
    b.add(spindle([(0.145, 0.0115), (0.175, 0.0125)], n=12, sub=1, bulge=(0, 0.002)), M["cork"], "root")
    b.add(transform(ellipsoid((0, 0, 0.176), (0.016, 0.016, 0.008), n=14, rings=4), lambda v: V((v.x, v.y, max(v.z, 0.169)))), M["wax"], "root")
    # Cord round the neck with two hanging ends.
    band(b, M["flax"], 0.13, 0.0155, 0.004, n=14)
    band(b, M["flax"], 0.136, 0.0152, 0.004, n=14)
    for s in (-1, 1):
        pts = [V((0.004 * s, -0.015, 0.132)), V((0.008 * s, -0.019, 0.12)), V((0.012 * s, -0.021, 0.105))]
        b.add(tube([(p, 0.0022, 0.0022) for p in pts], sub=2, n=6, ref=V((0, 0, 1))), M["flax"], "root")


def build_potion_lotus(b, M):
    """Tall glass jar on a gold foot: an ovoid belly full to the shoulder, a slim neck that opens into a lotus flower of faience
    petals round a dark mouth, two small gold handles, a band of glyphs on the shoulder. The larger potions."""
    revolve(b, M, [(0.0, 0.0), (0.03, 0.0), (0.031, 0.004), (0.026, 0.009), (0.02, 0.014), (0.0, 0.014)], ["gold"] * 5, n=24)  # foot
    outer = [(0.02, 0.0125), (0.034, 0.026), (0.044, 0.045), (0.047, 0.062), (0.044, 0.08), (0.038, 0.092), (0.031, 0.1),  # belly
             (0.022, 0.108), (0.013, 0.118), (0.011, 0.13), (0.011, 0.147)]  # shoulder, neck
    glass_vessel(b, M, outer, 0.1, n=24)
    flare = [(0.0105, 0.144), (0.016, 0.156), (0.025, 0.167), (0.032, 0.176), (0.028, 0.177), (0.0, 0.171)]  # the mouth
    revolve(b, M, flare, ["faience"] * 3 + ["gold", "enamel"], n=24)
    revolve(b, M, [(0.0318, 0.1), (0.0228, 0.108)], ["glyphs"], n=24)  # painted on the shoulder, over the glass
    band(b, M["gold"], 0.0145, 0.0205, 0.004, n=24)
    band(b, M["gold"], 0.1, 0.0315, 0.003, n=24)  # the liquid line
    band(b, M["gold"], 0.146, 0.0122, 0.004, n=16)
    # Lotus petals: pointed leaves round the flare, leaning out, a second row between them.
    for row, (n, z0, lean, length) in enumerate(((8, 0.146, 0.55, 0.036), (8, 0.15, 0.85, 0.03))):
        for k in range(n):
            a = 2 * math.pi * (k + 0.5 * row) / n
            out = V((math.cos(a), math.sin(a), 0))
            d = (out * math.sin(lean) + V((0, 0, math.cos(lean)))).normalized()
            base = V((0, 0, z0)) + out * 0.012
            keys = [(base, 0.004, 0.0012), (base + d * length * 0.45, 0.0075, 0.0016), (base + d * length, 0.001, 0.0008)]
            nrm = out - out.dot(d) * d
            b.add(tube(keys, sub=3, n=8, ref=nrm.normalized()), M["faience"], "root")
    # Two small loop handles from the shoulder to the neck.
    for s in (-1, 1):
        pts = [V((s * 0.033, 0, 0.098)), V((s * 0.043, 0, 0.115)), V((s * 0.032, 0, 0.133)), V((s * 0.0115, 0, 0.136))]
        b.add(tube([(p, 0.0032, 0.0032) for p in pts], sub=3, n=8, ref=V((0, 1, 0))), M["gold"], "root")


def build_potion_pilgrim(b, M):
    """Flat round faience "New Year flask", glazed in the potion's colour: gold rings and a gold boss on both faces,
    a short neck with a lotus-bud stopper, two loop handles, a small oval foot."""
    t, r = 0.026, 0.062
    face = [(0.0, -t), (0.007, -t), (0.014, -0.0248), (0.02, -0.0236), (0.03, -0.0215), (0.036, -0.0196), (0.046, -0.0156),
            (0.05, -0.0132), (0.057, -0.0082), (r, 0.0)]
    face_mats = ["gold", "gold", "liquid", "liquid", "gold", "liquid", "liquid", "gold", "liquid"]
    profile = face + [(pr, -pz) for pr, pz in reversed(face[:-1])]  # the back face, mirrored
    mats = face_mats + list(reversed(face_mats))
    cz = 0.074
    revolve(b, M, profile, mats, n=32, r=rot(x=-90), loc=(0, 0, cz))
    b.add(spindle([(0.0, 0.019, 0.013), (0.016, 0.021, 0.014)], n=16, sub=1), M["liquid_dark"], "root")  # the foot
    b.add(spindle([(cz + r - 0.006, 0.0125), (cz + r + 0.02, 0.01), (cz + r + 0.024, 0.0135), (cz + r + 0.027, 0.0135)], n=14, sub=2), M["liquid"], "root")
    top = cz + r + 0.027
    b.add(ellipsoid((0, 0, top + 0.009), (0.0105, 0.0105, 0.013), n=12, rings=6), M["gold"], "root")
    band(b, M["gold"], top + 0.001, 0.0128, 0.003, n=14)
    for s in (-1, 1):
        pts = [V((s * 0.012, 0, cz + r + 0.012)), V((s * 0.03, 0, cz + r + 0.014)), V((s * 0.038, 0, cz + r - 0.006)), V((s * 0.034, 0, cz + r - 0.02))]
        b.add(tube([(p, 0.0042, 0.0042) for p in pts], sub=3, n=8, ref=V((0, 1, 0))), M["liquid_dark"], "root")


def build_potion_canopic(b, M):
    """Squat alabaster canopic jar, a band of glyphs between two glazed bands in the potion's colour round the belly,
    the lid the falcon head of Qebehsenuef with a striped wig."""
    profile = [(0.0, 0.0), (0.036, 0.0), (0.039, 0.004), (0.046, 0.02), (0.052, 0.04), (0.053, 0.05), (0.052, 0.06),
               (0.05, 0.068), (0.047, 0.077), (0.042, 0.086), (0.038, 0.09), (0.04, 0.093), (0.0, 0.094)]
    mats = ["alabaster"] * 4 + ["liquid", "glyphs", "liquid"] + ["alabaster"] * 3 + ["gold", "alabaster"]
    revolve(b, M, profile, mats, n=28)
    revolve(b, M, [(0.0, 0.093), (0.041, 0.093), (0.04, 0.099), (0.033, 0.106), (0.0, 0.108)], ["alabaster"] * 4, n=28)  # lid
    head = V((0, 0, 0.134))
    b.add(ellipsoid(head + V((0, 0.004, 0)), (0.028, 0.029, 0.03), n=16, rings=8), M["wig"], "root")
    for s in (-1, 1):  # lappets down to the shoulders
        keys = [(head + V((s * 0.02, -0.006, -0.002)), 0.008, 0.006), (head + V((s * 0.022, -0.012, -0.022)), 0.009, 0.005),
                (head + V((s * 0.022, -0.014, -0.032)), 0.009, 0.004)]
        b.add(tube(keys, sub=2, n=8, ref=V((0, 1, 0))), M["wig"], "root")
    b.add(ellipsoid(head + V((0, -0.012, 0.002)), (0.019, 0.02, 0.022), n=14, rings=7), M["feathers"], "root")  # the face
    beak = [(head + V((0, -0.03, 0.004)), 0.007, 0.006), (head + V((0, -0.041, -0.002)), 0.0045, 0.004),
            (head + V((0, -0.043, -0.01)), 0.0012, 0.0012)]
    b.add(tube(beak, sub=3, n=8, ref=V((0, 0, 1))), M["beak"], "root")
    for s in (-1, 1):
        eye = head + V((s * 0.012, -0.028, 0.008))
        b.add(ellipsoid(eye, (0.0045, 0.0035, 0.0028), n=8, rings=4, axis=V((s * 0.35, -1, 0)), ref=V((0, 0, 1))), M["enamel"], "root")


def build_potion_cobra(b, M):
    """Slim glass vial on a gold foot, a gold rearing cobra coiled round it: its hood, spread over the mouth, is the
    stopper. The snake potions (antidote, lesser and greater resistance)."""
    revolve(b, M, [(0.0, 0.0), (0.024, 0.0), (0.026, 0.004), (0.022, 0.009), (0.019, 0.012), (0.0, 0.012)], ["gold"] * 5, n=20)  # foot
    outer = [(0.019, 0.011), (0.02, 0.03), (0.02, 0.1), (0.017, 0.112), (0.011, 0.12), (0.011, 0.1345)]
    glass_vessel(b, M, outer, 0.112, n=20)
    revolve(b, M, [(0.0105, 0.133), (0.0145, 0.137), (0.012, 0.139), (0.0, 0.138)], ["gold"] * 3, n=20)  # the lip
    band(b, M["gold"], 0.112, 0.0172, 0.0025, n=20)  # the liquid line
    # The coil: two turns up the vial, the tail thin at the foot, then up the back of the neck.
    keys = []
    turns, z0, z1, steps = 2.0, 0.016, 0.104, 28
    for k in range(steps + 1):
        u = k / steps
        a = math.radians(90) + 2 * math.pi * turns * u
        rr = 0.0245 - 0.0035 * u * u
        th = 0.0012 + 0.0038 * min(1, u * 1.6)
        keys.append((V((rr * math.cos(a), rr * math.sin(a), z0 + (z1 - z0) * u)), th, th * 0.85))
    keys += [(V((0, 0.019, 0.115)), 0.0052, 0.0044), (V((0, 0.017, 0.13)), 0.0055, 0.0045), (V((0, 0.012, 0.143)), 0.0055, 0.0045)]
    b.add(tube(keys, sub=2, n=8, ref=V((0.5, 0.5, 0.7))), M["scales"], "root")  # ref never along the coil
    # The hood over the mouth (the stopper), the head in front of its top, eyes and a ruby on the hood.
    b.add(ellipsoid((0, 0.004, 0.152), (0.021, 0.0055, 0.027), n=16, rings=8), M["hood"], "root")
    b.add(ellipsoid((0, -0.004, 0.17), (0.008, 0.011, 0.0065), n=12, rings=6, axis=V((0, -1, 0.35)), ref=V((0, 0, 1))), M["gold"], "root")
    for s in (-1, 1):
        b.add(ellipsoid((s * 0.0055, -0.009, 0.173), (0.0018, 0.0018, 0.0018), n=6, rings=3), M["enamel"], "root")
    gem(b, M, (0, -0.0035, 0.1555), (0, -1, 0), 0.0045, 0.006, 0.0025, bezel=0.0015)


def build_potion_ankh(b, M):
    """Ankh-shaped vessel full of liquid, opaque (it reads as glazed faience; not in GLASS_VESSELS): the stem flares to a
    flat foot, the arms flare at the ends, the loop on top is the neck with a gold mouth and stopper; gold caps, a band
    of glyphs, a gold knot where the arms cross."""
    stem = [(V((0, 0, 0.0)), 0.026, 0.014), (V((0, 0, 0.012)), 0.021, 0.012), (V((0, 0, 0.05)), 0.0145, 0.0105),
            (V((0, 0, 0.098)), 0.011, 0.0095)]
    b.add(tube(stem, sub=4, n=16, ref=V((0, 1, 0))), M["liquid"], "root")
    b.add(tube([(V((0, 0, -0.0001)), 0.0275, 0.0152), (V((0, 0, 0.005)), 0.0272, 0.015)], sub=1, n=16, ref=V((0, 1, 0))), M["gold"], "root")
    b.add(tube([(V((0, 0, 0.03)), 0.0178, 0.012), (V((0, 0, 0.07)), 0.0133, 0.0103)], sub=1, n=16, ref=V((0, 1, 0))), M["glyphs"], "root")
    za = 0.105
    for s in (-1, 1):
        arm = [(V((0, 0, za)), 0.0095, 0.011), (V((s * 0.03, 0, za)), 0.0095, 0.0115), (V((s * 0.05, 0, za)), 0.011, 0.018)]  # depth, height
        b.add(tube(arm, sub=3, n=14, ref=V((0, 0, 1))), M["liquid"], "root")
        b.add(tube([(V((s * 0.0495, 0, za)), 0.0115, 0.0185), (V((s * 0.0535, 0, za)), 0.0115, 0.0185)], sub=1, n=14, ref=V((0, 0, 1))), M["gold"], "root")
    b.add(ellipsoid((0, 0, za), (0.016, 0.0125, 0.017), n=14, rings=7), M["gold"], "root")  # the knot
    # The loop: an upright oval of glass, the liquid in its lower half.
    lc, lw, lh = V((0, 0, 0.142)), 0.024, 0.03

    def arc(a0, a1, steps=12):
        return [(lc + V((lw * math.cos(a), 0, lh * math.sin(a))), 0.0085, 0.0085)
                for a in (a0 + (a1 - a0) * k / steps for k in range(steps + 1))]

    b.add(tube(arc(0, math.pi), sub=2, n=10, ref=V((0, 1, 0)), caps=(False, False)), M["glass"], "root")
    b.add(tube(arc(math.pi, 2 * math.pi), sub=2, n=10, ref=V((0, 1, 0)), caps=(False, False)), M["liquid"], "root")
    top = lc.z + lh  # the mouth on the loop's top and a gold stopper
    b.add(spindle([(top - 0.004, 0.0095), (top + 0.007, 0.0085), (top + 0.009, 0.011), (top + 0.012, 0.011)], n=14, sub=1), M["gold"], "root")
    b.add(ellipsoid((0, 0, top + 0.016), (0.008, 0.008, 0.008), n=12, rings=6), M["gold"], "root")


def build_potion_hes(b, M):
    """Hes vase (plan fire-ward-potion): the tall libation jar water was poured from for the gods, opaque glazed faience
    in the potion's colour (not in GLASS_VESSELS). A slim body swelling to a high shoulder on a small foot, a curved
    spout rising from the shoulder (+x), a short neck with a rolled lip, a domed lid with a knob; gold bands at the
    foot, the shoulder and the lip, a dark collar of petals under the shoulder, the lid's band in hes_band (gold on
    the greater Dew)."""
    profile = [(0.0, 0.0), (0.021, 0.0), (0.022, 0.004), (0.017, 0.009), (0.016, 0.014),  # the foot
               (0.019, 0.03), (0.024, 0.055), (0.029, 0.08), (0.032, 0.095), (0.0335, 0.104),  # the body
               (0.034, 0.112), (0.032, 0.122), (0.026, 0.131), (0.0175, 0.137),  # the shoulder
               (0.0135, 0.141), (0.0135, 0.151), (0.0175, 0.153), (0.018, 0.157), (0.0, 0.157)]  # neck and lip
    mats = (["gold"] * 3 + ["liquid"] * 4 + ["liquid_dark", "liquid", "gold"] + ["liquid"] * 3
            + ["liquid", "liquid", "gold", "gold", "enamel"])
    revolve(b, M, profile, mats, n=24)
    # The petal collar: pointed leaves hanging from the shoulder band, dark on the glaze.
    for k in range(12):
        a = 2 * math.pi * (k + 0.5) / 12
        out = V((math.cos(a), math.sin(a), 0))
        top, tip = 0.111, 0.088
        keys = [(out * 0.0342 + V((0, 0, top)), 0.0045, 0.0009), (out * 0.0333 + V((0, 0, (top + tip) / 2 + 0.003)), 0.004, 0.0009),
                (out * 0.031 + V((0, 0, tip)), 0.0006, 0.0006)]
        b.add(tube(keys, sub=2, n=6, ref=out), M["liquid_dark"], "root")
    # The lid: a dome on the lip, its band, a knob.
    revolve(b, M, [(0.0, 0.156), (0.019, 0.156), (0.0195, 0.159), (0.017, 0.166), (0.011, 0.172), (0.0, 0.174)],
            ["hes_band", "hes_band", "liquid", "liquid", "liquid"], n=24)
    b.add(ellipsoid((0, 0, 0.178), (0.0055, 0.0055, 0.0055), n=12, rings=6), M["gold"], "root")
    # The spout: from the shoulder out and up, narrowing, a gold rim at its mouth.
    keys = [(V((0.024, 0, 0.115)), 0.0075, 0.0075), (V((0.04, 0, 0.122)), 0.0062, 0.0062), (V((0.052, 0, 0.134)), 0.0052, 0.0052),
            (V((0.058, 0, 0.148)), 0.0046, 0.0046)]
    b.add(tube(keys, sub=3, n=10, ref=V((0, 1, 0))), M["liquid"], "root")
    b.add(tube([(V((0.0578, 0, 0.1465)), 0.0056, 0.0056), (V((0.0592, 0, 0.1512)), 0.0056, 0.0056)], sub=1, n=10, ref=V((0, 1, 0))), M["gold"], "root")


# The bottle (plan alchemy-base), MM7's: a round belly on a flat foot, broad shoulders, a long neck and a rolled lip, no
# cork; opaque green glass (the engine draws no see-through part for it), dark down the open mouth. The empty bottle is
# the plain one; every potion is the same bottle with its liquid filling the belly to the shoulder (potion_bottle, a
# texture per potion: POTIONS' bottle_<id>).
BOTTLE_OUTSIDE = [(0.0, 0.0), (0.03, 0.0), (0.04, 0.004), (0.048, 0.02), (0.052, 0.042), (0.048, 0.064), (0.044, 0.07),
                  (0.036, 0.082), (0.018, 0.096), (0.0125, 0.106), (0.0115, 0.14), (0.0135, 0.145), (0.016, 0.148),
                  (0.0155, 0.153), (0.012, 0.155)]
BOTTLE_INSIDE = [(0.0095, 0.153), (0.009, 0.13), (0.0, 0.126)]
BOTTLE_LIQUID_TOP = 0.07  # the liquid's line on the shoulder (a point of BOTTLE_OUTSIDE)


def bottle(b, M, filled):
    mats = []
    for (r0, z0), (r1, z1) in zip(BOTTLE_OUTSIDE, BOTTLE_OUTSIDE[1:]):
        wet = filled and z1 <= BOTTLE_LIQUID_TOP
        mats.append(("liquid_dark" if z1 <= 0.004 else "liquid") if wet else "bottle_glass")
    revolve(b, M, BOTTLE_OUTSIDE + BOTTLE_INSIDE, mats + ["enamel"] * len(BOTTLE_INSIDE), n=22)
    if filled:  # a thin bright ring at the liquid's line, the glass's edge over it
        band(b, M["bottle_glass"], BOTTLE_LIQUID_TOP + 0.0015, 0.0446, 0.003, n=22)


def build_empty_bottle(b, M):
    bottle(b, M, False)


def build_potion_bottle(b, M):
    bottle(b, M, True)


def build_meat(b, M):
    """A joint of meat (plan hunter-onuris): a leg's plump, fibrous muscle with a cap of fat on top, the shank bone
    sticking out of its narrow end with a knuckle. It leans up to the right in the x-z plane (faces -Y), so it reads in
    an inventory slot and on a kill's bundle. Raw or cooked by its texture (POTIONS: meat_raw, meat_cooked)."""
    axis = V((math.cos(math.radians(32)), 0, math.sin(math.radians(32))))
    base = V((-0.05, 0, 0.04))
    at = lambda t: base + axis * t  # noqa: E731
    up = V((0, 1, 0))
    b.add(tube([(at(-0.004), 0.008, 0.007), (at(0.012), 0.036, 0.03), (at(0.04), 0.042, 0.036), (at(0.07), 0.034, 0.028),
                (at(0.094), 0.018, 0.015), (at(0.108), 0.011, 0.01)], sub=3, n=16, ref=up), M["meat"], "root")
    # The fat cap: a flattened shell over the top of the muscle.
    side = axis.cross(up).normalized()  # points up-left, off the joint's top
    b.add(ellipsoid(at(0.036) + side * 0.017, (0.03, 0.032, 0.042), n=14, rings=7, axis=axis, ref=up), M["fat"], "root")
    # The shank bone and its knuckle.
    b.add(tube([(at(0.1), 0.0075, 0.0075), (at(0.13), 0.0062, 0.0062), (at(0.152), 0.0068, 0.0068)], sub=2, n=10, ref=up), M["bone"], "root")
    knuckle = at(0.158)
    for s in (-1, 1):
        b.add(ellipsoid(knuckle + side * (0.0055 * s), (0.0085, 0.0085, 0.0085), n=10, rings=6), M["bone"], "root")


def build_stinger(b, M):
    """A scorpion's stinger (plan hunter-stingers): a plump segment with a barb curving up and over to the left, a bead
    of venom at the tip. In the x-z plane (faces -Y) so it reads in an inventory slot and on a kill's bundle. Plain or
    great by its texture (POTIONS: stinger, stinger_great)."""
    up = V((0, 1, 0))
    b.add(ellipsoid(V((0.0, 0, 0.026)), (0.028, 0.024, 0.034), n=16, rings=8), M["sting"], "root")
    # The barb: a quadratic curve from the segment's top, bending out to the right and back over to the left.
    p0, p1, p2 = V((0.0, 0, 0.05)), V((0.075, 0, 0.12)), V((-0.03, 0, 0.15))
    keys = []
    for k in range(9):
        t = k / 8
        at = p0 * (1 - t) ** 2 + p1 * (2 * (1 - t) * t) + p2 * (t * t)
        keys.append((at, 0.016 * (1 - t) ** 0.8 + 0.0012, 0.013 * (1 - t) ** 0.8 + 0.001))
    b.add(tube(keys, sub=2, n=12, ref=up), M["sting_dark"], "root")
    b.add(ellipsoid(p2 + V((0.002, 0, -0.0055)), (0.0052, 0.0052, 0.0075), n=10, rings=6), M["venom"], "root")


# ---------------------------------------------------------------- amulets
# A short cord loop (stylised: it reads in the inventory slot) with a gold bail and a pendant of its own, all in the
# x-z plane facing the camera (-Y), thickness along y. The pendant hangs from z = 0 down; the loop rises above it.
AMULET_LOOP_W, AMULET_LOOP_H = 0.06, 0.06


def slab(pts, thick, loc=(0, 0, 0)):
    """Convex polygon pts (x, z) as a plate thick along y, centred on y = 0, moved by loc."""
    return place(place(prism(pts, thick), rot(x=90), (0, thick / 2, 0)), None, loc)


def amulet_cord(b, M):
    pts = []
    for k in range(24):
        a = 2 * math.pi * k / 24
        # A drop: wide at the top, pinched where it meets the bail.
        x = AMULET_LOOP_W / 2 * math.sin(a) * (0.55 + 0.45 * (1 - math.cos(a)) / 2)
        z = 0.012 + AMULET_LOOP_H * (1 - math.cos(a)) / 2
        pts.append(V((x, 0.0, z)))
    b.add(tube([(p, 0.0028, 0.0028) for p in pts], sub=2, n=6, ref=V((0, 1, 0)), closed=True), M["leather"], "root")
    b.add(ellipsoid((0, 0, 0.006), (0.0075, 0.0055, 0.0085), n=10, rings=5), M["gold"], "root")  # the bail


def build_amulet_strength(b, M):
    """A jackal's fang, point down and curved, in a gold cap."""
    amulet_cord(b, M)
    keys = []
    for k in range(9):
        t = k / 8
        keys.append((V((0.012 * math.sin(t * 1.9) - 0.004, 0, -0.008 - 0.055 * t)), 0.0085 * (1 - t) ** 0.8 + 0.0008,
                     0.0065 * (1 - t) ** 0.8 + 0.0008))
    b.add(tube(keys, sub=2, n=10, ref=V((0, 1, 0))), M["ivory"], "root")
    band(b, M["gold"], -0.009, 0.0095, 0.007, n=12)


def build_amulet_armor(b, M):
    """A bronze scarab seen from above: wing cases split down the middle, thorax, head, six legs."""
    amulet_cord(b, M)
    b.add(ellipsoid((0, 0, -0.045), (0.022, 0.009, 0.026), n=14, rings=6), M["bronze_plain"], "root")
    b.add(ellipsoid((0, 0, -0.018), (0.018, 0.008, 0.009), n=12, rings=5), M["bronze_plain"], "root")
    b.add(ellipsoid((0, 0, -0.006), (0.009, 0.006, 0.006), n=10, rings=4), M["bronze_dark"], "root")
    b.add(slab([(-0.0009, -0.068), (0.0009, -0.068), (0.0009, -0.025), (-0.0009, -0.025)], 0.004, (0, -0.0075, 0)),
          M["bronze_dark"], "root")  # the split between the wing cases
    for side in (-1, 1):
        for z0, z1 in ((-0.02, -0.012), (-0.04, -0.036), (-0.058, -0.068)):
            b.add(rod((side * 0.016, 0, z0), (side * 0.03, 0, z1), 0.0018, n=6), M["bronze_dark"], "root")


def build_amulet_health(b, M):
    """The ib heart amulet in carnelian: a round jar with two lugs, a neck and a gold rim."""
    amulet_cord(b, M)
    b.add(ellipsoid((0, 0, -0.04), (0.02, 0.011, 0.023), n=14, rings=6), M["carnelian"], "root")
    for side in (-1, 1):
        b.add(ellipsoid((side * 0.02, 0, -0.026), (0.006, 0.005, 0.006), n=8, rings=4), M["carnelian"], "root")
    b.add(rod((0, 0, -0.021), (0, 0, -0.011), 0.0085, n=12), M["carnelian"], "root")
    band(b, M["gold"], -0.011, 0.0105, 0.004, n=12)


def build_amulet_poison(b, M):
    """Serket's scorpion in gold, head up: claws, legs, the tail curled to the side."""
    amulet_cord(b, M)
    b.add(ellipsoid((0, 0, -0.035), (0.011, 0.006, 0.022), n=12, rings=6), M["gold"], "root")
    for side in (-1, 1):
        b.add(rod((side * 0.007, 0, -0.02), (side * 0.02, 0, -0.008), 0.0022, n=6), M["gold"], "root")
        b.add(ellipsoid((side * 0.022, 0, -0.004), (0.0045, 0.003, 0.006), n=8, rings=4), M["gold"], "root")
        for k in range(3):
            z = -0.028 - 0.008 * k
            b.add(rod((side * 0.008, 0, z), (side * 0.021, 0, z - 0.006), 0.0013, n=5), M["gold_band"], "root")
    tail = [(0.002, -0.058), (0.01, -0.067), (0.021, -0.068), (0.028, -0.06), (0.029, -0.05)]
    for k, (x, z) in enumerate(tail):
        r = 0.0055 - 0.0006 * k
        b.add(ellipsoid((x, 0, z), (r, r * 0.8, r), n=8, rings=4), M["gold"], "root")
    b.add(cone(V((0.029, 0, -0.046)), V((-0.5, 0, 1)), 0.009, 0.003), M["carnelian"], "root")  # the sting


def build_amulet_traps(b, M):
    """The eye of Horus: the eye in white with a lapis pupil, the brow, the cheek mark and the spiral."""
    amulet_cord(b, M)
    b.add(ellipsoid((0, 0, -0.025), (0.026, 0.011, 0.004), n=16, rings=5, axis=V((0, -1, 0)), ref=V((0, 0, 1))),
          M["ivory"], "root")
    b.add(ellipsoid((0, -0.002, -0.025), (0.009, 0.009, 0.004), n=12, rings=5, axis=V((0, -1, 0)), ref=V((0, 0, 1))),
          M["blue"], "root")
    b.add(rod((-0.03, 0, -0.008), (0.028, 0, -0.008), 0.0028, n=6), M["blue"], "root")
    b.add(rod((-0.005, 0, -0.035), (-0.009, 0, -0.065), 0.0026, n=6), M["blue"], "root")
    spiral = [V((0.012 + (0.002 + 0.0012 * t) * math.cos(t / 2.4 + 1.2), 0, -0.048 + (0.002 + 0.0012 * t) * math.sin(t / 2.4 + 1.2)))
              for t in range(12, -1, -1)]
    b.add(tube([(V((0.008, 0, -0.035)), 0.0024, 0.0024)] + [(p, 0.0024, 0.0024) for p in spiral], sub=2, n=6,
               ref=V((0, 1, 0))), M["blue"], "root")


def build_amulet_blunt(b, M):
    """The djed pillar of Osiris in turquoise: a column with four bands at the top, on a foot."""
    amulet_cord(b, M)
    b.add(slab([(-0.008, -0.068), (0.008, -0.068), (0.008, -0.026), (-0.008, -0.026)], 0.008), M["turquoise"], "root")
    b.add(slab([(-0.014, -0.073), (0.014, -0.073), (0.014, -0.066), (-0.014, -0.066)], 0.01), M["turquoise"], "root")
    for k in range(4):
        z = -0.009 - 0.0055 * k
        b.add(slab([(-0.019, z - 0.0035), (0.019, z - 0.0035), (0.019, z), (-0.019, z)], 0.01), M["turquoise"], "root")


def build_amulet_slash(b, M):
    """The knot of Isis (tyet) in red jasper: a loop on top, arms hanging down, a long sash."""
    amulet_cord(b, M)
    ring = [V((0.0085 * math.sin(2 * math.pi * k / 16), 0, -0.016 + 0.0085 * math.cos(2 * math.pi * k / 16))) for k in range(16)]
    b.add(tube([(p, 0.0032, 0.0032) for p in ring], sub=2, n=6, ref=V((0, 1, 0)), closed=True), M["jasper"], "root")
    for side in (-1, 1):
        arm = [(0, -0.026), (side * 0.024, -0.026), (side * 0.022, -0.036), (side * 0.002, -0.034)]
        b.add(slab(arm if side > 0 else arm[::-1], 0.007), M["jasper"], "root")
    b.add(slab([(-0.006, -0.026), (0.006, -0.026), (0.013, -0.072), (-0.013, -0.072)], 0.008), M["jasper"], "root")


def build_amulet_pierce(b, M):
    """The shen ring in gold: a rope ring tied to a bar, a carnelian disc in it."""
    amulet_cord(b, M)
    ring = [V((0.019 * math.sin(2 * math.pi * k / 24), 0, -0.03 + 0.019 * math.cos(2 * math.pi * k / 24))) for k in range(24)]
    b.add(tube([(p, 0.0045, 0.0045) for p in ring], sub=2, n=8, ref=V((0, 1, 0)), closed=True), M["gold"], "root")
    b.add(rod((0, -0.003, -0.03), (0, 0.003, -0.03), 0.0145, n=16), M["carnelian"], "root")
    b.add(slab([(-0.024, -0.058), (0.024, -0.058), (0.024, -0.05), (-0.024, -0.05)], 0.008), M["gold"], "root")


def build_amulet_regeneration(b, M):
    """A green faience lotus: a fan of petals on a cup and a short stalk."""
    amulet_cord(b, M)
    for k in range(5):
        a = math.radians(-56 + 28 * k)
        d = V((math.sin(a), 0, math.cos(a)))
        c = V((0, 0, -0.045)) + d * 0.018
        b.add(ellipsoid(c, (0.0065, 0.003, 0.016), n=10, rings=5, axis=d, ref=V((0, 1, 0))), M["faience"], "root")
    b.add(ellipsoid((0, 0, -0.047), (0.012, 0.007, 0.007), n=12, rings=5), M["faience"], "root")
    b.add(rod((0, 0, -0.052), (0, 0, -0.072), 0.0028, n=8), M["faience"], "root")
    b.add(rod((0, 0, -0.012), (0, 0, -0.03), 0.0022, n=6), M["gold"], "root")  # from the bail to the bloom


def build_amulet_venom(b, M):
    """Wadjet's uraeus in gold, from the front: the flared hood with a carnelian inlay and lapis bands, the head on
    top, the tail coiled below the hood."""
    amulet_cord(b, M)
    b.add(ellipsoid((0, -0.002, -0.011), (0.0062, 0.0055, 0.0068), n=12, rings=5), M["gold"], "root")  # the head
    for side in (-1, 1):
        b.add(ellipsoid((side * 0.0028, -0.007, -0.0095), (0.0012, 0.001, 0.0012), n=6, rings=3), M["enamel"], "root")
    hood = [(0.0, -0.011), (0.011, -0.014), (0.018, -0.022), (0.0175, -0.031), (0.011, -0.043), (0.0025, -0.053),
            (-0.0025, -0.053), (-0.011, -0.043), (-0.0175, -0.031), (-0.018, -0.022), (-0.011, -0.014)]
    b.add(slab(hood[::-1], 0.005), M["gold"], "root")
    inlay = [(x * 0.62, -0.03 + (z + 0.03) * 0.7) for x, z in hood]
    b.add(slab(inlay[::-1], 0.0016, (0, -0.0028, 0)), M["carnelian"], "root")
    for k in range(3):
        z = -0.024 - 0.0055 * k
        w = 0.0055 - 0.001 * k
        b.add(slab([(-w, z - 0.0012), (w, z - 0.0012), (w, z), (-w, z)][::-1], 0.0012, (0, -0.0037, 0)), M["blue"],
              "root")
    tail = [(-0.002, -0.05), (0.011, -0.056), (0.008, -0.066), (-0.006, -0.068), (-0.013, -0.061)]
    b.add(tube([(V((x, 0, z)), 0.0042 - 0.0006 * k, 0.0036 - 0.0005 * k) for k, (x, z) in enumerate(tail)], sub=2, n=8,
               ref=V((0, 1, 0))), M["gold"], "root")


def build_amulet_fire(b, M):
    """Ra's sun disc in carnelian with a thin gold rim, cradled in a pair of gold cow horns, a small uraeus on its
    front (plan fire-damage)."""
    amulet_cord(b, M)
    cz = -0.034
    b.add(rod((0, -0.003, cz), (0, 0.003, cz), 0.0185, n=20), M["carnelian"], "root")
    rim = [V((0.0195 * math.sin(2 * math.pi * k / 24), 0, cz + 0.0195 * math.cos(2 * math.pi * k / 24))) for k in range(24)]
    b.add(tube([(p, 0.0022, 0.0022) for p in rim], sub=2, n=6, ref=V((0, 1, 0)), closed=True), M["gold"], "root")
    for side in (-1, 1):  # from the base under the disc, out round its sides, the tips turned in at the top
        horn = [(0.0, -0.064), (0.014, -0.06), (0.025, -0.048), (0.029, -0.032), (0.026, -0.017), (0.019, -0.01)]
        b.add(tube([(V((side * x, 0.001, z)), 0.0034 - 0.0004 * k, 0.003 - 0.0004 * k) for k, (x, z) in enumerate(horn)],
                   sub=2, n=8, ref=V((0, 1, 0))), M["gold"], "root")
    b.add(ellipsoid((0, -0.006, cz - 0.012), (0.0035, 0.003, 0.0055), n=8, rings=4), M["gold"], "root")  # uraeus
    b.add(ellipsoid((0, -0.008, cz - 0.0065), (0.0025, 0.0022, 0.003), n=8, rings=4), M["gold"], "root")
    b.add(rod((0, 0, -0.001), (0, 0, -0.0145), 0.0025, n=6), M["gold"], "root")  # from the bail to the rim


def build_amulet_crushing(b, M):
    """Seth's mace head hanging from a gold collar: a pear of grey stone with bronze studs (plan amulet-extras)."""
    amulet_cord(b, M)
    b.add(rod((0, 0, -0.011), (0, 0, -0.022), 0.0055, n=8), M["gold"], "root")  # the collar
    pear = [(-0.02, 0.0075), (-0.03, 0.0135), (-0.043, 0.019), (-0.056, 0.0165), (-0.066, 0.0085), (-0.07, 0.0025)]
    b.add(tube([(V((0, 0, z)), r, r) for z, r in pear], sub=2, n=12, ref=V((0, 1, 0))), M["stone"], "root")
    for x, z, r in ((0.0, -0.045, 0.019), (-0.011, -0.034, 0.0155), (0.011, -0.034, 0.0155), (-0.012, -0.057, 0.0155),
                    (0.012, -0.057, 0.0155), (0.0, -0.065, 0.011)):
        b.add(ellipsoid((x, -r * 0.93, z), (0.003, 0.0022, 0.003), n=8, rings=4), M["bronze_plain"], "root")


def build_amulet_cleaving(b, M):
    """Montu's khopesh hanging point down: a gold grip and guard, the hooked bronze blade sweeping out and back."""
    amulet_cord(b, M)
    b.add(rod((0, 0, -0.011), (0, 0, -0.027), 0.0035, n=8), M["gold"], "root")  # the grip
    b.add(slab([(-0.0095, -0.0305), (0.0095, -0.0305), (0.0095, -0.0265), (-0.0095, -0.0265)], 0.006), M["gold"], "root")
    blade = [(0.0, -0.032, 0.0055), (0.0, -0.043, 0.0075), (0.0055, -0.054, 0.0085), (0.015, -0.063, 0.0075),
             (0.026, -0.067, 0.0055), (0.033, -0.062, 0.003), (0.0345, -0.0575, 0.0012)]
    b.add(tube([(V((x, 0, z)), w, 0.0022) for x, z, w in blade], sub=2, n=8, ref=V((0, 1, 0))), M["bronze_plain"], "root")


def build_amulet_piercing(b, M):
    """Neith's arrowhead point down: a flint leaf on a gold tang bound with linen."""
    amulet_cord(b, M)
    b.add(rod((0, 0, -0.011), (0, 0, -0.027), 0.0032, n=8), M["gold"], "root")  # the tang
    leaf = [(0.0, -0.074), (0.0155, -0.047), (0.0165, -0.034), (0.0, -0.026), (-0.0165, -0.034), (-0.0155, -0.047)]
    b.add(slab(leaf[::-1], 0.0045), M["stone"], "root")
    for z in (-0.014, -0.0195, -0.025):
        band(b, M["leather"], z, 0.0042, 0.0022, n=8)


def build_amulet_shots(b, M):
    """Satet's quiver (plan amulet-more-shots): a leather tube with gold bands, tilted, three fletched arrows out of its
    mouth beside the bail."""
    amulet_cord(b, M)
    tilt = math.radians(18)
    axis = V((math.sin(tilt), 0, -math.cos(tilt)))  # from the mouth down to the foot
    mouth = V((-0.008, 0, -0.016))
    keys = [(mouth + axis * (0.054 * t), r, r * 0.85) for t, r in ((0.0, 0.0085), (0.5, 0.0082), (0.92, 0.0068),
                                                                   (1.0, 0.004))]
    b.add(tube(keys, sub=2, n=12, ref=V((0, 1, 0))), M["leather"], "root")
    for t in (0.06, 0.55, 0.88):
        c = mouth + axis * (0.054 * t)
        r = 0.0092 - 0.0024 * t
        b.add(tube([(c - axis * 0.0016, r, r * 0.85), (c + axis * 0.0016, r, r * 0.85)], sub=1, n=12, ref=V((0, 1, 0))),
              M["gold"], "root")
    b.add(rod(mouth, mouth + V((0.008, 0, 0.0045)), 0.002, n=6), M["gold"], "root")  # the strap to the bail
    for k, dx in enumerate((-0.0045, 0.0, 0.0045)):
        base = mouth + axis * 0.02 + V((dx, -0.001 * k, 0))
        tip = mouth - axis * (0.015 + 0.002 * (k % 2)) + V((dx * 1.6, -0.001 * k, 0))
        b.add(rod(base, tip, 0.0011, n=5), M["wood"], "root")
        d = (tip - base).normalized()
        side = V((d.z, 0, -d.x))
        f0, f1 = tip - d * 0.0085, tip - d * 0.0005
        vane = [(f0.x + side.x * 0.003, f0.z + side.z * 0.003), (f1.x + side.x * 0.0014, f1.z + side.z * 0.0014),
                (f1.x - side.x * 0.0014, f1.z - side.z * 0.0014), (f0.x - side.x * 0.003, f0.z - side.z * 0.003)]
        b.add(slab(vane, 0.0009, (0, -0.001 * k, 0)), M["fletch"], "root")


def build_amulet_quick_shots(b, M):
    """Bastet's cat (plan amulet-quick-shots): a bronze cat sitting up, from the front, ears pricked, gold eyes and a
    gold earring, its tail curled round its feet on a small plinth."""
    amulet_cord(b, M)
    bronze = M["bronze_dark"]
    b.add(rod((0, 0.002, -0.004), (0, 0.002, -0.013), 0.0022, n=6), M["gold"], "root")  # the loop on its back
    b.add(ellipsoid((0, 0, -0.021), (0.0078, 0.0068, 0.0072), n=12, rings=6), bronze, "root")  # the head
    b.add(ellipsoid((0, -0.0058, -0.0235), (0.0034, 0.0026, 0.0026), n=8, rings=4), bronze, "root")  # the muzzle
    for side in (-1, 1):
        b.add(slab([(side * 0.0018, -0.0165), (side * 0.0068, -0.0035), (side * 0.0074, -0.0175)][::side], 0.0028),
              bronze, "root")
        b.add(ellipsoid((side * 0.0031, -0.0062, -0.0195), (0.0016, 0.001, 0.0011), n=6, rings=3), M["gold"], "root")
    b.add(ellipsoid((0.0076, -0.001, -0.0262), (0.0013, 0.0013, 0.0013), n=6, rings=3), M["gold"], "root")  # earring
    b.add(ellipsoid((0, 0, -0.046), (0.0098, 0.0078, 0.0175), n=12, rings=6), bronze, "root")  # chest and haunches
    b.add(ellipsoid((0, 0.001, -0.056), (0.0125, 0.0082, 0.0095), n=12, rings=6), bronze, "root")
    for side in (-1, 1):  # the forelegs, straight down to the paws
        b.add(rod((side * 0.0036, -0.0055, -0.036), (side * 0.0036, -0.0062, -0.064), 0.0022, n=6), bronze, "root")
        b.add(ellipsoid((side * 0.0038, -0.0078, -0.0645), (0.0024, 0.0028, 0.0015), n=6, rings=3), bronze, "root")
    tail = [(0.011, 0.002, -0.06), (0.0105, -0.004, -0.0655), (0.004, -0.0095, -0.067), (-0.004, -0.0095, -0.067)]
    b.add(tube([(V(p), 0.0016, 0.0016) for p in tail], sub=2, n=6, ref=V((0, 0, 1))), bronze, "root")
    b.add(slab([(-0.0135, -0.0715), (0.0135, -0.0715), (0.0135, -0.0665), (-0.0135, -0.0665)][::-1], 0.0165),
          M["gold"], "root")  # the plinth


CHEST_W, CHEST_D, CHEST_H = 0.8, 0.46, 0.36  # box outside (without legs and lid)
CHEST_LEG = 0.05
CHEST_WALL = 0.025
LID_H = 0.09
LID_OPEN = 105.0  # degrees


def chest_lid(t):
    """Lid angle (degrees) at t 0..1 of the opening clip: it gives a little at the latch, then swings back, slowing
    to rest at LID_OPEN."""
    if t < 0.15:
        return 6.0 * math.sin(math.pi * t / 0.15) ** 2 * 0.5
    u = (t - 0.15) / 0.85
    return LID_OPEN * (1 - (1 - u) ** 3)


def build_chest(b, M, lid_bone="root", heap_bone="root", opening=1.0):
    """Painted cedar chest on short legs, gold corner caps and studs, a blue-red-gold frieze and ankh plaques
    on the front, red lining, the vaulted lid open towards the back, a heap of gold coins and a gem inside.
    lid_bone / heap_bone: vertex weights of the lid and of the treasure (the mimic, mimic.py, rigs them).
    opening: 0 closed .. 1 open (chest_lid), the frames of the opening clip."""
    w, d, h, leg, t = CHEST_W, CHEST_D, CHEST_H, CHEST_LEG, CHEST_WALL
    z0, z1 = leg, leg + h
    # Walls as boxes (outside cedar, inside lining) and the floor.
    for sx, sy, x, y in ((w, t, 0, -d / 2 + t / 2), (w, t, 0, d / 2 - t / 2), (t, d - 2 * t, -w / 2 + t / 2, 0), (t, d - 2 * t, w / 2 - t / 2, 0)):
        b.add(place(box(sx, sy, h), loc=(x, y, (z0 + z1) / 2)), M["cedar_grain"], "root")
    for sx, sy, x, y in ((w - 2 * t, 0.003, 0, -d / 2 + t + 0.0015), (w - 2 * t, 0.003, 0, d / 2 - t - 0.0015),
                         (0.003, d - 2 * t, -w / 2 + t + 0.0015, 0), (0.003, d - 2 * t, w / 2 - t - 0.0015, 0)):
        b.add(place(box(sx, sy, h - 0.035), loc=(x, y, z0 + 0.03 + (h - 0.035) / 2)), M["lining"], "root")
    # Legs.
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.add(place(box(0.05, 0.05, leg + 0.01), loc=(sx * (w / 2 - 0.03), sy * (d / 2 - 0.03), (leg + 0.01) / 2)), M["cedar_plain"], "root")
    # Rim moulding round the top and the base.
    for z, hh in ((z1 - 0.012, 0.024), (z0 + 0.012, 0.024)):
        for sx, sy, x, y in ((w + 0.012, 0.012, 0, -d / 2 - 0.004), (w + 0.012, 0.012, 0, d / 2 + 0.004),
                             (0.012, d + 0.012, -w / 2 - 0.004, 0), (0.012, d + 0.012, w / 2 + 0.004, 0)):
            b.add(place(box(sx, sy, hh), loc=(x, y, z)), M["gold" if z > z0 + 0.05 else "cedar_plain"], "root")
    # Gold corner caps (vertical angle strips).
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.add(place(box(0.03, 0.03, h - 0.04), loc=(sx * (w / 2 - 0.01), sy * (d / 2 - 0.01), (z0 + z1) / 2)), M["gold"], "root")
    # Front: painted frieze band, two ankh plaques and a lock plate with a gem.
    fy = -d / 2 - 0.002
    b.add(place(box(w - 0.06, 0.004, 0.04), loc=(0, fy, z1 - 0.05)), M["frieze"], "root")
    b.add(place(box(w - 0.06, 0.004, 0.012), loc=(0, fy, z0 + 0.04)), M["blue"], "root")
    for x in (-0.24, 0.24):
        b.add(place(box(0.14, 0.004, 0.17), loc=(x, fy, z0 + 0.15)), M["blue"], "root")
        py = fy - 0.004
        b.add(place(box(0.012, 0.004, 0.08), loc=(x, py, z0 + 0.12)), M["gold"], "root")
        b.add(place(box(0.06, 0.004, 0.012), loc=(x, py, z0 + 0.165)), M["gold"], "root")
        loop = [(V((x + 0.018 * math.cos(2 * math.pi * k / 14), py, z0 + 0.195 + 0.024 * math.sin(2 * math.pi * k / 14))), 0.005, 0.003) for k in range(14)]
        b.add(tube(loop, sub=1, n=6, ref=V((0, -1, 0)), closed=True), M["gold"], "root")
    b.add(place(box(0.1, 0.006, 0.1), loc=(0, fy - 0.001, z1 - 0.1)), M["gold"], "root")
    gem(b, M, (0, fy - 0.004, z1 - 0.1), (0, -1, 0), 0.02, 0.028, 0.01)
    # Side handles (gold rings).
    for sx in (-1, 1):
        ring_pts = [(V((sx * (w / 2 + 0.012), 0.035 * math.cos(2 * math.pi * k / 14), z1 - 0.1 + 0.03 * math.sin(2 * math.pi * k / 14))), 0.006, 0.006)
                    for k in range(14)]
        b.add(tube(ring_pts, sub=1, n=6, ref=V((1, 0, 0)), closed=True), M["gold"], "root")
    # Treasure inside: a mound of gold heaped to the rim, coins lying on it, a gem (the tile's item stands in the middle).
    import random
    rnd = random.Random(5)
    mx, my, mh = w / 2 - t - 0.01, d / 2 - t - 0.01, 0.1

    def mound(x, y):
        q = (x / mx) ** 2 + (y / my) ** 2
        return z1 - 0.07 + mh * max(0.0, 1 - q) ** 0.7 - 0.03 * q

    grid = decor.surface(lambda u, v: (mx * (2 * u - 1), my * (2 * v - 1), mound(mx * (2 * u - 1), my * (2 * v - 1))), 16, 8)
    b.add(grid, M["gold_heap"], heap_bone)
    for k in range(60):
        x, y = rnd.uniform(-mx * 0.9, mx * 0.9), rnd.uniform(-my * 0.9, my * 0.9)
        tilt = rot(x=rnd.uniform(-30, 30), y=rnd.uniform(-30, 30))
        b.add(place(spindle([(-0.002, 0.02), (0.002, 0.02)], n=10, sub=1), tilt, (x, y, mound(x, y) + 0.004)), M["gold"], heap_bone)
    gem(b, M, (0.22, -0.06, mound(0.22, -0.06) + 0.012), (0.3, -0.5, 1), 0.025, 0.02, 0.018, bone=heap_bone)
    gem(b, M, (-0.25, 0.05, mound(-0.25, 0.05) + 0.01), (-0.2, -0.4, 1), 0.02, 0.018, 0.015, bone=heap_bone)
    # Lid: vaulted top over a flat frame, hinged on the back top edge and swung open.
    lid = Builder()
    lw, ld = w + 0.02, d + 0.02
    lid.add(place(box(lw, ld, 0.03), loc=(0, 0, 0.015)), M["cedar_grain"], lid_bone)
    arch = []
    for k in range(9):
        a = math.pi * k / 8
        arch.append((ld / 2 * math.cos(a), 0.03 + (LID_H - 0.03) * math.sin(a)))
    lid.add(prism_x(arch, lw - 0.01), M["cedar"], lid_bone)
    lid.add(place(box(lw - 0.12, ld - 0.12, 0.004), loc=(0, 0, -0.002)), M["lining"], lid_bone)
    for x in (-lw / 2 + 0.02, 0, lw / 2 - 0.02):
        lid.add(transform(prism_x([(p[0] * 1.03, p[1] * 1.03) for p in arch], 0.03), lambda v, x=x: V((v.x + x, v.y, v.z))), M["gold"], lid_bone)
    lid.add(place(box(lw - 0.06, 0.004, 0.022), loc=(0, -ld / 2 - 0.002, 0.015)), M["frieze"], lid_bone)
    # Swing it open round the back top edge of the box: the lid's back edge on the hinge, the top turned to +Y.
    hinge = V((0, d / 2 + 0.01, z1))
    r = rot(x=-chest_lid(opening))
    lid.verts = [hinge + r @ (V(v) - V((0, ld / 2, 0))) for v in lid.verts]
    merge(b, lid)


def prism_x(pts, length):
    """Polygon pts (y, z) extruded along X over length, centred on x = 0."""
    geo = prism(pts, length)
    return transform(geo, lambda v: V((v.z - length / 2, v.x, v.y)))


def merge(b, other):
    base = len(b.verts)
    b.verts.extend(other.verts)
    for f, uv, mi in zip(other.faces, other.fuv, other.fmat):
        mat = other.mats[mi]
        if mat not in b.mats:
            b.mats.append(mat)
        b.faces.append([base + i for i in f])
        b.fuv.append(uv)
        b.fmat.append(b.mats.index(mat))
    b.weights.extend(other.weights)
    b.tags.extend(other.tags)


BUILDERS = {
    "club": build_club,
    "dagger": build_dagger,
    "sword": build_sword,
    "khopesh": build_khopesh,
    "epsilon_axe": build_epsilon_axe,
    "duckbill_axe": build_duckbill_axe,
    "mace": build_mace,
    "spear": build_spear,
    "leitis_spear": build_leitis_spear,
    "bow": build_bow,
    "composite_bow": build_composite_bow,
    "crossbow": build_crossbow,
    "steel_crossbow": build_steel_crossbow,
    "throwing_stick": build_throwing_stick,
    "javelin": build_javelin,
    "was_sceptre": build_was_sceptre,
    "arrow": build_arrow,
    "dung_ball": build_dung_ball,
    "potion_flask": build_potion_flask,
    "potion_lotus": build_potion_lotus,
    "potion_pilgrim": build_potion_pilgrim,
    "potion_canopic": build_potion_canopic,
    "potion_cobra": build_potion_cobra,
    "potion_ankh": build_potion_ankh,
    "potion_hes": build_potion_hes,
    "empty_bottle": build_empty_bottle,
    "potion_bottle": build_potion_bottle,
    "meat": build_meat,
    "stinger": build_stinger,
    "chest": build_chest,
    "amulet_strength": build_amulet_strength,
    "amulet_armor": build_amulet_armor,
    "amulet_health": build_amulet_health,
    "amulet_poison": build_amulet_poison,
    "amulet_traps": build_amulet_traps,
    "amulet_blunt": build_amulet_blunt,
    "amulet_slash": build_amulet_slash,
    "amulet_pierce": build_amulet_pierce,
    "amulet_regeneration": build_amulet_regeneration,
    "amulet_venom": build_amulet_venom,
    "amulet_fire": build_amulet_fire,
    "amulet_crushing": build_amulet_crushing,
    "amulet_cleaving": build_amulet_cleaving,
    "amulet_piercing": build_amulet_piercing,
    "amulet_shots": build_amulet_shots,
    "amulet_quick_shots": build_amulet_quick_shots,
}


# ---------------------------------------------------------------- entry points


def extents(obj):
    vs = obj.data.vertices
    return tuple((min(v.co[a] for v in vs), max(v.co[a] for v in vs)) for a in range(3))


def build(bake=True, tex_dir=None, only=None):
    """Returns {item: obj}; each obj gets obj["texture"] = image name when baked."""
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    coll = common.clear_collection(COLL)
    M = materials()
    names = [n for n in ITEMS if not only or n in only]
    xs = {name: (k - (len(ITEMS) - 1) / 2) * SPACING for k, name in enumerate(ITEMS)}
    objs = {}
    for name in names:
        b = Builder()
        b.glass = Builder() if name in GLASS_VESSELS else None
        BUILDERS[name](b, M)
        low = min(v.z for v in b.verts + (b.glass.verts if b.glass else []))
        b.verts = [V(v) - V((0, 0, low)) for v in b.verts]
        obj = common.finish_mesh(b, coll, "item_" + name)
        obj["low"] = low  # the draw frames are shifted the same (pose_frames)
        obj.data.set_sharp_from_angle(angle=math.radians(50))
        obj.location = (xs[name], 0, 0)
        common.uv_unwrap(obj, b.tags, boost={"gem": ((0, 0, 0), 1.6)})
        if bake:
            out = tex_dir or bpy.app.tempdir or "/tmp"
            ao = 0.05 if name != "chest" else 0.15
            potions = [(stem, palette) for stem, model, palette in POTIONS if model == name]
            if potions:  # a texture per potion on the vessel, no texture of its own; it shows the first
                texs = []
                for stem, palette in potions:
                    materials(palette)
                    texs.append(common.bake_texture(obj, os.path.join(out, stem + ".png"), TEX_SIZE, "item_" + stem, ao_distance=ao))
                materials()
                tex = texs[0]
            else:
                stem = FILES.get(name, name)
                tex = common.bake_texture(obj, os.path.join(out, stem + ".png"), TEX_SIZE, "item_" + stem, ao_distance=ao)
            common.use_baked_material(obj, tex)
            obj["texture"] = tex.name
        objs[name] = obj
        if b.glass:  # the shell on the same origin, its own texture (one per vessel)
            g = b.glass
            g.verts = [V(v) - V((0, 0, low)) for v in g.verts]
            glass = common.finish_mesh(g, coll, "item_" + name + "_glass")
            glass.data.set_sharp_from_angle(angle=math.radians(50))
            glass.location = obj.location
            common.uv_unwrap(glass, g.tags)
            if bake:
                tex = common.bake_texture(glass, os.path.join(out, name + "_glass.png"), GLASS_TEX_SIZE, "item_" + name + "_glass", ao_distance=0.001)
                common.use_baked_material(glass, tex)
                glass["texture"] = tex.name
            objs[name + "_glass"] = glass
    for name, obj in objs.items():
        (x0, x1), (y0, y1), (z0, z1) = extents(obj)
        print("item_{}: {} verts, {} tris, x {:.3f}..{:.3f}, y {:.3f}..{:.3f}, z {:.3f}..{:.3f}".format(
            name, len(obj.data.vertices), common.tri_count(obj), x0, x1, y0, y1, z0, z1))
    return objs


def pose_frames(obj, path, g, name):
    """Writes a FRAMED item's frames to path: one shape key per frame on the baked object (its last frame)."""
    M = materials()
    keyword, count = FRAMED[name]
    obj.shape_key_add(name="Basis")
    keys = []
    for k in range(count):
        b = Builder()
        BUILDERS[name](b, M, **{keyword: k / (count - 1)})
        key = obj.shape_key_add(name="%s%d" % (keyword, k))
        for i, v in enumerate(b.verts):
            key.data[i].co = V(v) - V((0, 0, obj["low"]))
        keys.append(key)
    frames, normals, uvs = [], [], None
    try:
        for key in keys:
            for other in keys:
                other.value = 1.0 if other is key else 0.0
            bpy.context.view_layer.update()
            pos, nrm, uv = g["_sample"](obj, bpy.context.evaluated_depsgraph_get())
            frames.append(pos)
            normals.append(nrm)
            uvs = uvs or uv
    finally:
        obj.shape_key_clear()
    stats = g["md3"].write_md3(path, frames, normals, uvs, name=os.path.splitext(os.path.basename(path))[0])
    print("Exported {} -> {}: {verts} verts, {tris} tris, {frames} frames, {bytes} bytes".format(obj.name, path, **stats))


def export(objs, models_dir=None):
    models_dir = models_dir or os.path.join(REPO, "media", "models", "items")
    p = os.path.join(REPO, "tools", "blender", "md3_export.py")
    g = {"__file__": p, "__name__": "md3_export"}
    exec(open(p).read(), g)
    for name, obj in objs.items():
        loc = obj.location.copy()
        obj.location = (0, 0, 0)
        bpy.context.view_layer.update()
        path = os.path.join(models_dir, "%s.md3" % FILES.get(name, name))
        if name in FRAMED:
            pose_frames(obj, path, g, name)
        else:
            g["export_md3"](obj, path, 0, 0)
        obj.location = loc
    bpy.context.view_layer.update()


# ---------------------------------------------------------------- review


def review(path, objs):
    """Front and three-quarter line-ups, each item scaled to the same height (as the inventory shows them)."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE"
    if scene.world is None:
        scene.world = bpy.data.worlds.new("World")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.25, 0.22, 0.18, 1)
    scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value = 1.0
    scene.view_settings.view_transform = "Standard"
    for o in list(scene.objects):
        if o.name.startswith("review_"):
            bpy.data.objects.remove(o)
    sun = bpy.data.objects.new("review_sun", bpy.data.lights.new("review_sun", "SUN"))
    sun.data.energy = 3.0
    sun.rotation_euler = (math.radians(50), 0, math.radians(-30))
    scene.collection.objects.link(sun)
    cam = bpy.data.objects.new("review_cam", bpy.data.cameras.new("review_cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    cam.data.type = "ORTHO"
    # Scale each item so its largest dimension is 0.8 (like Centrify) and line them up.
    saved = {}
    for k, (name, obj) in enumerate(objs.items()):
        (x0, x1), (y0, y1), (z0, z1) = extents(obj)
        s = 0.8 / max(x1 - x0, y1 - y0, z1 - z0)
        saved[name] = (obj.location.copy(), obj.scale.copy())
        obj.scale = (s, s, s)
        obj.location = (k * 1.0 - (x0 + x1) / 2 * s, -(y0 + y1) / 2 * s, 0)
    n = len(objs)
    scene.render.resolution_x, scene.render.resolution_y = 260 * n, 300
    stem = os.path.splitext(path)[0]
    for suffix, rx, rz in (("", 90, 0), ("_34", 70, 35)):
        for o in objs.values():
            o.rotation_euler = (0, 0, 0)
        cam.rotation_euler = (math.radians(rx), 0, math.radians(rz))
        d = V((0, 0, -1))
        d.rotate(cam.rotation_euler)
        cam.location = V(((n - 1) / 2, 0, 0.42)) - d * 6
        cam.data.ortho_scale = n * 1.0 * (1.0 if not rz else 1.1)
        if rz:  # turn each item instead of the camera so the line-up stays side by side
            cam.rotation_euler = (math.radians(rx), 0, 0)
            d = V((0, 0, -1))
            d.rotate(cam.rotation_euler)
            cam.location = V(((n - 1) / 2, 0, 0.5)) - d * 6
            for o in objs.values():
                o.rotation_euler = (0, 0, math.radians(-rz))
        scene.render.filepath = stem + suffix + ".png"
        bpy.ops.render.render(write_still=True)
        print("review ->", scene.render.filepath)
    for name, obj in objs.items():
        obj.location, obj.scale = saved[name]
        obj.rotation_euler = (0, 0, 0)


if __name__ == "__main__" and "--" in sys.argv:
    args = sys.argv[sys.argv.index("--") + 1 :]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    only = args[args.index("--only") + 1].split(",") if "--only" in args else None
    exporting = "--export" in args
    tex_dir = os.path.join(REPO, "media", "textures", "items")
    objs = build(bake=exporting or "--bake" in args, tex_dir=tex_dir if exporting else None, only=only)
    if "--review" in args:
        review(args[args.index("--review") + 1], objs)
    if exporting:
        export(objs)
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "items.blend"))
