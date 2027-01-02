"""The village's people (plans village-npcs, village-walkers): one source for their portraits (tools/portraits.py
--npcs, through portrait_bust.py) and the walkers' models (villager.py). Plain data, no Blender: tools/portraits.py
imports it too.

Per id:
  macros  MPFB's macro sliders and head targets, as doll_body.MACROS's entries (age 0.5 is 25 years, 1.0 is 90; 0.1875
          is 11). From about 52 the face is lined by its age, or by `lines` (0 to 1: doll_body.lines_of). Every body is built at doll_body.HEIGHT; a walker's model is scaled to `height` at the end. No
          people named: Baltic, doll_body.DEFAULT_PEOPLE (plan baltic-faces: its race mix and face targets under the
          person's own), a Baltic village.
  face    the look, as tools/portraits.py's FACES entries (skin, eyes, hair and its style, beard, brows, clothes
          `cloth` and `trim`, the portrait's backdrop `bg`, female, headgear and its colour).
          `tie` "chin": a headscarf tied under the chin (Slavic), else at the nape (paper_doll.head_cloth).
  baked   face values of the walking figure alone: lighter skin and hair, for the bake's shade (between a strand haircut's
          blades above all) darkens them.
  pose    the portrait's head (degrees; none: straight at the viewer, as the party's always are): `yaw` above 0 to the
          picture's right, `pitch` above 0 down, `tilt` sideways, `gaze` how far the eyes come back to the viewer (0 to 1).
  soft    True: the soft light; room: the frame's height (1.1: some air above the hair). Every new person gets a pose, soft,
          room, and in the face `scene` and `pupil`: docs/modeling.md, A new NPC's portrait, lists them all.
  height  the person's real height in metres (a walker's model).
  walker  whether a model walks the village (village-walkers); the others are only portraits (village-npcs).
  basket  a woven basket on the left forearm (the model only).
  bowl    a wooden bowl carried level in the left hand (the model only; plan vaidila-walker).
  unarmed no knife at the belt (children, clerics): strikes with the fist (the model only; plan villager-hands).
  guard   a Baltic guard (plan village-guards): a fur vest and cap, a bow in the left hand, an axe at the belt; the
          clip "att_ranged", and the axe in hand in "att" (the model only; the portrait takes the headgear).
          "leitis", "order", "knight", "druzhina": plans leitis-guards, order-commander, belozersk-town-life (paper_doll.GUARD_DRESS; villager.py's gear).
  model   a walker's model and texture name: generic, what it looks like, not who (`old_man_1`), so other people can
          share it (media/models/villagers/<model>.glb, media/textures/villagers/<model>.png; npcs.tsv's model).

Clothing (design.md Setting): the men in white linen shirts with a woven red trim, dark wool trousers; the women in
linen or wool dresses in natural, madder, woad and moss colours. Names are Lithuanian in sound; our own people.
"""

LINEN = "#e9e4d6"  # the men's white linen shirts
RED_TRIM = "#9a2a20"  # a woven band
WOAD = "#3e4a6a"
MADDER = "#7a3a2a"
MOSS = "#5a6a48"
UNDYED = "#c8b88a"
BROWN_WOOL = "#7a5a3c"

# A face fitted whole to its own measures (plan family-easter-egg): the Balts' race mix without their face targets.
BALTIC_RACE = dict(caucasian=0.9, asian=0.05, african=0.05)

