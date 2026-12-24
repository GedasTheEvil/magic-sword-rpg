# Teachers for every rank a class can reach

Status: solved 2026-12-24. Was: implemented 2026-12-24, waiting for the user's play-test. Was: draft 2026-12-24, size M, needs [weapon-armour-ranks](weapon-armour-ranks.feature.md) first.

## Idea

Found by the skill audit ([skills-audit.md](../../skills-audit.md)). Only six rank lessons exist: fire, air, water, body
and alchemy at expert, alchemy at master. Every other skill ends at normal for good: 25 skills, among them earth, spirit
and mind magic. Nobody teaches bow, staff or light armour at all. The knight's plate Reinhold sells for 900 gold needs
heavy armour at expert, which nobody can reach. Needs the ranks first, so that no lesson sells a rank that does nothing.
May be implemented without the user (2026-12-23: "drafts AND the implementation"); who teaches what is open to change.

## Plan

`trains SKILL RANK` and `learn SKILL` lines in `content/talk/<town>/<person>.txt`; no new code. Each new teacher gets one
topic or one more sentence in a topic that fits the trade (two or three sentences, their own voice, nothing promised).
L Laumkiemis, K Kernavė, M Medvėgalis, R Ritterburg, B Belozersk.

New lessons at normal: bow Eitvilas (L), staff Tarvydas (M), light armour Radko (K).

| Skill | Expert | Master |
|---|---|---|
| sword | Kęstas K | Sieghard R |
| dagger | Tautvydas L | Lyubava B (boatmen's knives) |
| axe | Kuzma B | Tverdislav B |
| spear | Gailius M | Sieghard R |
| mace | Gailius M | Hartwig K |
| staff | Tarvydas M | Almantas M |
| bow | Radko K | Tikhon B |
| crossbow | Reinhold R | Reinhold R |
| light armour | Kęstas K | Tikhon B |
| medium armour | Kuzma B | Kęstas K |
| heavy armour | Reinhold R | Reinhold R |
| shield | Kuzma B | Sieghard R |
| earth | Visvaldas M | path |
| spirit | Father Gerold R, Austėja M | path |
| mind | Brother Ludger R | path |
| identify item | Saulius K | Dieter R |
| identify monster | Radko K | Tikhon B |
| repair | Skaistė K | Gailius M |
| merchant | Father Savva B | Brother Ludger R |
| perception | Radko K | Tikhon B |
| disarm traps | Lyubava B | Kunigunde R |
| bodybuilding | Hartwig K | Tverdislav B |
| meditation | Morta K (members) | Almantas M |
| learning | Ambrosius R | Austėja M |
| armsmaster | Hartwig K | Sieghard R |

* Kept, the user's words in design.md: Kernavė's Earth, Spirit and Mind guilds stay at normal; Tautvydas teaches no new
  skill but mace and dagger (his expert lesson is a rank); a trader never teaches merchant; the price is the rank's.
* `shops.tsv`: `hill_guild` gets rank expert (Visvaldas' lesson; the comment on the column holds).
* Master of a magic school waits for the path: plan
  [magic-master-teachers](../magic-master-teachers.feature.draft.opus.md). Grandmaster of any skill is a third tier class's
  alone (skills.tsv), so its teachers wait for [path-choice](../path-choice.feature.draft.opus.md) too.
* A master's lesson asks a second tier class; the tile says so already ("No Fighter is a master in Sword").
* Decided while building: the texts of the misc skills and the schools in `skills.tsv` say what each rank does too, so a
  tile's right-click tells what the gold buys. Perception and disarm traps are taught, though nothing in the world needs
  them before plan [traps-secret-doors](../traps-secret-doors.feature.draft.opus.md).
* No teacher of this list is for hire or a walker: a hired or killed one could not teach. Check it with npcs.tsv.
* design.md Party, Skills: the table; its sentence on trades.

## Unit tests

In `tests/unit/skill_trainers_test.cpp` on the shipped files: for every skill but light and dark, each rank up to master
that some first or second tier class reaches has a teacher (master of a magic school excepted); every skill but light and
dark has a `learn` teacher; no teacher of a rank is in the hire list or walks. The test then guards later skills.

## Play-test

* `tests/play/skill-trainers.txt`: Kernavė, the smithy; Darius with sword at level 4, 5000 gold, letters and tongues.
* Kęstas offers "Expert Sword for 500"; Darius takes it.
* In Ritterburg (`skill-trainers.master.txt`, a Champion with sword at 7, by the castle) Sieghard makes him a master.
