#ifndef MONSTER_ROW_H
#define MONSTER_ROW_H

#include "collision_box.h"
#include "rule_names.h"
#include "tsv.h"
#include "../model/model_info.h"
#include <array>
#include <cstdint>
#include <string>

// A row of monsters.tsv and its enums (plan data-tables; tables.h loads it).

// The clip lists of model_info.h a monster model has, by name.
enum class ClipSet : std::uint8_t {
	Monster,
	SandBurrower,
	Thrower,
	Ambush,
	AmbushHop,
	Coiled,
	Floating,
	Villager,
	Animal,
	Rising
};
constexpr std::array<const char*, 10> CLIP_SET_NAMES = {
	"monster",
	"sand_burrower",
	"thrower",
	"ambush",
	"ambush_hop",
	"coiled",
	"floating",
	"villager",
	"animal",
	"rising"
};
const ClipFiles& clipFiles(ClipSet set);
// The folder under media/models/ and media/textures/ a monster's model and texture are in: "villagers" for the
// villager clip set (plan village-walkers: a villager attacked is a monster), else "monsters".
const char* modelFolder(ClipSet set);

constexpr int TIERS = 3; // MM's families of three: base, stronger, strongest

// How a monster takes the party (plan monster-combat, design.md Combat): `peaceful` never starts a fight (attacking one
// turns its kind that sees it), `territorial` attacks once the party comes within its reach, `hostile` rushes the party
// once it notices it. `timid` (plan village-animals: the farm animals and the birds) never starts one: the party
// within its `shy` metres, or one of its kind struck, makes it flee. Struck itself it fights back with half its health
// or more left and flees below (plan animals-fight-back); it never turns hostile.
enum class Temper : std::uint8_t { Peaceful, Territorial, Hostile, Timid };
constexpr std::array<const char*, 4> TEMPER_NAMES = {"peaceful", "territorial", "hostile", "timid"};
// When it flees: `reckless` never, `wary` below 25 % health, `coward` below 50 %.
enum class Nerve : std::uint8_t { Reckless, Wary, Coward };
constexpr std::array<const char*, 3> NERVE_NAMES = {"reckless", "wary", "coward"};

// A condition a monster's hit gives, by a percent chance (plan party-conditions); Good: none.
struct Inflicts {
	Condition condition = Condition::Good;
	int percent = 0;
};

// An animal's voice (plan animal-sounds, animal_voices.h): rows of one name share their sounds and their timer.
enum class VoiceHours : std::uint8_t { Always, Day, Night };
constexpr std::array<const char*, 3> VOICE_HOUR_NAMES = {"always", "day", "night"};
struct AnimalVoice {
	std::string name; // media/sounds/monsters/<name>_idle_N.wav, <name>_flee.wav; empty: silent
	float gap = 0.f; // seconds between two idle calls of all of them on the map, on average
	VoiceHours hours = VoiceHours::Always; // when it calls idle
	float heard = 0.f; // metres
	bool operator==(const AnimalVoice&) const = default;
};

// When a monster is stronger or weaker (plan monster-time-of-day, monster_hours.h), and by how much: the percents of
// monster_hours.tsv, put into the rows by loadTables.
enum class HourOf : std::uint8_t { Never, Night, Day, Dusk, Daylight };
constexpr std::array<const char*, 5> HOUR_OF_NAMES = {"never", "night", "day", "dusk", "daylight"};
struct HourStep {
	int sight = 0, attack = 0, damage = 0; // percent added, below 0 taken off
};
struct HourSteps { // the table
	HourStep stronger, weaker;
};
struct HourChange {
	HourOf when = HourOf::Never;
	HourStep step;
};

