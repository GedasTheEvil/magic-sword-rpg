# Wolves hunt deer, where the party can see it

Status: draft 2026-12-26, size M, prio low, needs [forest-wildlife](forest-wildlife.feature.draft.opus.md) first.

## Idea

The user, 2026-12-26: wolves hunt deer, "just a small flavor, to make it more alive". The wolf must be in range to see and
attack the deer, and it must not happen outside the party's vision.

## Rule

* A hunt starts only when a calm wolf sees a deer (its `sight`, no hill or wall between) **and** the party can see both:
  within 60 m, a clear line from its eye. The way the camera looks does not count, or turning the head would switch it.
* The wolf and its pack near it run at the deer; the deer and its herd flee from the wolf.
* It ends when the wolf catches one, after about 15 s, when the deer is out of its sight, or when the party has not
  seen either for 3 s: then the wolves go home and the deer calms down. So nothing dies unseen.
* The party comes first: a hunting wolf that is hit, or has the party within 8 m, turns on it, as wolves do now.
* A deer killed by wolves gives the party no experience and costs no reputation, a sacred grove included.

The agent's choices, open to change: the numbers; most hunts fail. A deer (speed 6) outruns a wolf (4.5), so only one
caught close or cornered dies; tune to about one hunt in four. After a hunt the pack rests a few minutes. Prey: `deer`
only, not the stag, not farm animals (a village would lose its cows).

## Plan

* `src/world/monsters.*`: today a monster knows one enemy, the party: `think` chases, flees and bites it. Add a hunt
  beside that, not a general monster-against-monster fight: a wolf's quarry (an index) and a deer's hunter to flee from.
  Two new states or a flag on `Chase` / `Flee`: the implementer's choice; turn mode, fear, calm and hold must work with it.
* A bite on the quarry: the wolf's attack clip, dice as in `rules/`, health down through a path that skips `died`'s
  experience and its reputation (`prey_`). The corpse stays as any other.
* Who hunts whom: a column in monsters.tsv (`hunts`, a family: `deer` on the wolf rows).
* Cost: look for quarry only for wolves near the party, a few times a second, not every tick.
* Saves: a hunt is not saved; loaded, both are calm. A killed deer is a dead monster like any other.
* Map: one herd near a wolf pack in Pagirys and one in Kernavė, just outside the wolves' `sight` at rest, so that wandering
  brings them together. [forest-wildlife](forest-wildlife.feature.draft.opus.md) keeps its herds away from wolves.
* Unit tests: no hunt without the party's sight, none past the wolf's; it ends when the party looks on no more; the party
  within 8 m or a hit takes over; no experience, no reputation; the pack rests. A scenario with a hunt from start to end.
* Docs: design.md (the wolves, Animals), glossary.md.

## Play-test

* `bin/game --play tests/play/wolves-hunt-deer.txt`: a rise in Pagirys, a herd below, a pack coming. Stand and watch: the
  wolves run at the deer, the herd flees; now and then one is caught.
* Walk away behind the hill and come back: no new dead deer.
* Shoot a wolf in the hunt, or walk close: they leave the deer and come for you.
