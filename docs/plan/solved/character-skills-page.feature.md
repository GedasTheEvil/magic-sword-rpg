# Character screen: the Skills page

Status: solved 2026-12-13 (play-tested by the user). Was: implemented 2026-12-13, waiting for the user's play-test. Was: draft 2026-12-12, size M, needs [right-click-info](right-click-info.feature.md) first.

## Idea

The Skills button under the character screen's grid (plan inventory-screen's rework, user 2026-12-12), MM6's look
([reference](../references/mm6-skill-screen.png)): the page in place of the grid, the paper doll panel stays.

## Decisions (refine with the user, 2026-12-13)

* **Armour skills by weight**: light, medium, heavy, shield (not MM's leather, chain, plate). The item's name carries
  the material: light is gambeson, padded linen, fur, leather; medium mail, lamellar, scale; heavy mail with plates,
  coat of plates, the Order's harness. The rename comes with this plan.
* **Layout**: MM6's two columns: Weapons, then Magic on the left; Armour, then Misc on the right.
* **Unlearned skills hidden** (MM's way): only skills with a level above 0 show; a group with none shows its heading
  alone.
* **Spending points**: MM7's rule: raising a skill from level N to N+1 costs N+1 skill points; a skill the points can
  raise now is drawn in a highlight colour.
* **Info on right-click only** (MM6-8; plan right-click-info): no hover tooltip on this page.

## Plan

**The rename** (leather → light, chain → medium, plate → heavy; shield stays):

* `SKILL_NAMES` and the `Skill` enum (`src/world/tables.h`), the armour skill list (`src/world/tables.cpp`),
  skills.tsv's ids and names (Light armour, Medium armour, Heavy armour; each row's ranks carry over), classes.tsv's
  skill lists, armour.tsv's `skill` column and its header comment (`leather_armour` light, both plates heavy), the
  unit tests (`party_test.cpp`, `scenario_script_test.cpp`), scenario and play scripts that name them.
* design.md Party (Skills, armour line) and Items (`skill:` of armour), glossary rows if any name them.

**Rules** (`src/rules/`, unit tests):

* `skillRaiseCost(level)`: level + 1; `canRaiseSkill(c, skill)`: known (level above 0) and enough points;
  `raiseSkill(c, skill)`: spends the points, level + 1. No level cap (MM's ranks cap only what a trainer teaches).
* skills.tsv gets a `text` column: what the skill does, a sentence (written for all 33 skills now; the effects come
  with their plans). The validator requires it.

**The page** (`src/rules/character_screen.*` layout, the shared look `ui_draw`, [ui.md](../../ui.md)):

* The Skills button works and is lit while the page is on; I opens the screen on the page last shown.
* The header: "Skills for Name" left, "Skill points: N" right (N green when above 0), as the Stats page's.
* Two panels side by side in the grid's place; each group a heading with "Level" right-aligned, then its known
  skills in skills.tsv's order: the name, the rank after it in the heading colour (none for normal), the level
  right-aligned.
* A left click on a row raises it (`raiseSkill`) when it can; when not, the message line says why ("Needs 5 skill
  points").
* A right-click on a row: the info box with the skill's text, its rank, the next rank and the level it needs
  (skill_ranks.tsv), and the class's highest rank in it.
* A portrait on the party bar shows that character's page; the paper doll stays.

**Tests**: unit tests for the cost, raise, refusal and the table's text column; a scenario
`tests/scenarios/solved/character-skills-page.txt` (`skill` points, `key I`, a click on Skills, a click on a skill, `expect`
its level, `shot`); docs: design.md UI (the Skills page), glossary rows (skill points cost), Where is X rows.

## Play-test

* `bin/game --play tests/play/character-skills-page.txt`: I, Skills: the selected character's known skills in MM6's
  two columns with levels and ranks; armour reads Light, Medium, Heavy, Shield.
* With points: a highlighted skill raises by one and the points drop by its new level; a skill too dear says so.
* Right-click a skill: its info; another portrait shows theirs.