struct MonsterRow {
	std::string id, name;
	std::string family; // the base tier's id; the others start with it and `_`
	int tier = 1; // 1 to TIERS; tier 1's id is the family
	std::string model; // media/models/<modelFolder>/<model>.md3 (or .glb) and its clips
	std::string texture; // media/textures/<modelFolder>/<texture>.png; default: the model's
	float size = 1.f; // the largest dimension, metres (the model is drawn unit size, then scaled)
	float facingDeg = 0.f; // turns the model to look forward (anticlockwise from above)
	ClipSet clips = ClipSet::Monster;
	BoxColumn box; // what blocks the party while it lives (plan object-collision)
	// Combat numbers as MM's, data until the combat plan gives them meaning.
	int hp = 1, armour = 0, attack = 0;
	Dice damage;
	float speed = 0.f; // metres a second
	float walk = 0.f; // metres a second it wanders at (plan forest-wildlife); 0: a share of its speed (WANDER_PACE)
	int xp = 0;
	std::array<int, DAMAGE_TYPES> resist{}; // by DamageType, percent of that damage ignored, WEAKEST to IMMUNE
	// Behaviour (plan monster-combat, design.md Combat).
	Temper temper = Temper::Hostile;
	Nerve nerve = Nerve::Reckless;
	float sight = 15.f; // metres: it notices the party this near, in sight
	float reach = 1.5f; // metres from its middle to the party's: its bite reaches; a territorial one's trigger too
	Dice gold; // what its corpse gives
	int treasurePercent = 0, treasureLevel = 0; // the chance and MM's treasure level of its item (plan monster-loot)
	std::string carries; // this item its corpse carries (plan forest-wildlife: a fox its fur)...
	int carriesPercent = 0; // ...by this chance
	bool flies = false; // bats: fly at a height, swoop to bite; a timid one (a bird) walks and takes wing to flee
	float shy = 0.f; // metres: a timid one flees the party this near, in sight (plan village-animals); 0 never
	float wander = 0.f; // metres round its place it wanders; 0 stays
	bool undead = false; // the walking dead (plan magic-normal-spells: Turn Undead)
	bool animal = false; // a beast: not hunted in a sacred forest (plan reputation)
	bool outlaw = false; // a walker who fights as it has nobody to stand by him (plan guards-fight-alone)
	AnimalVoice voice;
	std::vector<std::string> enemies; // the families it attacks where it sees them (plan monsters-fight-monsters)
	std::vector<std::string> hunts; // the families it hunts, only while the party sees it (plan wolves-hunt-deer)
	std::vector<std::string> shouts; // plan bandits-thieves: one of them in the message line when it notices the party
	std::string verb = "bites"; // what its blow does in the message line: "Cow butts Darius for 2"
	// Noticing the party, it brings its kin near it along (plan wolves); a timid one that runs takes the herd with it:
	// all timid ones near with `pack`, of any family (plan forest-wildlife).
	bool pack = false;
	// Plan bog-dead: lies hidden (clips `rising`: in the mud, under water) until the party is this near, in sight, or
	// hits it: then it stands up and fights; 0: it stands from the start.
	float rise = 0.f; // metres
	float hover =
		0.f; // metres a flyer floats over the ground or the water, never swooping (a ghost); 0: flies as a bat
	float opacity = 1.f; // below 1 see-through: drawn blended after the water, with a pale light, no shadow
	// Plan village-guards: a bow (or another shot): from past its reach to this many metres off, in sight.
	Dice shot; // its damage
	float shotRange = 0.f; // metres; 0: it never shoots
	// Plan monster-spells: a shot of any type but physical is a spell: a glowing ball that always lands, its damage cut
	// by the character's resistance to the type.
	DamageType shotType = DamageType::Physical;
	std::string shotName; // a spell's: "Cold breath"
	Inflicts shotInflicts; // the shot's own condition and break percent, not the bite's
	int shotBreaks = 0;
	// Plan bandits-thieves: an archer that keeps away: with a clear shot it comes no nearer, and backs off from a party
	// nearer than this many metres; caught, it strikes as the others do. 0: between two shots it comes nearer.
	float keep = 0.f;
	std::string missile; // its shot's model in media/models/items/ (a thrown knife: `dagger`); empty: an arrow
	[[nodiscard]] bool casts() const { return shotRange > 0.f && shotType != DamageType::Physical; }
	int breaks = 0; // percent: a hit that lands breaks one of the victim's worn items (plan repair-skill); 0 never
	Inflicts inflicts; // plan party-conditions: a hit that lands gives the victim this condition by the percent
	HourChange stronger, weaker; // plan monster-time-of-day; Never: the same at any hour
	int line = 0;
};

#endif
