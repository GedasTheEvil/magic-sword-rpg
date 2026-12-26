# Wolves hunt deer, where the party can see it

Status: solved 2026-12-26 (play-tested by the user). Was: implemented 2026-12-26, waiting for the user's play-test. Was: draft 2026-12-26, size M, prio low, needs [forest-wildlife](forest-wildlife.feature.md), [monsters-fight-monsters](monsters-fight-monsters.feature.md) first.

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
* A deer killed by wolves gives the party no experience, even one the party hurt before (the last hit decides), and costs no reputation, a sacred grove included.

The agent's choices, open to change: the numbers; most hunts fail. A deer (speed 6) outruns a wolf (4.5), so only one
caught close or cornered dies; tune to about one hunt in four. After a hunt the pack rests a few minutes. Prey: `deer`
only, not the stag, not farm animals (a village would lose its cows).

## Plan

* The fight itself (a monster as target, blows, flight, no experience, turn mode, cost) comes from
  [monsters-fight-monsters](monsters-fight-monsters.feature.md): `enemies` on the wolf rows is `deer`.
* New here, in `src/world/monsters.*`: a hunt is an enmity with conditions: it starts and lasts only in the party's
  sight, ends after its time, and the pack rests. A flag or a column (`hunts` beside `enemies`): the implementer's choice.
* Saves: a hunt is not saved; loaded, both are calm. A killed deer is a dead monster like any other.
* Map: one herd near a wolf pack in Pagirys and one in Kernavė, just outside the wolves' `sight` at rest, so that wandering
  brings them together. [forest-wildlife](forest-wildlife.feature.md) keeps its herds away from wolves.
* Unit tests: no hunt without the party's sight, none past the wolf's; it ends when the party looks on no more; the party
  within 8 m or a hit takes over; no experience, no reputation; the pack rests. A scenario with a hunt from start to end.
* Docs: design.md (the wolves, Animals), glossary.md.

## Play-test

* `bin/game --play tests/play/wolves-hunt-deer.txt`: a rise in Pagirys, a herd below, a pack coming. Stand and watch: the
  wolves run at the deer, the herd flees; now and then one is caught.
* Walk away behind the hill and come back: no new dead deer.
* Shoot a wolf in the hunt, or walk close: they leave the deer and come for you.
