# Villagers' and guards' hands with fingers, a knife in an attacking villager's

Status: solved 2027-01-02 (play-tested by the user). Was: implemented 2027-01-02, waiting for the user's play-test. Was: draft 2027-01-02, size M, needs nothing first.

## Idea

The user, 2027-01-02: the face and the beard are high-poly, the hands very low-poly, "like a claw instead of a hand".
Attacking villagers strike as if they held something, with an empty hand: perhaps give them knives.

## Why it is so

All in `tools/blender/models/villager.py`:

* `decimate` takes the whole body to `TARGET_VERTS` (2400) and only the group `face_detail` is spared. Measured in the
  `.glb`s (distinct positions weighted mostly to the wrist): 9 to 14 vertices and 9 to 23 triangles a hand
  (farmer_1, woman_basket_1, boy_1, leitis_1); baltic_guard_1's right hand 5. The hair cards come on top, undecimated:
  farmer_1 has 9815 vertices in the file.
* `att_pose` is an overhead blow made for an axe; a villager without `guard` plays it with nothing in the hand.
* The fingers are folded into the wrist at the walk's frame 0 (`gltf_export.fold_bones`), so every clip has the walk's
  half-open hand (`curl` 0.45): a guard's hand does not close on the axe either, whatever curl `aim_arm` sets.

## Plan

* **Budget** (the user, 2027-01-02): a soft target of about 12,000 triangles a person, the whole model; a warning above
  50,000, then ask the user; no hard limit ([modeling.md](../../modeling.md#format-and-engine-conventions)). It replaces
  `TARGET_VERTS` (2400 vertices, an early guess that the hair cards never counted towards).
* **Even detail, the main rule** (the user; [modeling.md](../../modeling.md#format-and-engine-conventions)): hands, face, body,
  clothes and shoes in the same ballpark; the hair at most about 3 times the rest of the body.
* **Only more polygons, never fewer** (the user): no model is thinned, hair included; the balance comes from a finer body.
  Today (triangles in the `.glb`, the body without hair about 4,500): 4,400 to 5,600 in all with little hair
  (woman_basket_1, order_guard_1, boy_1): up to about 12,000. With more hair the body is at least a third of it:
  young_woman_1 (25,800 in all, hair about 21,000) a body of about 7,000 or more, girl_1 (45,700, hair about 41,000)
  about 14,000. Count each model's hair and body apart first: these are estimates.
* **Warning**: `villager.py --export` prints the triangles of the whole model, and a WARNING above 50,000. girl_1 will
  likely pass it (about 55,000): then ask the user, do not thin it.
* **Hands.** Spare the hands in the decimation, in a way that takes nothing from the face and the body: split them off
  before it and give them a budget of their own, or a group beside `face_detail` and the higher budget. Goal: five
  fingers that read as fingers at talking distance; try about 250 vertices a hand first. No gap at the wrist or the
  sleeve. More of the texture for them too, as `HEAD_UV` does for the head, if the bake looks smeared.
* **Grip.** Keep the right hand's finger bones as joints, so it is relaxed in walk and idle and closed in `att`.
  `KEEP_BONES` is 36, `MAX_JOINTS` 64, and the kept set must be ancestor-closed (the metacarpals too): about 56 with the
  prop's bone. Both whole hands do not fit. The left hand stays folded, but closed for who always holds something
  in it (the fur guards' bow, the shield bearers).
* **Knife.** Grown villagers, men and women, carry a small knife in a sheath at the belt and have it in the right hand
  in `att`: the guards' axe does this already (`AXE_BONE`, `with_axe`, `to_rest`), so no engine change. The model:
  `daggers.py`'s kitchen knife. In the dress or robe it hangs outside the cloth. woman_basket_1 keeps the basket on
  the left arm.
* **Strike.** A knife clip instead of the axe's blow: a short thrust or a low slash from the elbow, a step into it. Keep
  ATT_FRAMES and the moment of the hit. The guards keep the axe and spear clips.
* **No knife** (the agent's proposal): children (boy_1, boy_2, girl_1), who shove or hit with the fists; the monks,
  the priest, the vaidila and the vaidilutė, who strike with the fist. vaidila_1 has the bowl on `AXE_BONE`. They need
  an unarmed clip of the same length: a closed fist, a punch or a shove, not the overhead blow.
* **Export** every walker again with its texture (the UVs change): `villager.py -- --all --export`, a long run, so through
  `tools/job.sh`. First one man, one woman, one child and one guard of each kind, looked at, then the rest.
* Not here: damage and stats (monsters.tsv `villager` stays 1d4), the knife as loot. `outlaws.py`, `nykstukai.py` and
  `bog_dead.py` import `villager.py`: their models must still build; look at their hands and, if as bad, leave a draft.
* Docs: the docstring of `villager.py`, the `villager.py` row in docs/modeling.md.

## Check

* `bin/model-viewer ... --clip idle|att --shot` close on the hands, before and after, for the models above.
* Vertices per hand, and triangles per model with hair and body apart, counted again from the `.glb`; file sizes and the frame time in Ritterburg (many walkers) against
  `tools/baseline.sh`.

## As built (2027-01-02)

* One common collapse was the real fault: with more triangles the head took 6300 and the trunk, arms and legs had 590
  together. `villager.py` now collapses part by part (`PART_TRIS`: both hands 1400, head 4300, gear 1800, clothes 5000), all
  more under much hair (`HAIR_SHARE`). A person has 10,500 to 20,300 triangles, 32,000 with long hair.
* girl_1 has 54,000 (41,000 of hair): over the 50,000 of the warning; the user is asked, nothing thinned.
* The right hand's 19 bones are joints (56 in all, of 64); the left hand keeps the walk's curl, the fur guards' closed on
  the bow. The fist holds the haft in its middle, not at the fingertips; the bow is held by the stave, not the string.
* `att`: `stab_pose` with the knife, `punch_pose` for `unarmed` (children, monks, priest, vaidila, vaidilutė), guards as before.
* Seen close up now and fixed with it: thighs through the tunic's hem, gaps in the guards' belts, the axe's picture baked
  onto the leg. `villager.py` could not build a fur guard any more (`pd.built_weapon`, gone since staff-types).
* The message line said "Rimvydas bites Rūta": a person hits again (`MonsterRow::verb`, never reached since
  animals-fight-back).
* The bandits, the nykštukai and the bog's dead have 440 or more triangles a hand already: no draft.
* Ritterburg's benchmark: 3.92 to 4.27 million triangles a frame (+9 %), the same draws; the models 32 to 53 MB. In software
  10 % slower; the user's GPU decides.
* Left: the vest's fur baked on the sleeve below the guard's armpit, seen with the arm raised (it was so before).

## Play-test

* `tests/play/villager-hands.txt`: the farmer before you, a guard behind: hands with fingers, no gap at the wrist, the knife
  in its sheath at the farmer's right hip.
* Attack the farmer: the knife is in the closed hand, they stab with it, and the line says "hits". The guard draws the
  bow, and close by the axe.
* Attack the boy further up the street: a punch with the bare fist.
* `tests/play/villager-hands.ritterburg.txt`: a monk walks by the church with empty hands; a man-at-arms' fist closes
  round the spear.
* No slower than before with many people in sight?
