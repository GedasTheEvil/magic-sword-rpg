# Work queue, 2026-12-23 to 2026-12-25

The user is away for two days and asked (2026-12-23) for all of this. Whoever continues the work reads this file first and
ticks off what is done. At most five lanes at a time. Delete the file when the queue is empty and reported.

## The user's order

"Finish all the drafts you can", by priority, in batches of five; then an architecture check (what causes friction in the
code and needs refactoring for future work); then the towns (what is a placeholder or incomplete: drafts); then the game's
mechanics (is every skill implemented and useful: drafts, after Might and Magic 6 or 7, a web search is allowed).

## Steps

1. [ ] Running: order-commander, promotion-quests, pirtis, fire-proving-grounds, animal-models (wolf, cow, two dogs, donkey).
2. [ ] Batch 1: dukes-errand, order-shops, slavic-shops, banya, hirelings.
3. [ ] Batch 2: errand-gifts, wolves (if the new wolf is good), grove-temple, alchemy-master, hud-icons-rendered.
4. [ ] Batch 3: monk-walker, orthodox-priest-walker, vaidila-walker, mail-armour-item, light-path-resistances.
5. [ ] Architecture check of the whole code, with dungeon-crawl-cleanup. Drafts of kind tooling; then implement those that
   change no behaviour and are covered by tests, the worst friction first. No rewrite of a whole system without the user.
6. [ ] Towns: Pagirys, Kernavė, Medvėgalis, Ritterburg, Belozersk, walked and seen from above. Drafts for what is missing.
   * The user's example: Kernavė's fence is a half circle that ends for no reason. A town wall closes or ends at something
     (water, a slope, a gate), and what it should enclose is there.
   * Horses and donkeys (Horse.blend, Donkey.blend in `docs/plan/references/animals/`, main folder only) for the coaches,
     stables and carts.
   * Known: Ritterburg's stable, barn and granary are Baltic log models and its houses share one shape; the terem's
     small black triangles; Dobrava's headscarf looks like a helmet (all portraits with that scarf).
7. [ ] Mechanics: every skill, at every rank: is it in the game, does it do something, can it be learned and used? Drafts
   for the gaps, rules after Might and Magic 6 or 7, never their names, text or art. This also proposes the content of the
   unrefined drafts (magic-expert, magic-master, monster-spells, monster-conditions, traps-secret-doors).
8. [ ] Implement the drafts of steps 6 and 7 that need no decision of the user, in batches of five.
9. [ ] Low priority, if time is left: windmill-sails, night-lights, morning-mist, draw-distance, shadow-distance, far-lod,
   nature-ambience and animal-sounds.

## Waits for the user

* On hold or with open questions: magic-*, monster-spells, monster-conditions, monster-time-of-day, traps-secret-doors,
  path-choice, path-hostility, fort-church, fort-temple, sorcerer-proofs, sacred-forest-hunt, alchemy-grey,
  alchemy-grandmaster. Write a proposal into the draft, do not implement.
* map-music: which tracks, and leave to download them. No download of any media without the user's leave.
* Every verdict, so no release: the version stays 0.54.0-dev.

## Rules while the user is away

* A design question that comes up: the smallest choice that can be undone, noted in the plan; if there is none, skip the
  plan and note why.
* `main` is pushed after every batch at least, with the normal checks. A lane that fails twice for the same reason is parked
  with a note; the others go on.
* After each batch: FPS of the towns on the idle machine (Kernavė's street, Belozersk's yard and south street).
* At the end: one play-test list, the most important first, with the choices taken and the flaws left.
