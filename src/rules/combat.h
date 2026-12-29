#ifndef COMBAT_H
#define COMBAT_H

#include "character.h"
#include "party_names.h"
#include "../core/rng.h"
#include "../world/tables_fwd.h"
#include "../world/tsv.h"
#include "../world/rule_names.h"
#include <array>
#include <vector>

// The party's and the monsters' fight (plan monster-combat, design.md Combat), GL-free: MM7's hit chance, the damage
// rolls, recovery, a kill's experience, who a monster bites, the whole party down. Each a
// pure function of the tables, the character or the row and the random stream; tests/unit/combat_test.cpp checks
// them. The monsters' movement is src/world/monsters.h; main.cpp joins the two.

namespace CombatTuning {
constexpr float MIN_HIT = 0.05f; // MM7's clamp of the hit chance
constexpr float MAX_HIT = 0.95f;
constexpr float UNARMED_RECOVERY = 1.6f; // seconds after a blow with the fist
constexpr float SPEED_POINT = 0.02f; // each point of the speed bonus takes this share off a recovery...
constexpr float MIN_RECOVERY = 0.3f; // ...down to this share of it
constexpr float MELEE_REACH = 2.f; // metres from the party to a monster's edge a character's blow reaches
constexpr float SHOT_RANGE = 30.f; // metres a shot flies
// A monster's recovery from its speed (metres a second): MONSTER_PACE / speed seconds, within these.
constexpr float MONSTER_PACE = 6.f;
constexpr float MONSTER_RECOVERY_MIN = 1.f;
constexpr float MONSTER_RECOVERY_MAX = 3.f;
} // namespace CombatTuning

// The chance an attack lands (MM7's): (5 + 2 attack) / (5 + 2 attack + armour class), within MIN_HIT and MAX_HIT.
[[nodiscard]] float hitChance(int attack, int armourClass);
[[nodiscard]] bool rollHit(int attack, int armourClass, Rng& rng);
// The dice rolled: count times 1 to sides, plus the bonus.
[[nodiscard]] int rollDice(const Dice& dice, Rng& rng);
// A hit that landed breaks one of `c`'s worn items at `chance` percent (plan repair-skill, MM's; a monster's
// `break`): picked at random among the unbroken ones (weapons, armour, rings and amulets). The doll position broken;
// -1 for none (no roll at 0, nothing unbroken worn, a hardened one that stayed whole: HARDENED_SAVES).
int breakWorn(Character& c, int chance, Rng& rng);

// What a character does with its action (design.md Combat, Attacking): a blow in reach, else a shot with its ranged
// weapon within SHOT_RANGE, else nothing.
enum class Blow : std::uint8_t { None, Melee, Shot };
// `distance`: metres from the party to the monster's edge; a blow reaches MELEE_REACH, or as far as the monster's bite
// (`reach`): what bites the party can be hit back. An afraid one strikes no blow, near or far it shoots (plan
// party-conditions).
[[nodiscard]] Blow chooseBlow(const Tables& tables, const Character& c, float distance, float reach);
// What a character deals of `amount` damage (plan weak-half-damage): weak, half rounded down, at least 1 of what was
// at least 1; else as it is. Every damage the party deals goes through it once, before the monster's resistance: the
// blow and shot and enchantment rolls here, the damage spells in fight_spells.cpp.
[[nodiscard]] int dealtDamage(const Character& c, int amount);
// The blow's attack bonus (the Stats page's: meleeAttack, rangedAttack) and its damage: the weapon's dice (melee: the
// fist's 1d3 without one, an off-hand weapon's dice too, plus the might bonus), at least 1.
[[nodiscard]] int blowAttack(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow);
[[nodiscard]] int
rollBlowDamage(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow, Rng& rng);
// The armour class the blow meets: the target's `armour` less what the weapon skill's rank pierces (piercedArmour,
// weapon_ranks.h).
[[nodiscard]] int
blowArmour(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow, int armour);
// One typed part of a hit beside its physical damage (plan enchant-weapon-damage).
struct DamagePart {
	DamageType type = DamageType::Physical;
	int amount = 0;
	bool drain = false; // a wasting oil's (plan alchemy-elements): no damage now, `amount` a tick after the hit
};
// The blow's weapons' damage enchantments (design.md Items, "Long sword of Fire"), each one's dice rolled, of its type
// (damage_fire fire, damage_water water ...): a blow the main and off hand weapons', a shot the bow's. An unidentified
// weapon adds none (its magic is off). A coated weapon's oil (plan weapon-oils) is a part
// of its own, after them: Coat::damage, no dice.
[[nodiscard]] std::vector<DamagePart>
rollEnchantmentDamage(const Tables& tables, const Character& c, Blow blow, Rng& rng);
// Seconds the character waits after the blow (MM's): its weapon's recovery (the fist's UNARMED_RECOVERY) less
// SPEED_POINT of it a speed bonus point (Armsmaster's for a melee weapon and the weapon skill's rank's too), at least
// MIN_RECOVERY of it. Two weapons: the slower one's.
[[nodiscard]] float
recoverySeconds(const Tables& tables, const PartyTables& partyTables, const Character& c, Blow blow);
// The damage a monster takes of a hit (plan monster-resistances): its resistance to the type is the share it ignores,
// always (no roll): damage x (100 - percent) / 100, rounded down, at least 0. 100 % (IMMUNE) takes none. Below 0 a
// weakness (plan bog-dead): that much more, -50 half more.
[[nodiscard]] int resistedDamage(int damage, int percent);
[[nodiscard]] int resistedDamage(const MonsterRow& row, DamageType type, int damage);
[[nodiscard]] bool immune(const MonsterRow& row, DamageType type);
// A monster's recovery between its bites, from its speed.
[[nodiscard]] float monsterRecovery(const MonsterRow& row);

// Able to act in a fight: not unconscious, dead, stoned or paralysed (they get no experience).
[[nodiscard]] bool ableToFight(const PartyTables& tables, const Character& c);
// The monster's whole xp to each one able to fight, never divided (plan kill-experience-minimum); what each got.
std::array<int, PARTY_SIZE> giveKillExperience(const PartyTables& tables, Party& party, int xp);
// Who a monster bites: a random one of those able to fight; -1 when none is.
[[nodiscard]] int pickVictim(const PartyTables& tables, const Party& party, Rng& rng);
// The whole party down: no one able to fight.
[[nodiscard]] bool partyDown(const PartyTables& tables, const Party& party);
// The party wakes at the village (design.md Combat, Death): each one with 1 health, the dead too, no longer
// unconscious or dead; half the gold lost (rounded up).
void wakeParty(Party& party);

#endif