ROSTER = {
    # ---- inside the buildings (portraits only)
    "vaidotas": dict(  # the elder, about 70: a long grey beard, grey hair
        macros=dict(gender=1.0, age=0.85, muscle=0.42, weight=0.5,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d4a07c", eye="#5a6a7a", hair="#bdb8ae", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.3,
                  cloth=LINEN, trim=RED_TRIM, bg="#5a5a4c", female=False),
        height=1.74, walker=False),
    "gedgaudas": dict(  # the old warrior, the elder's brother, about 60: grey-brown hair, a short grey beard, strong
        macros=dict(gender=1.0, age=0.78, muscle=0.75, weight=0.55,
                    targets={"head/head-square": 0.5, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#cc9672", eye="#5a6a7a", hair="#8a8070", hair_style="short", hair_asset="short04", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.4,
                  cloth=LINEN, trim=RED_TRIM, bg="#5a4a3c", female=False),
        height=1.8, walker=False),
    "zieda": dict(  # the herb woman, about 65: grey hair under a green-grey headscarf
        macros=dict(gender=0.0, age=0.81, muscle=0.38, weight=0.5, cupsize=0.5, firmness=0.25,
                    targets={"head/head-oval": 0.4}),
        face=dict(skin="#dcaa88", eye="#4a5a3a", hair="#c4c0b8", hair_style="hidden", beard=None, brow=0.8,
                  cloth=MOSS, trim=UNDYED, bg="#6a7458", female=True, headgear="scarf", scarf="#6e7a64"),
        height=1.6, walker=False),
    "tautvydas": dict(  # the smith, about 40: short dark hair, a dark full beard, strong
        macros=dict(gender=1.0, age=0.62, muscle=0.85, weight=0.62,
                    targets={"head/head-square": 0.6, "chin/chin-width-incr": 0.5}),
        face=dict(skin="#cf9670", eye="#3a3020", hair="#2e2218", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth=LINEN, trim=RED_TRIM, bg="#7a4a36", female=False),
        height=1.82, walker=False),
    "rimgaile": dict(  # the tavern keeper, about 40: brown hair in a bun
        macros=dict(gender=0.0, age=0.62, muscle=0.45, weight=0.62, cupsize=0.65, firmness=0.45,
                    targets={"head/head-round": 0.4}),
        face=dict(skin="#e4b490", eye="#4a3a24", hair="#6a4428", hair_style="bun", hair_asset="rehmanpolanski_hair_bun_brown", beard=None, brow=0.85,
                  cloth=MADDER, trim=UNDYED, bg="#8a6448", female=True),
        height=1.64, walker=False),
    "eitvilas": dict(  # a hunter at the tavern, about 30: fair hair, stubble
        macros=dict(gender=1.0, age=0.54, muscle=0.66, weight=0.46,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.4}),
        face=dict(skin="#d8a47e", eye="#4a6a7a", hair="#b8925a", hair_style="short", hair_asset="culturalibre_hair_02", beard="stubble", brow=1.0,
                  cloth=LINEN, trim="#5a4a2a", bg="#5c6a5a", female=False),
        height=1.8, walker=False),
    "butvile": dict(  # a weaver, about 45: light brown hair under a red headscarf
        macros=dict(gender=0.0, age=0.65, muscle=0.4, weight=0.52, cupsize=0.55, firmness=0.4,
                    targets={"head/head-oval": 0.5, "chin/chin-width-decr": 0.2}),
        face=dict(skin="#e0b08c", eye="#5a6a4a", hair="#8a6a48", hair_style="hidden", beard=None, brow=0.8,
                  cloth=WOAD, trim=LINEN, bg="#9a8060", female=True, headgear="scarf", scarf="#a8382a"),
        height=1.63, walker=False),
    "gaudrimas": dict(  # a fisherman, about 50: a short grey-brown beard
        macros=dict(gender=1.0, age=0.7, muscle=0.6, weight=0.55,
                    targets={"head/head-rectangular": 0.3, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#c88e68", eye="#4a5a6a", hair="#7a6a58", hair_style="short", hair_asset="short01", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.2,
                  cloth=LINEN, trim=WOAD, bg="#4e6274", female=False),
        height=1.76, walker=False),
    "vaiva": dict(  # a young woman, about 20: flaxen braids
        macros=dict(gender=0.0, age=0.4, muscle=0.45, weight=0.44, cupsize=0.55, firmness=0.6,
                    targets={"head/head-oval": 0.6, "chin/chin-width-decr": 0.3}),
        face=dict(skin="#ecc0a0", eye="#4a7a9a", hair="#dcc088", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.7,
                  cloth=UNDYED, trim=RED_TRIM, bg="#7a8a9a", female=True),
        height=1.66, walker=False),
    # ---- out in the streets (portraits and models)
    "linas": dict(  # a boy, about 10: fair hair, a linen shirt
        macros=dict(gender=1.0, age=0.17, muscle=0.5, weight=0.45,
                    targets={"head/head-round": 0.3}),
        face=dict(skin="#e6b892", eye="#4a7a9a", hair="#d0b070", hair_style="short", hair_asset="short04", beard=None, brow=0.7,
                  cloth=LINEN, trim=RED_TRIM, bg="#8a9a6a", female=False),
        height=1.35, walker=True, model="boy_1", unarmed=True),
    "eivile": dict(  # Linas' sister, about 8: fair braids as his hair, a round face (Eglė's model; plan laumkiemis-yard)
        macros=dict(gender=0.0, age=0.15, muscle=0.45, weight=0.52, cupsize=0.0, firmness=0.5,
                    targets={"head/head-round": 0.55}),
        face=dict(skin="#e8bc98", eye="#4a7a9a", hair="#cdac6c", hair_style="braids", hair_asset="elvs_braided_rows", beard=None, brow=0.65,
                  cloth=MADDER, trim=UNDYED, bg="#8a9a6a", female=True),
        height=1.22, walker=False),
    "rimvydas": dict(  # a farmer, about 35: brown hair, a brown beard
        macros=dict(gender=1.0, age=0.58, muscle=0.68, weight=0.55,
                    targets={"head/head-square": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#cc946c", eye="#4a3a2a", hair="#5a3c24", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.2,
                  cloth=LINEN, trim=RED_TRIM, bg="#8a7a4c", female=False),
        height=1.78, walker=True, model="farmer_1"),
    "butrimas": dict(  # an old man, about 75: bald, a white beard
        macros=dict(gender=1.0, age=0.89, muscle=0.38, weight=0.48,
                    targets={"head/head-rectangular": 0.3, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#d09c78", eye="#5a6a6a", hair="#e4e2dc", hair_style="bald", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.3,
                  cloth=LINEN, trim="#6a4a2a", bg="#6a6458", female=False),
        height=1.7, walker=True, model="old_man_1"),
    "mingaile": dict(  # a woman, about 30, a basket on her arm, a headscarf
        macros=dict(gender=0.0, age=0.54, muscle=0.48, weight=0.5, cupsize=0.55, firmness=0.5,
                    targets={"head/head-oval": 0.4}),
        face=dict(skin="#e2b28e", eye="#4a5a3a", hair="#7a5232", hair_style="hidden", beard=None, brow=0.8,
                  cloth=BROWN_WOOL, trim=RED_TRIM, bg="#8c7a5a", female=True, headgear="scarf", scarf="#b09a6a"),
        height=1.65, walker=True, model="woman_basket_1", basket=True),
    "villager": dict(  # a young village woman, about 25: braids, a plain dress (the generic walker)
        macros=dict(gender=0.0, age=0.5, muscle=0.45, weight=0.47, cupsize=0.55, firmness=0.55,
                    targets={"head/head-invertedtriangular": 0.3}),
        face=dict(skin="#e8b896", eye="#5a6a7a", hair="#a07040", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.75,
                  cloth=MOSS, trim=UNDYED, bg="#6a7a8a", female=True),
        height=1.66, walker=True, model="young_woman_1"),
    "ugne": dict(  # the fire keeper (plan magic-guilds), about 35: dark auburn hair in a bun, soot-dark madder
        macros=dict(gender=0.0, age=0.58, muscle=0.5, weight=0.48, cupsize=0.5, firmness=0.45,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#e0aa84", eye="#5a3a22", hair="#6a2a18", hair_style="bun", hair_asset="rehmanpolanski_hair_bun_brown", beard=None, brow=0.85,
                  cloth=MADDER, trim="#d89a3a", bg="#8a4a2a", female=True),
        height=1.66, walker=False),
    "audrius": dict(  # the wind reader (plan magic-guilds), about 60: grey hair, a long grey beard, a lean face
        macros=dict(gender=1.0, age=0.76, muscle=0.4, weight=0.42,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d8a888", eye="#6a8aa4", hair="#a8a8a4", hair_style="short", hair_asset="short04", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.25,
                  cloth=WOAD, trim=LINEN, bg="#5a6a80", female=False),
        height=1.78, walker=False),
    "anselm": dict(  # the Germanic missionary on the river road (plan languages), about 45: a brown wool habit and
        # hood, short brown hair, clean-shaven; a Germanic face (plan germanic-faces)
        macros=dict(people="germanic", gender=1.0, age=0.66, muscle=0.4, weight=0.5,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#e4b898", eye="#5a6a50", hair="#5a4028", hair_style="short", beard="stubble", brow=1.0,
                  cloth="#5a4632", trim="#3a2c1e", bg="#6a5a44", female=False, headgear="hood", hood="#4e3c2a",
                  habit=True, mark="#d8d0bc"),
        height=1.76, walker=False),
    # ---- Kernavė (plan kernave-duke)
    "vytenis": dict(  # the duke, about 50: dark blond hair, a full beard going grey, broad; a madder coat, gold trim
        macros=dict(gender=1.0, age=0.7, muscle=0.7, weight=0.6,
                    targets={"head/head-square": 0.5, "chin/chin-prominent-incr": 0.4}),
        face=dict(skin="#d4a07c", eye="#5a7a8a", hair="#8a7048", hair_style="short", hair_asset="short02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.3,
                  cloth="#7a2a1e", trim="#c8a040", bg="#6a3a2a", female=False),
        height=1.84, walker=False),
    "daugirdas": dict(  # the duke's steward, about 55: grey hair, a short grey beard, lean; a woad coat
        macros=dict(gender=1.0, age=0.73, muscle=0.45, weight=0.45,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#d8a684", eye="#4a5a6a", hair="#9a968e", hair_style="short", hair_asset="short01", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.2,
                  cloth=WOAD, trim=LINEN, bg="#4a5468", female=False),
        height=1.76, walker=False),
    "mantrimas": dict(  # the party's steward (plan fort-steward), about 50: neat greying hair, a moustache he is proud of, well fed; a
        # townsman's plum coat (madder over woad), a linen collar
        macros=dict(gender=1.0, age=0.76, muscle=0.36, weight=0.68,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#e0b08e", eye="#4e5e52", hair="#6a5846", hair_style="short", hair_asset="short04", beard_asset="rehmanpolanski_moustache_viking", beard="full", brow=1.05,
                  cloth="#5a3444", trim=LINEN, bg="#77704e", female=False),
        height=1.74, walker=False),  # never met on the street: in the hall, with the party, in his tent
    "budvydas": dict(  # a gate guard, about 30: brown hair, stubble, strong; brown wool, a dark hood
        macros=dict(gender=1.0, age=0.55, muscle=0.78, weight=0.55,
                    targets={"head/head-square": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#cf9a74", eye="#4a3a2a", hair="#5a3e26", hair_style="short", beard="stubble", brow=1.3,
                  cloth=BROWN_WOOL, trim="#3a2c1e", bg="#6a6050", female=False, headgear="hood", hood="#3e3428"),
        height=1.84, walker=True, model="guard_1"),
    # The other three gates' guards (plan kernave-north-wall): they walk as Budvydas does (his model), so his hood and wool
    "visgirdas": dict(  # the west gate, about 45: greying brown hair, stubble, a round heavy face
        macros=dict(gender=1.0, age=0.67, muscle=0.62, weight=0.64,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#c89470", eye="#5a6a7a", hair="#6e5a46", hair_style="short", beard="stubble", brow=1.2,
                  cloth=BROWN_WOOL, trim="#3a2c1e", bg="#5e5a4a", female=False, headgear="hood", hood="#3e3428"),
        height=1.83, walker=False),
    "gedvilas": dict(  # the east gate, about 35: dark hair, stubble, a long lean face
        macros=dict(gender=1.0, age=0.58, muscle=0.6, weight=0.42,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#c48c68", eye="#3e4a3a", hair="#33261c", hair_style="short", beard="stubble", brow=1.3,
                  cloth=BROWN_WOOL, trim="#3a2c1e", bg="#4e5a5e", female=False, headgear="hood", hood="#3e3428"),
        height=1.8, walker=False),
    "eimantas": dict(  # the north gate, about 20: fair, clean shaven
        macros=dict(gender=1.0, age=0.5, muscle=0.62, weight=0.48,
                    targets={"head/head-oval": 0.4}),
        face=dict(skin="#dcae8a", eye="#5e86a8", hair="#a8844c", hair_style="short", brow=1.0,
                  cloth=BROWN_WOOL, trim="#3a2c1e", bg="#5a6656", female=False, headgear="hood", hood="#3e3428"),
        height=1.86, walker=False),
    # ---- Kernavė's Germanic district (plan kernave-districts): undyed and dark wool, no Order's mark (townsfolk)
    "wendel": dict(  # the Germanic merchant, about 45: blond hair, a trimmed beard, well fed; a dark blue coat
        macros=dict(people="germanic", gender=1.0, age=0.66, muscle=0.45, weight=0.62,
                    targets={"head/head-rectangular": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#e2b494", eye="#5e86a8", hair="#a8844c", hair_style="short", hair_asset="short04", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.1,
                  cloth="#34405a", trim="#c0a050", bg="#6a5a48", female=False),
        height=1.76, walker=False),
    "hartwig": dict(  # the master at arms, about 55: short grey hair, stubble, a strong jaw; a dark leather-brown coat
        macros=dict(people="germanic", gender=1.0, age=0.73, muscle=0.82, weight=0.52,
                    targets={"head/head-square": 0.5, "chin/chin-width-incr": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d4a07e", eye="#6a7a88", hair="#8e8a84", hair_style="short", hair_asset="short01", beard="stubble", brow=1.35,
                  cloth="#4a3a2e", trim="#8a8478", bg="#4e545c", female=False),
        height=1.85, walker=False),
    "jost": dict(  # a cooper in the street, about 35: red-brown hair and beard; a green wool tunic
        macros=dict(people="germanic", gender=1.0, age=0.58, muscle=0.7, weight=0.52,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#dea888", eye="#5a7e9e", hair="#7a4428", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.15,
                  cloth="#46583e", trim="#2c2c26", bg="#7e8a96", female=False),
        height=1.79, walker=True, model="german_man_1"),
    "mechtild": dict(  # a baker in the street, about 40: a white linen veil over a wimple, a slate blue dress
        macros=dict(people="germanic", gender=0.0, age=0.62, muscle=0.47, weight=0.55, cupsize=0.55, firmness=0.45,
                    targets={"head/head-rectangular": 0.3}),
        face=dict(skin="#e6ba9a", eye="#6e8a78", hair="#b8925a", hair_style="hidden", beard=None, brow=0.8,
                  cloth="#50607a", trim="#e2dccc", bg="#8a7458", female=True, headgear="veil", veil="#e2dccc",
                  wimple="#efeadf"),
        height=1.66, walker=True, model="german_woman_1"),
    "dietmar": dict(  # the church's priest (plan church-temple), about 60: a dark habit and hood, grey hair, clean-shaven
        macros=dict(people="germanic", gender=1.0, age=0.77, muscle=0.35, weight=0.58,
                    targets={"head/head-round": 0.3, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#e2b496", eye="#6a7e90", hair="#a4a09a", hair_style="short", hair_asset="short04", beard=None, brow=1.05,
                  cloth="#3e342c", trim="#26201a", bg="#5a5666", female=False, headgear="hood", hood="#342b24",
                  habit=True, mark="#d8d0bc"),
        height=1.72, walker=False),
    # ---- Kernavė's temple of the old gods (plan church-temple)
    "skirgaudas": dict(  # the žynys, about 75: long white beard, white linen with a red woven band
        macros=dict(gender=1.0, age=0.88, muscle=0.38, weight=0.42,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d2a080", eye="#5e7e8e", hair="#dedad0", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.35,
                  cloth=LINEN, trim=RED_TRIM, bg="#6a4a34", female=False),
        height=1.75, walker=False),
    # ---- Kernavė's Slavic district (plan kernave-districts): linen with red embroidery (design.md Looks)
    "radko": dict(  # the fur trader, about 50: dark brown hair going grey, a long beard, broad; a brown coat, red trim
        macros=dict(people="slavic", gender=1.0, age=0.7, muscle=0.7, weight=0.64,
                    targets={"head/head-square": 0.4, "head/head-scale-horiz-incr": 0.2}),
        face=dict(skin="#d2a07e", eye="#5a4430", hair="#5a4634", hair_style="short", hair_asset="short02", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.4,
                  cloth="#6a4a30", trim="#b0281e", bg="#5e6a58", female=False, collar=True, belt="#8a2a1e"),
        height=1.8, walker=False),
    "milena": dict(  # the interpreter, about 60: grey hair under a white scarf with red, a linen dress
        macros=dict(people="slavic", gender=0.0, age=0.77, muscle=0.4, weight=0.5, cupsize=0.5, firmness=0.3,
                    targets={"head/head-round": 0.3}),
        face=dict(skin="#deb090", eye="#6a7078", hair="#a8a29a", hair_style="hidden", beard=None, brow=0.8,
                  cloth="#e6dfcc", trim="#b0281e", bg="#6a5a68", female=True, headgear="scarf", scarf="#dcd4c0", tie="chin",
                  collar=True, belt="#8a2a1e"),
        height=1.62, walker=False),
    "zhdan": dict(  # the miller in the street, about 40: light brown hair, a full beard; a linen shirt, red embroidery
        macros=dict(people="slavic", gender=1.0, age=0.62, muscle=0.72, weight=0.58,
                    targets={"head/head-round": 0.4, "head/head-scale-horiz-incr": 0.15}),
        face=dict(skin="#dcaa88", eye="#7a8590", hair="#8a6a44", hair_style="short", hair_asset="culturalibre_hair_02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.2,
                  cloth="#e6dfcc", trim="#b0281e", bg="#7a6a4c", female=False, collar=True, belt="#b0281e"),
        height=1.78, walker=True, model="slav_man_1"),
    "zlata": dict(  # a young woman in the street, about 25: light brown braids, a linen dress, red embroidery
        macros=dict(people="slavic", gender=0.0, age=0.5, muscle=0.45, weight=0.48, cupsize=0.55, firmness=0.55,
                    targets={"head/head-round": 0.4, "head/head-fat-incr": 0.2}),
        face=dict(skin="#eabe9c", eye="#5a7aa0", hair="#9a7448", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.75,
                  cloth="#e6dfcc", trim="#b0281e", bg="#8a9a7a", female=True, collar=True, belt="#b0281e"),
        height=1.67, walker=True, model="slav_woman_1"),
    "domazhir": dict(  # a carpenter in the lane, about 45 (plan fort-church): the fisherman Gostomysl's model, not Zhdan's beside him
        macros=dict(people="slavic", gender=1.0, age=0.62, muscle=0.82, weight=0.5,
                    targets={"head/head-rectangular": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#d09870", eye="#5a6a4a", hair="#6a5038", hair_style="short", hair_asset="short04", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.3,
                  cloth="#8a7c62", trim="#9a2a20", bg="#8a6a44", female=False, collar=True, belt="#5a3a24"),
        height=1.8, walker=False),
    # ---- Belozersk (plan slavic-prince): the boyar and his steward in the terem, the townsfolk in the streets
    "mstislav": dict(  # the boyar, about 45: chestnut hair, a full beard, a ready smile; a red coat, a sable-edged cap
        macros=dict(people="slavic", gender=1.0, age=0.64, muscle=0.7, weight=0.62,
                    targets={"head/head-round": 0.3, "head/head-scale-horiz-incr": 0.2, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#daa684", eye="#5a7a92", hair="#6e4a2c", hair_style="short", hair_asset="short02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.25,
                  cloth="#8e2a22", trim="#d8b048", bg="#5c4a34", female=False, collar=True, belt="#c8a040",
                  headgear="fur_cap", cap="#a83228", fur="#33251c", cap_boss=True),
        height=1.83, walker=False),
    "tverdislav": dict(  # the steward, about 65: a long grey beard, a lean face; a dark green coat, a tall sable cap
        macros=dict(people="slavic", gender=1.0, age=0.82, muscle=0.42, weight=0.45,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#d6a688", eye="#6a7478", hair="#b4aea4", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.35,
                  cloth="#34482f", trim="#c8a860", bg="#4c4a58", female=False, collar=True, belt="#8a6a30",
                  headgear="fur_cap", cap="#3e4a34", fur="#4a3626"),
        height=1.77, walker=False),
    "gostomysl": dict(  # a fisherman at the landing, about 50: brown hair going grey, a scruffy beard; an undyed shirt
        macros=dict(people="slavic", gender=1.0, age=0.7, muscle=0.75, weight=0.55,
                    targets={"head/head-square": 0.3, "head/head-scale-horiz-incr": 0.2}),
        face=dict(skin="#c88e6a", eye="#5a7a8a", hair="#7a6a58", hair_style="short", hair_asset="short04", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.3,
                  cloth="#8a7c62", trim="#9a2a20", bg="#5a7078", female=False, collar=True, belt="#5a3a24"),
        height=1.8, walker=True, model="slav_man_2"),
    "dobrava": dict(  # a market woman, about 45: a red headscarf, a woad dress over the linen's red cuffs
        macros=dict(people="slavic", gender=0.0, age=0.66, muscle=0.5, weight=0.62, lines=0.3, cupsize=0.6, firmness=0.4,
                    targets={"head/head-round": 0.5, "head/head-fat-incr": 0.2}),
        face=dict(skin="#e2ae8c", eye="#6a7a5a", hair="#7a5a3a", hair_style="hidden", beard=None, brow=0.85,
                  cloth="#3e4e6e", trim="#b0281e", bg="#7a7a5e", female=True, headgear="scarf", scarf="#a8281e", tie="chin",
                  scarf_band=False, collar=True, belt="#b0281e"),
        height=1.64, walker=True, model="slav_woman_2"),
    "nekras": dict(  # an old man on the square, about 75: white hair, a long white beard; a linen shirt, red embroidery
        macros=dict(people="slavic", gender=1.0, age=0.9, muscle=0.35, weight=0.45,
                    targets={"head/head-round": 0.3}),
        face=dict(skin="#d8a686", eye="#7a8a94", hair="#d6d2c8", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.2,
                  cloth="#d8ceb4", trim="#b0281e", bg="#6e6a5a", female=False, collar=True, belt="#8a2a1e"),
        height=1.69, walker=True, model="slav_old_man_1"),
    "putyata": dict(  # a carter, about 35: light brown hair, a full beard; the miller Zhdan's model
        macros=dict(people="slavic", gender=1.0, age=0.58, muscle=0.7, weight=0.52,
                    targets={"head/head-oval": 0.3, "head/head-scale-horiz-incr": 0.15}),
        face=dict(skin="#d6a07a", eye="#4e6a5a", hair="#8a6a44", hair_style="short", hair_asset="culturalibre_hair_02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.15,
                  cloth="#e6dfcc", trim="#b0281e", bg="#6a6e58", female=False, collar=True, belt="#b0281e"),
        height=1.81, walker=False),
    "ratibor": dict(  # the boyar's groom in the kremlin's yard, about 28: brown hair, a short beard; Zhdan's model
        macros=dict(people="slavic", gender=1.0, age=0.53, muscle=0.78, weight=0.5,
                    targets={"head/head-square": 0.3, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#dcac88", eye="#5a4a34", hair="#7e5e3c", hair_style="short", hair_asset="culturalibre_hair_02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.2,
                  cloth="#e6dfcc", trim="#b0281e", bg="#7a5c40", female=False, collar=True, belt="#b0281e"),
        height=1.84, walker=False),
    "milava": dict(  # a young woman with a brother on the boats, about 20: light braids; Zlata's model
        macros=dict(people="slavic", gender=0.0, age=0.46, muscle=0.42, weight=0.45, cupsize=0.5, firmness=0.6,
                    targets={"head/head-oval": 0.3, "head/head-fat-incr": 0.1}),
        face=dict(skin="#ecc2a2", eye="#6a8a6a", hair="#a8804e", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.75,
                  cloth="#e6dfcc", trim="#b0281e", bg="#6a8494", female=True, collar=True, belt="#b0281e"),
        height=1.65, walker=False),
    # ---- Belozersk's trades (plan slavic-shops): portraits only
    "zavid": dict(  # the trader, about 55: a balding crown, a short grey-brown beard, round; a brown coat
        macros=dict(people="slavic", gender=1.0, age=0.74, muscle=0.4, weight=0.72,
                    targets={"head/head-round": 0.5, "head/head-fat-incr": 0.3}),
        face=dict(skin="#e0ac8a", eye="#5a5030", hair="#6e5c4a", hair_style="short", hair_asset="short01", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.1,
                  cloth="#6a3e2e", trim="#c8a050", bg="#8a7048", female=False, collar=True, belt="#c8a040"),
        height=1.72, walker=False),
    "lyubava": dict(  # the tavern keeper, about 38: auburn braids, bare-headed, a linen dress with red embroidery
        macros=dict(people="slavic", gender=0.0, age=0.6, muscle=0.5, weight=0.6, cupsize=0.6, firmness=0.45,
                    targets={"head/head-round": 0.4}),
        face=dict(skin="#eab894", eye="#4e7a6a", hair="#8a4a2a", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.85,
                  cloth="#e6dfcc", trim="#b0281e", bg="#8a5a40", female=True, collar=True, belt="#b0281e"),
        height=1.66, walker=False),
    "kuzma": dict(  # the smith, about 45: black hair, a full black beard, very strong; a dun shirt
        macros=dict(people="slavic", gender=1.0, age=0.65, muscle=0.92, weight=0.66,
                    targets={"head/head-square": 0.5, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#c8906c", eye="#3a3428", hair="#2a2420", hair_style="short", hair_asset="short04", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.4,
                  cloth="#8a7c62", trim="#9a2a20", bg="#6a3a2a", female=False, collar=True, belt="#4a2e1e"),
        height=1.84, walker=False),
    "savva": dict(  # the church's Orthodox priest, about 65: long grey beard, black robe, bare-headed
        macros=dict(people="slavic", gender=1.0, age=0.82, muscle=0.35, weight=0.5,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#dcae90", eye="#5a6a78", hair="#a8a49c", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.15,
                  cloth="#1c1a1c", trim="#1c1a1c", bg="#6a4a30", female=False, belt="#2a2628"),
        height=1.74, walker=False),
    "skaiste": dict(  # the charm seller (plan magic-shop), about 45: black hair in braids, a plum dress
        macros=dict(gender=0.0, age=0.66, muscle=0.42, weight=0.5, cupsize=0.5, firmness=0.4,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#dca884", eye="#4a6a4a", hair="#2e2622", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.95,
                  cloth="#4e2c4a", trim="#c8a050", bg="#4a3e5a", female=True),
        height=1.68, walker=False),
    # ---- Kernavė's guild keepers (plan kernave-guilds), each in the guild's colour
    "gintare": dict(  # fire, about 30: copper hair in a bun, a madder dress
        macros=dict(gender=0.0, age=0.54, muscle=0.5, weight=0.5, cupsize=0.5, firmness=0.5,
                    targets={"head/head-round": 0.3, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#e6b08a", eye="#4e6a3e", hair="#a4502a", hair_style="bun", hair_asset="rehmanpolanski_hair_bun_brown", beard=None, brow=0.85,
                  cloth="#8e3a22", trim="#d8a84a", bg="#7a3a22", female=True),
        height=1.67, walker=False),
    "vejas": dict(  # air, about 25: pale blond hair, a thin face, a light blue tunic
        macros=dict(gender=1.0, age=0.5, muscle=0.42, weight=0.4,
                    targets={"head/head-oval": 0.5, "chin/chin-width-decr": 0.3}),
        face=dict(skin="#e2b294", eye="#7a9ab4", hair="#d2bc88", hair_style="short", hair_asset="culturalibre_hair_02", beard="stubble", brow=0.95,
                  cloth="#6a86a4", trim=LINEN, bg="#7a90a8", female=False),
        height=1.82, walker=False),
    "rusne": dict(  # water, about 40: dark blonde braids, a deep blue dress
        macros=dict(gender=0.0, age=0.62, muscle=0.55, weight=0.52, cupsize=0.55, firmness=0.45,
                    targets={"head/head-oval": 0.3, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#d8a27c", eye="#4a7486", hair="#96784c", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.9,
                  cloth="#2e4a6e", trim="#a8c0cc", bg="#3e5e70", female=True),
        height=1.68, walker=False),
    "zygaudas": dict(  # earth, about 55: a broad face, a grey-brown full beard, brown wool
        macros=dict(gender=1.0, age=0.73, muscle=0.75, weight=0.66,
                    targets={"head/head-square": 0.6, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#c89068", eye="#5a4a34", hair="#7e705c", hair_style="short", hair_asset="short01", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.4,
                  cloth=BROWN_WOOL, trim=MOSS, bg="#4c4434", female=False),
        height=1.75, walker=False),
    "hedwig": dict(  # body, about 50, Germanic: a white linen veil, a moss green dress
        macros=dict(people="germanic", gender=0.0, age=0.7, muscle=0.42, weight=0.54, cupsize=0.5, firmness=0.35,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#e2b494", eye="#6a7e6a", hair="#a89878", hair_style="hidden", beard=None, brow=0.9,
                  cloth=MOSS, trim=LINEN, bg="#6e7a5a", female=True, headgear="veil", veil="#e8e2d2"),
        height=1.65, walker=False),
    "morta": dict(  # spirit, about 65: a dark headscarf, a heather violet dress
        macros=dict(gender=0.0, age=0.81, muscle=0.36, weight=0.42, cupsize=0.45, firmness=0.25,
                    targets={"head/head-oval": 0.5}),
        face=dict(skin="#d8a888", eye="#6a6a7a", hair="#cac6be", hair_style="hidden", beard=None, brow=0.8,
                  cloth="#5a4a66", trim="#c8b060", bg="#463c4e", female=True, headgear="scarf", scarf="#3e3646"),
        height=1.6, walker=False),
    "lubomir": dict(  # mind, about 45, Slavic: a bald head, a short dark beard, grey linen
        macros=dict(people="slavic", gender=1.0, age=0.66, muscle=0.45, weight=0.46,
                    targets={"head/head-round": 0.4}),
        face=dict(skin="#d6a482", eye="#4e5a62", hair="#4a3a2a", hair_style="bald", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.1,
                  cloth="#8a8c88", trim="#4a5a72", bg="#5e6468", female=False),
        height=1.79, walker=False),
    # ---- Kernavė's Baltic trades and townsfolk (plan kernave-shops)
    "aldona": dict(  # the innkeeper, about 50: grey-blond hair in a bun, round and rosy; a madder dress
        macros=dict(gender=0.0, age=0.7, muscle=0.46, weight=0.68, cupsize=0.65, firmness=0.35,
                    targets={"head/head-round": 0.5, "head/head-fat-incr": 0.2}),
        face=dict(skin="#e8b292", eye="#4a6a8a", hair="#b8a882", hair_style="bun", hair_asset="rehmanpolanski_hair_bun_brown", beard=None, brow=0.8,
                  cloth=MADDER, trim=LINEN, bg="#7a5640", female=True),
        height=1.65, walker=False),
    "saulius": dict(  # the market trader, about 35: sandy hair, a thin face, stubble; a woad coat
        macros=dict(gender=1.0, age=0.58, muscle=0.45, weight=0.46,
                    targets={"head/head-oval": 0.4, "chin/chin-width-decr": 0.2}),
        face=dict(skin="#dcaa84", eye="#5a7a4a", hair="#a88a5a", hair_style="short", hair_asset="short04", beard="stubble", brow=1.0,
                  cloth=WOAD, trim="#c8a040", bg="#6a7458", female=False),
        height=1.77, walker=False),
    "kestas": dict(  # the town's smith, about 55: bald, a grey-black full beard, very strong; dark brown wool
        macros=dict(gender=1.0, age=0.73, muscle=0.92, weight=0.68,
                    targets={"head/head-square": 0.5, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#c48a64", eye="#3a3428", hair="#4a443c", hair_style="bald", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.4,
                  cloth="#4a3628", trim=RED_TRIM, bg="#6a3c2c", female=False),
        height=1.83, walker=False),
    "zygintas": dict(  # the pirtininkas of Kernavė (plan pirtis), about 55: a big man, ash-brown hair and beard, a linen shirt
        macros=dict(gender=1.0, age=0.72, muscle=0.74, weight=0.66,
                    targets={"head/head-round": 0.4, "head/head-scale-horiz-incr": 0.2}),
        face=dict(skin="#d49c7a", eye="#5e7e92", hair="#7c6246", hair_style="short", hair_asset="short02", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="full", brow=1.2,
                  cloth=LINEN, trim="#5a7040", bg="#4e3e2e", female=False),
        height=1.84, walker=False),
    "ramune": dict(  # a young townswoman in the street, about 20: dark braids, a woad dress
        macros=dict(gender=0.0, age=0.42, muscle=0.45, weight=0.45, cupsize=0.55, firmness=0.6,
                    targets={"head/head-oval": 0.5, "chin/chin-width-decr": 0.3}),
        face=dict(skin="#e8bc9c", eye="#5a4a2a", hair="#4a2e1c", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.75,
                  cloth=WOAD, trim=LINEN, bg="#8a9a8a", female=True),
        height=1.64, walker=True, model="townswoman_1"),
    "tauras": dict(  # a townsman in the street, about 30: dark hair and beard; an undyed tunic, a red band
        macros=dict(gender=1.0, age=0.55, muscle=0.75, weight=0.55,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#c89470", eye="#4a3a24", hair="#2e2016", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.25,
                  cloth=UNDYED, trim=RED_TRIM, bg="#6a5a44", female=False),
        height=1.81, walker=True, model="townsman_1"),
    "jurate": dict(  # an old townswoman, about 70: a dun headscarf, a moss green dress
        macros=dict(gender=0.0, age=0.84, muscle=0.34, weight=0.54, cupsize=0.5, firmness=0.2,
                    targets={"head/head-round": 0.3}),
        face=dict(skin="#d8a684", eye="#6a7a8a", hair="#d0ccc4", hair_style="hidden", beard=None, brow=0.8,
                  cloth=MOSS, trim=UNDYED, bg="#7a7462", female=True, headgear="scarf", scarf="#6a5844"),
        height=1.57, walker=True, model="old_woman_1"),
    # ---- Medvėgalis' trades and townsfolk (plan pagan-shops); its walkers share Laumkiemis' models, so their portraits
    # keep that model's hair and clothes (walker False: no model of their own)
    "ringaile": dict(  # the innkeeper, about 40: red-brown braids, a moss green dress
        macros=dict(gender=0.0, age=0.64, muscle=0.55, weight=0.6, cupsize=0.6, firmness=0.45,
                    targets={"head/head-square": 0.3, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#dea684", eye="#6a5a3a", hair="#7a4224", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.9,
                  cloth=MOSS, trim=RED_TRIM, bg="#6a5a40", female=True),
        height=1.69, walker=False),
    "rimtautas": dict(  # the trader, about 45: dark hair, a full brown beard, an undyed coat
        macros=dict(gender=1.0, age=0.66, muscle=0.5, weight=0.7,
                    targets={"head/head-round": 0.4, "head/head-fat-incr": 0.2}),
        face=dict(skin="#d4a078", eye="#3e4a52", hair="#4e3626", hair_style="short", hair_asset="culturalibre_hair_02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.1,
                  cloth=UNDYED, trim=WOAD, bg="#5a6a72", female=False),
        height=1.73, walker=False),
    "gailius": dict(  # the smith, about 30: fair short hair, stubble, a broad jaw; a dark madder tunic
        macros=dict(gender=1.0, age=0.54, muscle=0.88, weight=0.6,
                    targets={"head/head-square": 0.3, "chin/chin-prominent-incr": 0.5}),
        face=dict(skin="#c8906a", eye="#5a7a8a", hair="#c0a468", hair_style="short", hair_asset="short04", beard="stubble", brow=1.25,
                  cloth=MADDER, trim="#3a2c20", bg="#5e3424", female=False),
        height=1.8, walker=False),
    "visvaldas": dict(  # the keeper of the Guild of Earth, about 70: a bald head, a long white beard, a brown cloak
        macros=dict(gender=1.0, age=0.86, muscle=0.55, weight=0.42,
                    targets={"head/head-oval": 0.6, "chin/chin-width-decr": 0.2}),
        face=dict(skin="#b88a66", eye="#4a5a3a", hair="#d8d4c8", hair_style="bald", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.4,
                  cloth=BROWN_WOOL, trim=MOSS, bg="#3e3a2c", female=False),
        height=1.72, walker=False),
    "bratila": dict(  # the banshchik of Belozersk (plan banya), about 50: broad, red from the steam, a ginger beard; a linen shirt
        macros=dict(people="slavic", gender=1.0, age=0.7, muscle=0.72, weight=0.72,
                    targets={"head/head-round": 0.5, "head/head-fat-incr": 0.3}),
        face=dict(skin="#dc8e70", eye="#4e7a86", hair="#a0522a", hair_style="short", hair_asset="short01", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.2,
                  cloth=LINEN, trim="#b0281e", bg="#5e6a5a", female=False, collar=True),
        height=1.82, walker=False),
    "daugaile": dict(  # the pirtininkė (plan pirtis), about 60: a straw-coloured headscarf, a linen dress
        macros=dict(gender=0.0, age=0.84, muscle=0.5, weight=0.66, cupsize=0.6, firmness=0.3,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#dca284", eye="#5e7a88", hair="#b0a898", hair_style="hidden", beard=None, brow=0.85,
                  cloth=LINEN, trim=RED_TRIM, bg="#4a3c2e", female=True, headgear="scarf", scarf="#b49c74"),
        height=1.62, walker=False),
    "girdvainis": dict(  # the vaidila of Laumkiemis' grove (plan grove-temple), about 50: brown hair going grey, a full beard, an oak wreath
        macros=dict(gender=1.0, age=0.7, muscle=0.5, weight=0.55,
                    targets={"head/head-oval": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#d49e7c", eye="#5a7a4e", hair="#7a624a", hair_style="short", hair_asset="short01", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.15,
                  cloth=LINEN, trim="#b08a3c", bg="#4e6044", female=False, headgear="wreath", wreath="#5a6e2a"),
        height=1.78, walker=False),
    "gedvyde": dict(  # the old mother of a house, about 75: a madder headscarf, an undyed dress
        macros=dict(gender=0.0, age=0.88, muscle=0.4, weight=0.5, cupsize=0.5, firmness=0.2,
                    targets={"head/head-square": 0.3, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d0a080", eye="#5a6a5a", hair="#dcd8d0", hair_style="hidden", beard=None, brow=0.8,
                  cloth=UNDYED, trim=RED_TRIM, bg="#6e4e42", female=True, headgear="scarf", scarf="#6e3228"),
        height=1.6, walker=False),
    "nomeda": dict(  # a woman with a basket (woman_basket_1's scarf and dress), about 35
        macros=dict(gender=0.0, age=0.58, muscle=0.45, weight=0.46, cupsize=0.5, firmness=0.5,
                    targets={"head/head-round": 0.4, "chin/chin-width-decr": 0.3}),
        face=dict(skin="#e4b694", eye="#4a6a86", hair="#5a3a24", hair_style="hidden", beard=None, brow=0.85,
                  cloth=BROWN_WOOL, trim=RED_TRIM, bg="#7a8468", female=True, headgear="scarf", scarf="#b09a6a"),
        height=1.65, walker=False),
    "kantautas": dict(  # a farmer (farmer_1's hair, beard and shirt), about 40
        macros=dict(gender=1.0, age=0.63, muscle=0.6, weight=0.5,
                    targets={"head/head-oval": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#c49068", eye="#4a6a7a", hair="#5a3c24", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.15,
                  cloth=LINEN, trim=RED_TRIM, bg="#8a825a", female=False),
        height=1.78, walker=False),
    "dailius": dict(  # the master carpenter (townsman_1's hair, beard and tunic; plan fort-church), about 50
        macros=dict(gender=1.0, age=0.7, muscle=0.8, weight=0.55,
                    targets={"head/head-square": 0.4, "chin/chin-prominent-incr": 0.35}),
        face=dict(skin="#c08a66", eye="#4a5a6a", hair="#4a3e34", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth=UNDYED, trim=RED_TRIM, bg="#8a6a3e", female=False),
        height=1.8, walker=False),
    "daumantas": dict(  # an old man (old_man_1's bald head, beard and shirt), about 70
        macros=dict(gender=1.0, age=0.84, muscle=0.45, weight=0.56,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#c89672", eye="#4a4a3a", hair="#e4e2dc", hair_style="bald", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.3,
                  cloth=LINEN, trim="#6a4a2a", bg="#5a6458", female=False),
        height=1.7, walker=False),
    # ---- Medvėgalis' bajoras and sanctuary (plan pagan-chief)
    "skirmantas": dict(  # the bajoras, about 55: iron-grey hair, a long grey-brown beard, broad; dark moss wool, a red band
        macros=dict(gender=1.0, age=0.74, muscle=0.8, weight=0.6,
                    targets={"head/head-square": 0.6, "chin/chin-width-incr": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#c48e6a", eye="#5a7080", hair="#7c7468", hair_style="short", hair_asset="short04", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.5,
                  cloth="#3a4430", trim=RED_TRIM, bg="#4a3a30", female=False),
        height=1.86, walker=False),
    "almantas": dict(  # the krivis, about 80: white hair and beard, gaunt; white linen, a woad band
        macros=dict(gender=1.0, age=0.92, muscle=0.36, weight=0.36,
                    targets={"head/head-oval": 0.5, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#cea082", eye="#7090a0", hair="#eeebe4", hair_style="short", hair_asset="short02", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.4,
                  cloth=LINEN, trim=WOAD, bg="#5a4632", female=False),
        height=1.77, walker=False),
    "austeja": dict(  # the elder vaidilutė, about 45: brown hair in a bun, a rue wreath; white linen
        macros=dict(gender=0.0, age=0.66, muscle=0.45, weight=0.46, cupsize=0.5, firmness=0.4,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#dcac8a", eye="#4a6a5a", hair="#6e5034", hair_style="bun", hair_asset="rehmanpolanski_hair_bun_brown", beard=None, brow=0.85,
                  cloth=LINEN, trim="#d8b048", bg="#6a5038", female=True, headgear="wreath", wreath="#4c6a34"),
        height=1.67, walker=False),
    "rasa": dict(  # the young vaidilutė at the fire, about 22: flaxen braids, a rue wreath, a white linen dress
        macros=dict(gender=0.0, age=0.48, muscle=0.45, weight=0.45, cupsize=0.5, firmness=0.55,
                    targets={"head/head-invertedtriangular": 0.3}),
        face=dict(skin="#ecc09e", eye="#4e82a0", hair="#c4a060", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.7,
                  cloth=LINEN, trim="#d8b048", bg="#6c7c54", female=True, headgear="wreath", wreath="#4c6a34"),
        height=1.66, walker=True, model="vaidilute_1", unarmed=True),
    # ---- Laumkiemis' guards (plan village-guards): hunters in fur
    "norbutas": dict(  # about 40: a brown full beard, broad
        macros=dict(gender=1.0, age=0.62, muscle=0.8, weight=0.6,
                    targets={"head/head-square": 0.5, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#c48e68", eye="#4a5a5a", hair="#5a3e26", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth=LINEN, trim=RED_TRIM, bg="#5a6450", female=False),
        height=1.84, walker=True, guard="fur", model="baltic_guard_1"),
    "dargis": dict(  # about 27: fair hair, stubble, lean
        macros=dict(gender=1.0, age=0.53, muscle=0.7, weight=0.42,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d8a27c", eye="#4a6a86", hair="#a8874e", hair_style="short", beard="stubble", brow=1.1,
                  cloth=UNDYED, trim=MOSS, bg="#5e5a48", female=False),
        height=1.79, walker=True, guard="fur", model="baltic_guard_2"),
    "gintaras": dict(  # about 50: a grey-brown beard; walks as Norbutas does (his model)
        macros=dict(gender=1.0, age=0.7, muscle=0.65, weight=0.5,
                    targets={"head/head-rectangular": 0.4}),
        face=dict(skin="#cc9672", eye="#5a5a4a", hair="#7a6c5a", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="full", brow=1.3,
                  cloth=LINEN, trim=MOSS, bg="#645a4a", female=False),
        height=1.8, walker=False, guard="fur"),
    # ---- the hill fort's guards (plan fort-guards)
    "skomantas": dict(  # the patrol, about 35: dark brown hair and beard; walks as Dargis does (his model)
        macros=dict(gender=1.0, age=0.58, muscle=0.75, weight=0.5,
                    targets={"head/head-oval": 0.3, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#c08a66", eye="#5a4a3a", hair="#3e2c1e", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.3,
                  cloth=UNDYED, trim=MOSS, bg="#4e5a4a", female=False),
        height=1.79, walker=False, guard="fur"),
    "vykintas": dict(  # the archer in the fort, about 45: a long red-blond moustache and beard, narrow face
        macros=dict(gender=1.0, age=0.66, muscle=0.7, weight=0.45,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#d09a78", eye="#4e6e7e", hair="#9a6a3a", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="full", brow=1.2,
                  cloth=LINEN, trim=WOAD, bg="#565a62", female=False),
        height=1.82, walker=True, guard="fur", model="baltic_guard_3"),
    # ---- the duke's castle guards in Kernavė (plan leitis-guards): Leitis, their gear plan leitis-gear's
    "mantvydas": dict(  # at the gate, about 38: a full brown beard
        macros=dict(gender=1.0, age=0.61, muscle=0.85, weight=0.55,
                    targets={"head/head-square": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#c89270", eye="#4a5e70", hair="#5a4028", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth=LINEN, trim=MADDER, bg="#5a3a34", female=False),
        height=1.88, walker=True, guard="leitis", model="leitis_1"),
    "tautginas": dict(  # at the gate, about 28: fair, stubble
        macros=dict(gender=1.0, age=0.54, muscle=0.85, weight=0.45,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.4}),
        face=dict(skin="#dba880", eye="#50708c", hair="#b0905a", hair_style="short", beard="stubble", brow=1.15,
                  cloth=LINEN, trim=MADDER, bg="#4e4a52", female=False),
        height=1.9, walker=True, guard="leitis", model="leitis_2"),
    "vilgaudas": dict(  # in the yard, about 50: a grey moustache and short beard
        macros=dict(gender=1.0, age=0.7, muscle=0.78, weight=0.55,
                    targets={"head/head-rectangular": 0.5}),
        face=dict(skin="#cc9674", eye="#5a6058", hair="#8a8478", hair_style="short", hair_asset="short01", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.25,
                  cloth=LINEN, trim=MADDER, bg="#54483c", female=False),
        height=1.85, walker=True, guard="leitis", model="leitis_3"),
    "jaugaila": dict(  # in the yard, about 33: a dark short beard; walks as Mantvydas does (his model)
        macros=dict(gender=1.0, age=0.57, muscle=0.82, weight=0.5,
                    targets={"head/head-round": 0.3, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#bf8862", eye="#4a3a2a", hair="#35271c", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard"], beard="full", brow=1.3,
                  cloth=LINEN, trim=MADDER, bg="#4a4e46", female=False),
        height=1.86, walker=False, guard="leitis"),
    # ---- Ritterburg (plan order-commander): the Order's commander and his scribe, the men-at-arms (guard "order"), the
    # Germanic townsfolk; the conquered Balts outside the walls share Laumkiemis' and Kernavė's models, so their portraits keep
    # that model's hair and clothes (so do the townsfolk who share one)
    "konrad": dict(  # the commander, a crusader, about 50: ash-blond hair going grey, a short beard, a hard jaw; mail, a white surcoat
        macros=dict(people="germanic", gender=1.0, age=0.7, muscle=0.75, weight=0.45,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#dcac8c", eye="#7a96ac", hair="#a09478", hair_style="short", hair_asset="short01", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.2,
                  cloth="#dedacc", trim="#26262c", bg="#4a4e58", female=False),
        height=1.86, walker=False, guard="knight"),
    "ludger": dict(  # the commander's scribe, a monk, about 45: tonsured, brown hair, thin; a dark habit, the white mark
        macros=dict(people="germanic", gender=1.0, age=0.66, muscle=0.32, weight=0.36,
                    targets={"head/head-oval": 0.5, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#e6bc9e", eye="#6a7a5a", hair="#6a4a30", hair_style="tonsure", beard=None, brow=0.95,
                  cloth="#38302c", trim="#241e1a", bg="#6a5c48", female=False, habit=True, mark="#e4e0d6"),
        height=1.73, walker=False),
    "wigand": dict(  # at the castle gate, about 32: dark blond, stubble
        macros=dict(people="germanic", gender=1.0, age=0.56, muscle=0.82, weight=0.5,
                    targets={"head/head-square": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d8a684", eye="#5a82a0", hair="#8a6c42", hair_style="short", beard="stubble", brow=1.2,
                  cloth="#dedacc", trim="#26262c", bg="#565c66", female=False),
        height=1.87, walker=True, guard="order", model="order_guard_1"),
    "gernot": dict(  # at the castle gate, about 45: a red-brown beard
        macros=dict(people="germanic", gender=1.0, age=0.66, muscle=0.8, weight=0.56,
                    targets={"head/head-rectangular": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#d09a78", eye="#6a7a6a", hair="#7a4a2c", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.25,
                  cloth="#dedacc", trim="#26262c", bg="#5a5048", female=False),
        height=1.84, walker=True, guard="order", model="order_guard_2"),
    "ruprecht": dict(  # at the south gate, about 50: a grey beard (Gernot's model)
        macros=dict(people="germanic", gender=1.0, age=0.7, muscle=0.76, weight=0.6,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#d4a080", eye="#5a6a7a", hair="#8c8274", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.3,
                  cloth="#dedacc", trim="#26262c", bg="#4e565a", female=False),
        height=1.82, walker=False, guard="order"),
    "lothar": dict(  # in the castle's yard, about 25: fair, clean-shaven (Wigand's model)
        macros=dict(people="germanic", gender=1.0, age=0.52, muscle=0.78, weight=0.46,
                    targets={"head/head-oval": 0.5}),
        face=dict(skin="#e4b698", eye="#5a8ab0", hair="#c0a062", hair_style="short", beard="stubble", brow=1.0,
                  cloth="#dedacc", trim="#26262c", bg="#5e5a50", female=False),
        height=1.88, walker=False, guard="order"),
    "berthold": dict(  # at the east gate, about 38: a dark stubble, a broken nose's look (Wigand's model)
        macros=dict(people="germanic", gender=1.0, age=0.61, muscle=0.84, weight=0.55,
                    targets={"head/head-square": 0.6, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#cc9672", eye="#4a5a5a", hair="#4a3626", hair_style="short", beard="stubble", brow=1.35,
                  cloth="#dedacc", trim="#26262c", bg="#54504a", female=False),
        height=1.86, walker=False, guard="order"),
    "volkmar": dict(  # a cloth merchant, about 58: grey hair, clean-shaven, stout; a madder coat
        macros=dict(people="germanic", gender=1.0, age=0.75, muscle=0.4, weight=0.68,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#e0ae90", eye="#6a86a0", hair="#a29c92", hair_style="short", hair_asset="short04", beard="stubble", brow=1.05,
                  cloth="#6e3428", trim="#c0a860", bg="#6a5e50", female=False),
        height=1.74, walker=True, model="german_man_2"),
    "frowin": dict(  # a carter, about 50: grey-brown hair, stubble (Volkmar's model)
        macros=dict(people="germanic", gender=1.0, age=0.7, muscle=0.7, weight=0.62,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#cc9874", eye="#5a6a5a", hair="#968e82", hair_style="short", hair_asset="short04", beard="stubble", brow=1.2,
                  cloth="#6e3428", trim="#c0a860", bg="#7a7e6a", female=False),
        height=1.78, walker=False),
    "lutz": dict(  # an apprentice, about 19: straw-blond, thin; an ochre tunic
        macros=dict(people="germanic", gender=1.0, age=0.38, muscle=0.45, weight=0.4,
                    targets={"head/head-oval": 0.5, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#ecc0a2", eye="#5a90b8", hair="#cfae6c", hair_style="short", hair_asset="short01", beard=None, brow=0.85,
                  cloth="#a07a3c", trim="#3a3428", bg="#7c8c96", female=False),
        height=1.76, walker=True, model="german_man_3"),
    "eckart": dict(  # a mason, about 40: red-brown hair and beard, broad (Jost's model)
        macros=dict(people="germanic", gender=1.0, age=0.62, muscle=0.8, weight=0.55,
                    targets={"head/head-square": 0.4, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#d49e7c", eye="#6a7a86", hair="#7a4a2e", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.2,
                  cloth="#46583e", trim="#2c2c26", bg="#8a7a66", female=False),
        height=1.81, walker=False),
    "tilman": dict(  # a tanner, about 33: red-brown hair and beard, lean (Jost's model)
        macros=dict(people="germanic", gender=1.0, age=0.57, muscle=0.6, weight=0.42,
                    targets={"head/head-rectangular": 0.5}),
        face=dict(skin="#d8a482", eye="#5a8292", hair="#844a28", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.05,
                  cloth="#46583e", trim="#2c2c26", bg="#6e7a70", female=False),
        height=1.76, walker=False),
    "veit": dict(  # the mason's boy, about 9: red-brown hair as Eckart's, round (Linas' model; plan ritterburg-quarters)
        macros=dict(people="germanic", gender=1.0, age=0.16, muscle=0.5, weight=0.52,
                    targets={"head/head-round": 0.5}),
        face=dict(skin="#eabfa0", eye="#6a7a86", hair="#8a5432", hair_style="short", hair_asset="short04", beard=None, brow=0.7,
                  cloth=LINEN, trim=RED_TRIM, bg="#8a8464", female=False),
        height=1.3, walker=False),
    "gisela": dict(  # a merchant's daughter, about 20: golden blonde braids, a wine red dress
        macros=dict(people="germanic", gender=0.0, age=0.41, muscle=0.44, weight=0.45, cupsize=0.52, firmness=0.55,
                    targets={"head/head-oval": 0.6, "chin/chin-prominent-incr": 0.15}),
        face=dict(skin="#f0c6aa", eye="#5a8cb4", hair="#d0a860", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.7,
                  cloth="#6a2836", trim="#d8c890", bg="#7a8a96", female=True),
        height=1.68, walker=True, model="german_woman_2"),
    "trude": dict(  # a maid, about 24: blonde braids (Gisela's model)
        macros=dict(people="germanic", gender=0.0, age=0.48, muscle=0.5, weight=0.52, cupsize=0.52, firmness=0.55,
                    targets={"head/head-round": 0.4}),
        face=dict(skin="#e8ba98", eye="#6a8a78", hair="#c49c58", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.8,
                  cloth="#6a2836", trim="#d8c890", bg="#8a8468", female=True),
        height=1.64, walker=False),
    "walburga": dict(  # an old widow, about 70: a black dress, a dun veil over a wimple
        macros=dict(people="germanic", gender=0.0, age=0.84, muscle=0.34, weight=0.46, cupsize=0.52, firmness=0.22,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#dcae92", eye="#6a7a8a", hair="#c8c4bc", hair_style="hidden", beard=None, brow=0.8,
                  cloth="#34323a", trim="#8a8478", bg="#6a6660", female=True, headgear="veil", veil="#8c8270",
                  wimple="#cfc6b4"),
        height=1.58, walker=True, model="german_woman_3"),
    "ottilie": dict(  # a weaver, about 35: a white linen veil over a wimple, a slate blue dress (Mechtild's model)
        macros=dict(people="germanic", gender=0.0, age=0.58, muscle=0.46, weight=0.48, cupsize=0.52, firmness=0.4,
                    targets={"head/head-oval": 0.5}),
        face=dict(skin="#e8bea0", eye="#5a7e9a", hair="#b08a54", hair_style="hidden", beard=None, brow=0.8,
                  cloth="#50607a", trim="#e2dccc", bg="#8a7e92", female=True, headgear="veil", veil="#e2dccc",
                  wimple="#efeadf"),
        height=1.67, walker=False),
    "vaisnoras": dict(  # a Baltic farmer on the Order's fields, about 45: a brown beard (the farmer's model)
        macros=dict(gender=1.0, age=0.66, muscle=0.7, weight=0.46,
                    targets={"head/head-rectangular": 0.4}),
        face=dict(skin="#c48c66", eye="#5a5a4a", hair="#54402c", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.25,
                  cloth="#e9e4d6", trim="#9a2a20", bg="#7a7450", female=False),
        height=1.77, walker=False),
    "girdene": dict(  # an old Baltic woman, about 72 (Jūratė's model)
        macros=dict(gender=0.0, age=0.86, muscle=0.34, weight=0.44, cupsize=0.52, firmness=0.22,
                    targets={"head/head-oval": 0.4}),
        face=dict(skin="#d2a07e", eye="#5a6a70", hair="#d0ccc4", hair_style="hidden", beard=None, brow=0.85,
                  cloth="#5a6a48", trim="#c8b88a", bg="#66705a", female=True, headgear="scarf", scarf="#6a5844"),
        height=1.56, walker=False),
    "mante": dict(  # a Baltic woman, about 32, a basket on her arm (Mingailė's model)
        macros=dict(gender=0.0, age=0.55, muscle=0.5, weight=0.5, cupsize=0.52, firmness=0.4,
                    targets={"head/head-round": 0.3}),
        face=dict(skin="#e0b08c", eye="#4e7a92", hair="#a07c4c", hair_style="hidden", beard=None, brow=0.8,
                  cloth="#7a5a3c", trim="#9a2a20", bg="#7e8a6a", female=True, headgear="scarf", scarf="#b09a6a"),
        height=1.66, walker=False),
    "jogaudas": dict(  # a Baltic boy, about 11 (Linas' model)
        macros=dict(gender=1.0, age=0.18, muscle=0.5, weight=0.42,
                    targets={"head/head-oval": 0.4}),
        face=dict(skin="#e0b088", eye="#5a6a4a", hair="#c4a468", hair_style="short", hair_asset="short04", beard=None, brow=0.75,
                  cloth="#e9e4d6", trim="#9a2a20", bg="#8a8a62", female=False),
        height=1.38, walker=False),
    # ---- Medvėgalis' warriors (plan medvegalis-fort-life): they walk as Laumkiemis' guards do (baltic_guard_1 to _3)
    "sirvydas": dict(  # at the fort's gate, about 55: grey hair and beard, heavy
        macros=dict(gender=1.0, age=0.73, muscle=0.75, weight=0.62,
                    targets={"head/head-square": 0.5, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#c08c68", eye="#5a6a72", hair="#8c8478", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth=LINEN, trim=RED_TRIM, bg="#54584e", female=False),
        height=1.86, walker=False, guard="fur"),
    "bugaila": dict(  # at the fort's gate, about 20: fair, no beard yet
        macros=dict(gender=1.0, age=0.5, muscle=0.62, weight=0.45,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#dcae8a", eye="#4a7a9a", hair="#c0a060", hair_style="short", beard="stubble", brow=1.0,
                  cloth=UNDYED, trim=MOSS, bg="#6a6a58", female=False),
        height=1.8, walker=False, guard="fur"),
    "norvilas": dict(  # on the wall, about 40: dark red hair and beard, lean
        macros=dict(gender=1.0, age=0.62, muscle=0.7, weight=0.42,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d09a78", eye="#5a7a5a", hair="#7a3e22", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.25,
                  cloth=LINEN, trim=WOAD, bg="#4e5a60", female=False),
        height=1.82, walker=False, guard="fur"),
    "eidmantas": dict(  # before the hall, about 45: black-brown hair, a trimmed beard, broad
        macros=dict(gender=1.0, age=0.66, muscle=0.85, weight=0.55,
                    targets={"head/head-square": 0.6, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#b98260", eye="#3e3428", hair="#2c2018", hair_style="short", hair_asset="short04", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.4,
                  cloth=LINEN, trim=RED_TRIM, bg="#5c4a3a", female=False),
        height=1.88, walker=False, guard="fur"),
    "tolvydas": dict(  # before the hall, about 30: light brown hair and beard, a round face
        macros=dict(gender=1.0, age=0.55, muscle=0.72, weight=0.58,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#d8a47e", eye="#5a6a7a", hair="#8a6a40", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.15,
                  cloth=UNDYED, trim=MOSS, bg="#665c46", female=False),
        height=1.81, walker=False, guard="fur"),
    "ginvilas": dict(  # at the bailey's gate to the village, about 35: dark blond, stubble, a long face
        macros=dict(gender=1.0, age=0.58, muscle=0.72, weight=0.48,
                    targets={"head/head-rectangular": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#c89470", eye="#4e6e7e", hair="#8e7444", hair_style="short", beard="stubble", brow=1.3,
                  cloth=UNDYED, trim=MOSS, bg="#58644e", female=False),
        height=1.8, walker=False, guard="fur"),
    "vainoras": dict(  # at the bailey's gate to the ledge road, about 60: a white moustache and beard, lean
        macros=dict(gender=1.0, age=0.77, muscle=0.6, weight=0.42,
                    targets={"head/head-oval": 0.3, "chin/chin-prominent-incr": 0.4}),
        face=dict(skin="#cc9672", eye="#5a6a6a", hair="#c8c2b6", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="full", brow=1.3,
                  cloth=LINEN, trim=WOAD, bg="#5e5a52", female=False),
        height=1.79, walker=False, guard="fur"),
    # ---- the children of its green
    "mazvydas": dict(  # a boy, about 9: brown hair, freckled and round (Linas' model)
        macros=dict(gender=1.0, age=0.15, muscle=0.5, weight=0.52,
                    targets={"head/head-round": 0.5}),
        face=dict(skin="#dea880", eye="#5a4a2a", hair="#7a5430", hair_style="short", hair_asset="short04", beard=None, brow=0.75,
                  cloth=LINEN, trim=RED_TRIM, bg="#7a8a62", female=False),
        height=1.3, walker=False),
    "egle": dict(  # a girl, about 10: flaxen hair in braids, a madder dress
        macros=dict(gender=0.0, age=0.17, muscle=0.45, weight=0.45, cupsize=0.0, firmness=0.5,
                    targets={"head/head-round": 0.3}),
        face=dict(skin="#ecc0a0", eye="#4a7a9a", hair="#d8bc80", hair_style="braids", hair_asset="elvs_braided_rows", beard=None, brow=0.65,
                  cloth=MADDER, trim=UNDYED, bg="#8a9a7a", female=True),
        height=1.32, walker=True, model="girl_1", unarmed=True),
    # ---- the givers of the second promotions (plan promotion-quests)
    "tarvydas": dict(  # the sorcerer apart from Medvėgalis, about 65: long face, wild grey hair, a dark violet coat
        macros=dict(gender=1.0, age=0.82, muscle=0.35, weight=0.38,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.5}),
        face=dict(skin="#d0a080", eye="#7a9ab0", hair="#8e8a88", hair_style="short", hair_asset="culturalibre_hair_02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.5,
                  cloth="#3a2e4e", trim="#a8763a", bg="#4a4258", female=False),
        height=1.82, walker=False),
    "girstautas": dict(  # the four proofs' giver in Kernavė's temple (plan proofs-giver), about 80: gaunt, weathered, a bald
        # head, a thin white beard; a slate blue robe with an ember red band
        macros=dict(gender=1.0, age=0.91, muscle=0.32, weight=0.3,
                    targets={"head/head-oval": 0.5, "chin/chin-prominent-incr": 0.4, "nose/nose-hump-incr": 0.4}),
        face=dict(skin="#c99a7c", eye="#54707c", hair="#e2ded6", hair_style="bald", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.5,
                  cloth="#35454f", trim="#b4502a", bg="#5c4a34", female=False),
        height=1.77, walker=False),
    "milda": dict(  # the žiniuonė, about 55: grey-blond braids, a moss green dress with a rust trim
        macros=dict(gender=0.0, age=0.74, muscle=0.46, weight=0.5, cupsize=0.5, firmness=0.3,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#d8a680", eye="#4e6e4a", hair="#b0a486", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.95,
                  cloth="#4e5c3a", trim="#b0602a", bg="#5e5a3e", female=True),
        height=1.67, walker=False),
    "sieghard": dict(  # Ritterburg's master of arms, about 50: his head cropped to iron-grey stubble, a broad
        # face, a flat fighter's nose, a dark moustache alone; the Order's mark
        macros=dict(people="germanic", gender=1.0, age=0.7, lines=0.45, muscle=0.88, weight=0.62,
                    targets={"head/head-round": 0.5, "head/head-scale-horiz-incr": 0.35, "head/head-scale-vert-decr": 0.3, "head/head-fat-incr": 0.2,
                             "chin/chin-width-incr": 0.6, "nose/nose-scale-horiz-incr": 0.7, "nose/nose-scale-vert-decr": 0.4,
                             "nose/nose-hump-decr": 0.5, "nose/nose-width2-incr": 0.6}),
        face=dict(skin="#c68e6c", eye="#5e5038", hair="#4e4943", hair_style="cropped", beard_asset="rehmanpolanski_moustache_viking", beard="stubble", brow=1.4,
                  cloth="#d8d2c2", trim="#26241f", bg="#5c4238", female=False),
        height=1.86, walker=False, guard="knight"),
    "tikhon": dict(  # the hunter by Belozersk, about 65: a long grey beard, weathered; a dark hood, brown wool
        macros=dict(people="slavic", gender=1.0, age=0.81, muscle=0.55, weight=0.42,
                    targets={"head/head-round": 0.3, "head/head-scale-horiz-incr": 0.1}),
        face=dict(skin="#c08a66", eye="#5a6a5a", hair="#9a948a", hair_style="short", hair_asset="short01", beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.4,
                  cloth="#5a4a34", trim="#8a2a1e", bg="#3e4e3c", female=False, headgear="hood", hood="#3c3a2c"),
        height=1.73, walker=False),
    # ---- Ritterburg's trades (plan order-shops): the priest, the scrivener, the innkeeper, the merchant, the armourer
    "gerold": dict(  # the priest, about 60: tonsured, grey, full in the face; a brown habit, the white mark
        macros=dict(people="germanic", gender=1.0, age=0.78, muscle=0.4, weight=0.62,
                    targets={"head/head-round": 0.5, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#e2b094", eye="#5a7486", hair="#a8a29a", hair_style="tonsure", beard=None, brow=0.9,
                  cloth="#4a3a2c", trim="#2a211a", bg="#64584c", female=False, habit=True, mark="#e4e0d6"),
        height=1.74, walker=False),
    "ambrosius": dict(  # a scrivener, about 50: thin, a bald crown's brown fringe, a grey-green coat
        macros=dict(people="germanic", gender=1.0, age=0.7, muscle=0.3, weight=0.3,
                    targets={"head/head-oval": 0.6, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#e8c2a4", eye="#6a6a4a", hair="#7a6450", hair_style="tonsure", beard=None, brow=1.1,
                  cloth="#4e5a50", trim="#c8bc98", bg="#7a6e58", female=False),
        height=1.72, walker=False),
    "kunigunde": dict(  # an innkeeper, about 45: stout, a white linen veil, a brick-red dress
        macros=dict(people="germanic", gender=0.0, age=0.66, muscle=0.55, weight=0.72, cupsize=0.6, firmness=0.3,
                    targets={"head/head-round": 0.5}),
        face=dict(skin="#e6b092", eye="#5a80a0", hair="#9a7448", hair_style="hidden", beard=None, brow=0.95,
                  cloth="#7a3c2c", trim="#e2dccc", bg="#8a7458", female=True, headgear="veil", veil="#e6e0d0"),
        height=1.66, walker=False),
    "dieter": dict(  # a merchant, about 40: dark blond, a trimmed beard, a deep blue coat
        macros=dict(people="germanic", gender=1.0, age=0.62, muscle=0.5, weight=0.56,
                    targets={"head/head-rectangular": 0.3}),
        face=dict(skin="#dcaa8a", eye="#4a6a8a", hair="#96743e", hair_style="short", hair_asset="short01", beard_asset=["wdg_scruffy_beard"], beard="full", brow=1.0,
                  cloth="#2e4460", trim="#c0a860", bg="#6a6e72", female=False),
        height=1.79, walker=False),
    "reinhold": dict(  # the armourer, about 55: broad, grey beard, a leather-brown coat
        macros=dict(people="germanic", gender=1.0, age=0.72, muscle=0.92, weight=0.66,
                    targets={"head/head-square": 0.6, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#cc9270", eye="#5a6670", hair="#8a8278", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth="#5a4430", trim="#2a2420", bg="#4e4a48", female=False),
        height=1.83, walker=False),
    # ---- walkers with a trade of the soul (plans monk-walker, orthodox-priest-walker, vaidila-walker)
    "anno": dict(  # a monk of the Order, about 35: lean, tonsured, red-brown hair; a grey-brown habit, the white mark, a rope
        macros=dict(people="germanic", gender=1.0, age=0.58, muscle=0.42, weight=0.36,
                    targets={"head/head-rectangular": 0.5, "chin/chin-prominent-incr": 0.3, "chin/chin-width-decr": 0.2}),
        face=dict(skin="#e0ae90", eye="#6a7a88", hair="#633c2a", hair_style="tonsure", hair_asset="short02", beard=None, brow=1.1,
                  cloth="#63584c", trim="#63584c", bg="#6c6456", female=False, habit=True, cowl=True, hem=0.13, sleeve=0.9,
                  sleeves="wide", mark="#e8e4da", mark_z=1.29, mark_size=1.35, rope="#c2ad82"),
        height=1.8, walker=True, model="monk_1", unarmed=True),
    "kuno": dict(  # a novice, about 20: blonde, not tonsured; the same habit without the mark
        macros=dict(people="germanic", gender=1.0, age=0.34, muscle=0.44, weight=0.48,
                    targets={"head/head-round": 0.4}),
        face=dict(skin="#ecc0a2", eye="#5a8ab0", hair="#cfa85e", hair_style="short", hair_asset="short01", beard=None, brow=0.8,
                  cloth="#6e6354", trim="#6e6354", bg="#7a7058", female=False, habit=True, cowl=True, hem=0.13, sleeve=0.9,
                  sleeves="wide", rope="#c2ad82"),
        height=1.72, walker=True, model="monk_2", unarmed=True),
    "iona": dict(  # an Orthodox priest in the streets, about 55: long dark hair and beard going grey, a soft cap; a dark
        # blue-grey robe over linen, a wooden cross
        macros=dict(people="slavic", gender=1.0, age=0.85, lines=0.5, muscle=0.45, weight=0.56,
                    targets={"head/head-oval": 0.3, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#d6a282", eye="#5a4a34", hair="#64564c", hair_style="long", hair_asset="culturalibre_hair_01",
                  beard_asset=["rehmanpolanski_beard_viking", "rehmanpolanski_moustache_viking"], beard="long", brow=1.3,
                  cloth="#3a4252", trim="#3a4252", bg="#7a5a40", female=False, robe=True, hem=0.13, sleeve=0.55, sleeves="wide",
                  undersleeve=LINEN, neck_band=RED_TRIM, cross="#9a6a3c", belt="#6a4a34", headgear="cap", cap="#22242c"),
        height=1.78, walker=True, model="slav_priest_1", unarmed=True),
    "mintautas": dict(  # a vaidila, about 40, after docs/plan/references/baltic-priest.png: brown hair and beard, a straw
        # wreath, a white tunic with blue woven bands and tassels, bare legs, a bowl
        macros=dict(gender=1.0, age=0.62, muscle=0.58, weight=0.5,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#d8a480", eye="#5a6a4a", hair="#5e4028", hair_style="short", hair_asset="culturalibre_hair_05",
                  beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.1,
                  cloth=LINEN, trim="#34589a", bg="#5e6e58", female=False, hem=0.52, hem_band=0.05, sleeve=0.92, sleeves="full",
                  neck_band="#34589a", front_band=0.07, belt="#2e2824", tassels=True, barefoot=True,
                  headgear="straw_wreath", wreath="#d2b060"),
        height=1.77, walker=True, model="vaidila_1", unarmed=True, bowl=True),
    # ---- Belozersk's guards and more of its people (plan belozersk-town-life)
    "vyshata": dict(  # the boyar's druzhina, at the kremlin's gate, about 40: a brown beard; mail over a red kaftan
        macros=dict(people="slavic", gender=1.0, age=0.62, muscle=0.82, weight=0.56,
                    targets={"head/head-square": 0.3, "head/head-scale-horiz-incr": 0.2}),
        face=dict(skin="#d4a07c", eye="#6a7a86", hair="#6e4c2e", hair_style="short", hair_asset="short02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.25,
                  cloth="#8e2a20", trim="#c8a860", bg="#5c5a54", female=False),
        height=1.86, walker=True, guard="druzhina", model="slav_guard_1"),
    "radim": dict(  # at the kremlin's gate, about 27: fair stubble (Vyshata's model)
        macros=dict(people="slavic", gender=1.0, age=0.53, muscle=0.78, weight=0.48,
                    targets={"head/head-oval": 0.4}),
        face=dict(skin="#e2b494", eye="#5a86a4", hair="#b4925c", hair_style="short", beard="stubble", brow=1.05,
                  cloth="#8e2a20", trim="#c8a860", bg="#665a4a", female=False),
        height=1.84, walker=False, guard="druzhina"),
    "stanil": dict(  # in the kremlin's yard, about 58: a grey beard, stout (Vyshata's model)
        macros=dict(people="slavic", gender=1.0, age=0.76, muscle=0.74, weight=0.64,
                    targets={"head/head-round": 0.4, "chin/chin-width-incr": 0.2}),
        face=dict(skin="#cc9672", eye="#5a6a7a", hair="#a49c8e", hair_style="short", hair_asset="short02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth="#8e2a20", trim="#c8a860", bg="#50585e", female=False),
        height=1.83, walker=False, guard="druzhina"),
    "tretyak": dict(  # a boy on the west street, about 10: a round face, straw hair (Linas' model)
        macros=dict(people="slavic", gender=1.0, age=0.17, muscle=0.45, weight=0.5,
                    targets={"head/head-round": 0.5}),
        face=dict(skin="#eabd9c", eye="#6a8a96", hair="#c8a870", hair_style="short", hair_asset="short04", beard=None, brow=0.7,
                  cloth="#e6dfcc", trim="#b0281e", bg="#7a8c74", female=False, collar=True),
        height=1.36, walker=False),
    "nezhdana": dict(  # Gostomysl's wife at the landing, about 48: a green headscarf (Dobrava's model)
        macros=dict(people="slavic", gender=0.0, age=0.68, muscle=0.5, weight=0.56, cupsize=0.55, firmness=0.35,
                    targets={"head/head-square": 0.2, "head/head-round": 0.2}),
        face=dict(skin="#d49c78", eye="#5a7a8a", hair="#7a6248", hair_style="hidden", beard=None, brow=0.9,
                  cloth="#4a5a74", trim="#b0281e", bg="#5e7276", female=True, headgear="scarf", scarf="#5c7252", tie="chin",
                  collar=True, belt="#8a2a1e"),
        height=1.63, walker=False),
    "gleb": dict(  # a trader down with the salt boats, about 44: a dark beard, a plum kaftan (Gostomysl's model)
        macros=dict(people="slavic", gender=1.0, age=0.65, muscle=0.5, weight=0.64,
                    targets={"head/head-round": 0.3, "head/head-fat-incr": 0.2}),
        face=dict(skin="#cc9470", eye="#4a3a2a", hair="#3e2c20", hair_style="short", hair_asset="short01", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.2,
                  cloth="#5a3a4a", trim="#c8a860", bg="#78684c", female=False, collar=True, belt="#8a6a30"),
        height=1.77, walker=False),
    "khoten": dict(  # a carter on the south street, about 30: a red-blond beard (Zhdan's model)
        macros=dict(people="slavic", gender=1.0, age=0.56, muscle=0.76, weight=0.52,
                    targets={"head/head-rectangular": 0.3}),
        face=dict(skin="#deaa88", eye="#6a8a6a", hair="#a8683a", hair_style="short", hair_asset="culturalibre_hair_02", beard_asset="grinsegold_beard_sigmund_wip", beard="full", brow=1.1,
                  cloth="#e6dfcc", trim="#b0281e", bg="#6a6e58", female=False, collar=True, belt="#b0281e"),
        height=1.82, walker=False),
    # ---- the lair south of Medvėgalis (plan bandit-lair)
    "jogaile": dict(  # Rimtautas' daughter, about 20: his dark hair in a long braid, thin after a month in a cell, woad blue
        macros=dict(gender=0.0, age=0.4, muscle=0.42, weight=0.38, cupsize=0.5, firmness=0.7,
                    targets={"head/head-oval": 0.4, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#e0b08c", eye="#4a5a5e", hair="#4e3626", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.95,
                  cloth=WOAD, trim=RED_TRIM, bg="#4a4640", female=True),
        height=1.64, walker=False),
    "kiaune": dict(  # the bandits' go-between, about 42: narrow, a pointed chin, stubble, thin sandy hair (Volkmar's model)
        macros=dict(gender=1.0, age=0.64, muscle=0.5, weight=0.36,
                    targets={"head/head-triangular": 0.5, "chin/chin-prominent-incr": 0.4}),
        face=dict(skin="#c89470", eye="#7a7448", hair="#8a6a48", hair_style="short", hair_asset="short04", beard="stubble", brow=0.9,
                  cloth="#6e3428", trim="#c0a860", bg="#4e5a44", female=False),
        height=1.76, walker=False),
    # ---- Vilkakalnis (plan fort-buildings): an engineer in Kernavė, the two charm keepers, two guests of the tavern, the guard
    "burkhard": dict(  # an engineer, about 52: broad, a cropped grey beard, a dark blue coat (Volkmar's model)
        macros=dict(people="germanic", gender=1.0, age=0.71, muscle=0.76, weight=0.62,
                    targets={"head/head-square": 0.5, "chin/chin-width-incr": 0.4}),
        face=dict(skin="#cf9a78", eye="#5a7080", hair="#8a8076", hair_style="short", hair_asset="short01", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.35,
                  cloth="#35445c", trim="#a89468", bg="#7c7264", female=False),
        height=1.82, walker=False),
    "fort_charms_order": dict(  # Brother Tilo, about 28: thin, tonsured, dark blond (Anno's model and habit)
        macros=dict(people="germanic", gender=1.0, age=0.5, muscle=0.36, weight=0.34,
                    targets={"head/head-oval": 0.6, "chin/chin-width-decr": 0.3}),
        face=dict(skin="#ecc2a4", eye="#5a7a6a", hair="#8e7048", hair_style="tonsure", hair_asset="short02", beard=None, brow=0.95,
                  cloth="#63584c", trim="#63584c", bg="#56606c", female=False, habit=True, cowl=True, hem=0.13, sleeve=0.9,
                  sleeves="wide", mark="#e8e4da", mark_z=1.29, mark_size=1.35, rope="#c2ad82"),
        height=1.76, walker=False),
    "fort_charms_grove": dict(  # Audronė, about 40: dark braids, a rue wreath, a white linen dress (Rasa's model)
        macros=dict(gender=0.0, age=0.62, muscle=0.44, weight=0.44, cupsize=0.5, firmness=0.45,
                    targets={"head/head-rectangular": 0.3, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#dcaa88", eye="#5a6a4a", hair="#4a3424", hair_style="braids", hair_asset="elvs_braid_bun", beard=None, brow=0.95,
                  cloth=LINEN, trim="#8a2a20", bg="#4c5a4e", female=True, headgear="wreath", wreath="#4c6a34"),
        height=1.68, walker=False),
    "gedmantas": dict(  # a guide, about 37: weathered, sandy hair and beard, a moss green tunic
        macros=dict(gender=1.0, age=0.6, muscle=0.68, weight=0.4,
                    targets={"head/head-rectangular": 0.4, "chin/chin-prominent-incr": 0.3}),
        face=dict(skin="#c48e68", eye="#5a7a8a", hair="#a8814e", hair_style="short", hair_asset="culturalibre_hair_02", beard_asset=["wdg_scruffy_beard", "rehmanpolanski_moustache_viking"], beard="full", brow=1.15,
                  cloth=MOSS, trim="#5a4a2a", bg="#7a7660", female=False),
        height=1.79, walker=False),
    "adelheid": dict(  # a travelling healer, about 38: a grey-blue veil, a brown wool dress
        macros=dict(people="germanic", gender=0.0, age=0.6, muscle=0.5, weight=0.48, cupsize=0.5, firmness=0.45,
                    targets={"head/head-square": 0.3, "chin/chin-prominent-incr": 0.2}),
        face=dict(skin="#dca686", eye="#4a5a6a", hair="#6a4a30", hair_style="hidden", beard=None, brow=1.0,
                  cloth=BROWN_WOOL, trim=LINEN, bg="#66605a", female=True, headgear="veil", veil="#8c9aa4"),
        height=1.69, walker=False),
    "fort_guard": dict(  # a guard of the fort, about 27: brown hair, a short beard (Vykintas' model)
        macros=dict(gender=1.0, age=0.52, muscle=0.74, weight=0.48,
                    targets={"head/head-oval": 0.3, "chin/chin-width-incr": 0.3}),
        face=dict(skin="#d6a27e", eye="#4a6a5a", hair="#6e4c30", hair_style="short", hair_asset="short04", beard="stubble", brow=1.15,
                  cloth=UNDYED, trim=MOSS, bg="#5e6a5c", female=False),
        height=1.8, walker=False, guard="fur"),
    # ---- a father and two sons by the lake (plan family-easter-egg): each face its own, so each walker its own model
    "gediminas": dict(  # the father: broad, heavy, a round full face, short dark brown hair, a goatee and stubble
        macros=dict(race=BALTIC_RACE, gender=1, age=0.6, muscle=0.66, weight=0.8,
                    targets={"head/head-fat-incr": 0.42, "head/head-oval": 0.08, "head/head-rectangular": 0.11,
                             "head/head-scale-depth-incr": 0.06, "head/head-scale-horiz-incr": 0.85,
                             "head/head-scale-vert-decr": 0.78, "head/head-square": 0.18, "head/head-triangular": 0.14,
                             "forehead/forehead-nubian-incr": 0.06, "forehead/forehead-scale-vert-incr": 0.7,
                             "forehead/forehead-trans-forward": 0.27, "eyebrows/eyebrows-angle-up": 0.75,
                             "eyebrows/eyebrows-trans-down": 0.35, "eyes/l-eye-corner1-up": 0.26,
                             "eyes/r-eye-corner1-up": 0.26, "eyes/l-eye-corner2-down": 0.2, "eyes/r-eye-corner2-down":
                             0.2, "eyes/l-eye-scale-incr": 0.15, "eyes/r-eye-scale-incr": 0.15, "eyes/l-eye-trans-in":
                             0.35, "eyes/r-eye-trans-in": 0.35, "nose/nose-base-up": 0.24, "nose/nose-flaring-incr":
                             0.09, "nose/nose-nostrils-width-incr": 0.23, "nose/nose-point-up": 0.83,
                             "nose/nose-width3-incr": 0.22, "mouth/mouth-angles-up": 0.15,
                             "mouth/mouth-lowerlip-height-decr": 0.06, "mouth/mouth-lowerlip-middle-down": 0.05,
                             "mouth/mouth-upperlip-middle-up": 0.36, "ears/l-ear-flap-decr": 0.14,
                             "ears/r-ear-flap-decr": 0.14, "ears/l-ear-lobe-incr": 0.25, "ears/r-ear-lobe-incr": 0.25,
                             "ears/l-ear-rot-forward": 0.2, "ears/r-ear-rot-forward": 0.2, "ears/l-ear-scale-incr": 0.14,
                             "ears/r-ear-scale-incr": 0.14, "ears/l-ear-scale-vert-incr": 0.86,
                             "ears/r-ear-scale-vert-incr": 0.86, "ears/l-ear-trans-up": 0.32, "ears/r-ear-trans-up":
                             0.32, "chin/chin-bones-decr": 0.11, "chin/chin-height-incr": 0.4, "chin/chin-jaw-drop-decr":
                             0.06, "chin/chin-prognathism-decr": 0.05, "cheek/l-cheek-bones-decr": 0.39,
                             "cheek/r-cheek-bones-decr": 0.39, "cheek/l-cheek-trans-up": 0.08, "cheek/r-cheek-trans-up":
                             0.08, "cheek/l-cheek-volume-incr": 0.3, "cheek/r-cheek-volume-incr": 0.3,
                             "neck/neck-double-incr": 0.9, "neck/neck-scale-horiz-incr": 0.6, "ears/l-ear-wing-incr":
                             0.15, "ears/r-ear-wing-incr": 0.15, "nose/nose-scale-vert-decr": 0.6,
                             "mouth/mouth-scale-horiz-decr": 0.5, "mouth/mouth-trans-up": 0.2,
                             "mouth/mouth-upperlip-volume-incr": 0.3, "mouth/mouth-lowerlip-volume-incr": 0.3,
                             "eyes/l-eye-height2-incr": 0.15, "eyes/r-eye-height2-incr": 0.15}),
        face=dict(skin="#c9977a", eye="#54503a", hair="#6a5642", brow_hair="#9a7e5e", lip=(0.86, 0.5, 0.46), hair_style="cropped", beard=None, brow=1.0, pupil=True, skin_asset="young_caucasian_male", philtrum=0.3, folds=0.05,
                  strands=dict(line=[(-180, -0.065), (-135, -0.055), (-116, -0.03), (-98, 0.014), (-88, -0.008), (-78, 0), (-62, 0.036),
                                   (-48, 0.058), (-34, 0.068), (-8, 0.072), (6, 0.08), (24, 0.092), (40, 0.09), (52, 0.064), (64,
                                   0.036), (78, 0), (88, -0.008), (98, 0.014), (116, -0.03), (135, -0.055), (180, -0.065)],
                               top=0.022, side=0.01, sweep=-0.4, lift=0.45, goatee=0.7, jaw=0.03, beard="#584434", clump=0.45, tufts=1400, count=30000, beard_count=60000, thin=0.4),
                  cloth=LINEN, trim=RED_TRIM, bg="#5e6e6a", scene=dict(name="scenes/lake", at=(0.5, 0.52), size=0.85, light=0.42), female=False),
        pose=dict(yaw=-12, gaze=1), soft=True, room=1.1, height=1.8, walker=True, model="father_1",
        baked=dict(skin="#e0aa88", hair="#8c7258")),
    "laurynas": dict(  # the elder son: tall, slim, a long face, ears that stand out, short dark brown hair, a broken fringe
        macros=dict(race=BALTIC_RACE, gender=1, age=0.36, muscle=0.5, weight=0.4,
                    targets={"head/head-back-scale-depth-decr": 0.05, "head/head-diamond": 0.1, "head/head-fat-decr":
                             0.05, "head/head-scale-depth-decr": 0.04, "head/head-scale-horiz-decr": 0.14,
                             "forehead/forehead-nubian-decr": 0.04, "forehead/forehead-scale-vert-incr": 0.27,
                             "eyes/l-eye-bag-height-decr": 0.49, "eyes/r-eye-bag-height-decr": 0.49,
                             "eyes/l-eye-corner2-down": 0.2, "eyes/r-eye-corner2-down": 0.2, "eyes/l-eye-height2-decr":
                             0.75, "eyes/r-eye-height2-decr": 0.75, "eyes/l-eye-height3-decr": 0.15,
                             "eyes/r-eye-height3-decr": 0.15, "eyes/l-eye-scale-incr": 0.55, "eyes/r-eye-scale-incr":
                             0.55, "eyes/l-eye-trans-up": 0.12, "eyes/r-eye-trans-up": 0.12, "nose/nose-base-down": 0.3,
                             "nose/nose-nostrils-width-incr": 0.14, "nose/nose-point-up": 0.33,
                             "nose/nose-scale-depth-incr": 0.16, "nose/nose-scale-vert-decr": 0.45,
                             "nose/nose-volume-decr": 0.1, "mouth/mouth-angles-up": 0.7, "mouth/mouth-cupidsbow-incr":
                             0.5, "mouth/mouth-lowerlip-height-decr": 0.13, "mouth/mouth-lowerlip-volume-decr": 0.05,
                             "mouth/mouth-scale-horiz-incr": 0.95, "mouth/mouth-upperlip-height-decr": 0.5,
                             "mouth/mouth-upperlip-middle-down": 0.54, "mouth/mouth-upperlip-volume-incr": 0.12,
                             "ears/l-ear-lobe-decr": 0.11, "ears/r-ear-lobe-decr": 0.11, "ears/l-ear-scale-incr": 0.25,
                             "ears/r-ear-scale-incr": 0.25, "ears/l-ear-trans-up": 0.11, "ears/r-ear-trans-up": 0.11,
                             "chin/chin-width-incr": 0.25, "cheek/l-cheek-bones-incr": 0.35, "cheek/r-cheek-bones-incr":
                             0.35, "cheek/l-cheek-inner-incr": 0.06, "cheek/r-cheek-inner-incr": 0.06,
                             "eyebrows/eyebrows-trans-down": 0.35, "ears/l-ear-wing-incr": 1, "ears/r-ear-wing-incr": 1,
                             "nose/nose-scale-horiz-decr": 0.2, "mouth/mouth-trans-up": 0.2,
                             "eyebrows/eyebrows-angle-down": 0.1, "eyes/l-eye-trans-in": 0.2, "eyes/r-eye-trans-in": 0.2,
                             "chin/chin-prominent-incr": 0.25, "head/head-scale-vert-decr": 0.2,
                             "neck/neck-scale-horiz-incr": 0.35}),
        face=dict(skin="#c99672", eye="#4a2c18", hair="#5a4738", brow_hair="#54412f", lip=(0.86, 0.5, 0.46), hair_style="cropped", beard=None, brow=1.0, pupil=True, skin_asset="young_caucasian_male", philtrum=0.55, folds=0,
                  strands=dict(line=[(-180, -0.07), (-135, -0.055), (-116, -0.03), (-98, 0.014), (-88, -0.01), (-78, -0.002), (-64,
                                   0.034), (-50, 0.056), (-34, 0.066), (-16, 0.064), (0, 0.068), (18, 0.073), (34, 0.073), (50, 0.06),
                                   (64, 0.036), (78, -0.002), (88, -0.01), (98, 0.014), (116, -0.03), (135, -0.055), (180, -0.07)],
                               top=0.03, side=0.009, sweep=-0.3, lift=0.5, clump=0.6, tufts=1600, count=32000),
                  cloth=LINEN, trim=RED_TRIM, bg="#66788a", scene=dict(name="scenes/lake", at=(0.3, 0.52), size=0.85, light=0.42), female=False),
        pose=dict(yaw=-10, tilt=6, gaze=1), soft=True, room=1.1, height=1.86, walker=True, model="youth_1",
        baked=dict(skin="#e0a982", hair="#765d49")),
    "arnas": dict(  # the younger son: a round face with soft cheeks, dark blond hair, the fringe to one side
        macros=dict(race=BALTIC_RACE, gender=1, age=0.23, muscle=0.5, weight=0.5,
                    targets={"chin/chin-width-incr": 0.72, "nose/nose-scale-depth-decr": 0.8, "mouth/mouth-angles-up":
                             0.17, "nose/nose-point-width-incr": 0.6, "eyes/l-eye-trans-down": 0.8,
                             "nose/nose-nostrils-angle-up": 0.14, "ears/l-ear-wing-incr": 0.7,
                             "expression/units/caucasian/eye-left-slit": 0.42, "eyes/r-eye-corner1-down": 0.15,
                             "mouth/mouth-lowerlip-height-incr": 0.1, "head/head-fat-incr": 0.12,
                             "expression/units/caucasian/eyebrows-right-down": 0.35, "eyebrows/eyebrows-angle-down":
                             0.18, "neck/neck-scale-vert-decr": 0.7, "mouth/mouth-scale-vert-decr": 0.33,
                             "eyes/l-eye-corner1-down": 0.15, "cheek/r-cheek-bones-incr": 0.32,
                             "cheek/r-cheek-volume-incr": 0.25, "eyes/l-eye-height3-decr": 0.1,
                             "head/head-scale-horiz-decr": 0.07, "eyes/l-eye-height3-incr": 0.04, "ears/r-ear-wing-incr":
                             0.7, "eyes/r-eye-height3-decr": 0.1, "nose/nose-trans-down": 0.45, "nose/nose-width3-incr":
                             0.08, "cheek/l-cheek-volume-incr": 0.25, "expression/units/caucasian/eyebrows-left-down":
                             0.35, "cheek/r-cheek-trans-down": 0.32, "mouth/mouth-lowerlip-width-incr": 0.11,
                             "nose/nose-point-down": 0.12, "eyes/l-eye-height1-decr": 0.03,
                             "mouth/mouth-upperlip-width-incr": 0.49, "nose/nose-base-down": 0.11,
                             "mouth/mouth-upperlip-middle-down": 0.03, "nose/nose-volume-incr": 0.1,
                             "nose/nose-point-up": 0.42, "nose/nose-scale-vert-decr": 0.5, "eyes/r-eye-trans-down": 0.8,
                             "eyebrows/eyebrows-trans-down": 0.23, "eyes/r-eye-height1-decr": 0.03,
                             "mouth/mouth-lowerlip-volume-incr": 0.15, "expression/units/caucasian/mouth-corner-puller":
                             0.35, "mouth/mouth-upperlip-height-decr": 0.13, "cheek/l-cheek-trans-down": 0.32,
                             "eyebrows/eyebrows-trans-up": 0.14, "nose/nose-base-up": 0.12, "eyes/r-eye-height3-incr":
                             0.04, "mouth/mouth-scale-horiz-incr": 0.35, "expression/units/caucasian/eye-right-slit":
                             0.42, "mouth/mouth-cupidsbow-incr": 0.5, "nose/nose-scale-vert-incr": 0.16,
                             "neck/neck-scale-horiz-decr": 0.3, "chin/chin-bones-decr": 0.12, "eyes/r-eye-corner2-down":
                             0.06, "chin/chin-height-decr": 0.3, "chin/chin-width-decr": 0.47, "eyes/l-eye-scale-decr":
                             0.08, "nose/nose-scale-horiz-incr": 0.15, "head/head-scale-vert-incr": 0.12,
                             "cheek/l-cheek-bones-incr": 0.32, "mouth/mouth-trans-up": 0.36,
                             "mouth/mouth-lowerlip-middle-down": 0.07, "eyes/l-eye-corner2-down": 0.06,
                             "eyes/r-eye-scale-decr": 0.08, "nose/nose-nostrils-width-incr": 0.12}),
        face=dict(skin="#cb9a78", eye="#625c50", hair="#9c8764", brow_hair="#9a8361", lip=(0.86, 0.45, 0.44), hair_style="cropped", beard=None, brow=0.7, pupil=True, skin_asset="young_caucasian_female", philtrum=0.5, folds=0, lashes=False, skin_mix=0.5, iris=0.9, glint=0.8, dabs=1, part=4, lip_tint=0.3, blush=0.35,
                  strands=dict(line=[(-180, -0.07), (-135, -0.055), (-116, -0.03), (-98, 0.014), (-88, -0.01), (-78, -0.004), (-64,
                                   0.018), (-50, 0.038), (-30, 0.05), (0, 0.058), (30, 0.05), (50, 0.038), (64, 0.018), (78, -0.004),
                                   (88, -0.01), (98, 0.014), (116, -0.03), (135, -0.055), (180, -0.07)],
                               top=0.042, side=0.014, sweep=0.1, lift=0.28, clump=0.4, tufts=1100, count=50000, wild=0.4, thin=0.3),
                  cloth=LINEN, trim=RED_TRIM, bg="#7a8a66", scene=dict(name="scenes/lake", at=(0.72, 0.52), size=0.85, light=0.42), female=False),
        pose=dict(yaw=3, gaze=1), soft=True, room=1.12, height=1.52, walker=True, model="boy_2", unarmed=True,
        baked=dict(skin="#ecb894", hair="#f4c684")),
}

WALKERS = [k for k, v in ROSTER.items() if v["walker"]]
