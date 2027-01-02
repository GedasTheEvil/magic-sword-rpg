#include "save_game.h"
#include "turns.h"
#include "inventory.h"
#include "../world/item_row.h"
#include "../world/monster_row.h"
#include "../world/people_row.h"
#include "../world/rule_names.h"
#include "../world/spell_row.h"
#include "party_tables.h"
#include "quest_row.h"
#include "../world/tables.h"
#include <algorithm>
#include <charconv>
#include <format>
#include <optional>
#include <sstream>
#include <utility>

namespace {

constexpr std::string_view MAGIC = "MAGIC-SWORD-SAVE";
constexpr std::string_view HEAD_END = "head-end";
constexpr std::string_view END = "END";

// --- Writing ---

// A field as written: no tab or line break in it (a name typed by the player), numbers as std::format's shortest
// form that reads back the same, a switch 0 or 1.
std::string field(std::string_view text) {
	std::string out(text);
	for (char& ch : out)
		if (ch == '\t' || ch == '\n' || ch == '\r')
			ch = ' ';
	return out;
}
std::string field(const std::string& text) { return field(std::string_view(text)); }
std::string field(const char* text) { return field(std::string_view(text)); }
std::string field(bool on) { return on ? "1" : "0"; }
template <typename T>
	requires std::is_arithmetic_v<T>
std::string field(T value) {
	return std::format("{}", value);
}

class Out {
  public:
	template <typename... Fields> void put(std::string_view tag, const Fields&... fields) {
		text_ += tag;
		((text_ += '\t', text_ += field(fields)), ...);
		text_ += '\n';
	}
	[[nodiscard]] std::string take() { return std::move(text_); }

  private:
	std::string text_;
};

std::string positionName(int position) {
	return position < static_cast<int>(Slot::Ring) ? SLOT_NAMES[static_cast<size_t>(position)]
												   : std::format("ring{}", position - static_cast<int>(Slot::Ring) + 1);
}

// An item's coat's type (plan weapon-oils); empty: none.
std::string coatType(const Item& item) {
	return item.coat.on() ? DAMAGE_TYPE_NAMES[static_cast<size_t>(item.coat.type)] : "";
}

void putItem(Out& out, std::string_view tag, const std::string& where, const Item& item) {
	out.put(
		tag,
		where,
		item.id,
		item.enchantment,
		item.amount,
		item.identified,
		item.power,
		item.broken,
		coatType(item),
		item.coat.damage,
		item.coat.until,
		item.coat.drain,
		item.hardened
	);
}

void putBuff(Out& out, std::string_view tag, const Buff& b) {
	out.put(
		tag,
		b.spell,
		SPELL_EFFECT_NAMES[static_cast<size_t>(b.effect)],
		SKILL_NAMES[static_cast<size_t>(b.school)],
		RANK_NAMES[static_cast<size_t>(b.rank)],
		b.amount,
		b.until,
		CONDITION_NAMES[static_cast<size_t>(b.condition)]
	);
}

void putMember(Out& out, int index, const Character& c) {
	out.put("member", index);
	out.put("name", c.name);
	out.put("portrait", c.portrait);
	out.put("sex", SEX_NAMES[static_cast<size_t>(c.sex)]);
	out.put("class", c.classId);
	out.put("homeland", HOMELAND_NAMES[static_cast<size_t>(c.homeland)]);
	for (size_t a = 0; a < ATTRIBUTE_NAMES.size(); a++)
		out.put("attribute", ATTRIBUTE_NAMES[a], c.attributes[a]);
	out.put("age", c.age);
	out.put("level", c.level);
	out.put("experience", c.experience);
	out.put("skill-points", c.skillPoints);
	for (size_t s = 1; s < SKILL_NAMES.size(); s++) // 0: Skill::None
		if (const SkillLevel& k = c.skills[s]; k.level > 0)
			out.put("skill", SKILL_NAMES[s], k.level, RANK_NAMES[static_cast<size_t>(k.rank)]);
	out.put("health", c.health, c.healthMax);
	out.put("mana", c.mana, c.manaMax);
	for (size_t k = 0; k < CONDITION_NAMES.size(); k++)
		if (c.conditions.test(k))
			out.put("condition", CONDITION_NAMES[k], c.conditionSince[k]);
	for (size_t r = 0; r < RESISTANCE_NAMES.size(); r++)
		out.put("resist", RESISTANCE_NAMES[r], c.resist[r]);
	for (int p = 0; p < DOLL_POSITIONS; p++)
		if (const Item& item = c.doll[static_cast<size_t>(p)]; !item.empty())
			putItem(out, "worn", positionName(p), item);
	for (const PlacedItem& placed : c.inventory.items())
		out.put(
			"item",
			placed.x,
			placed.y,
			placed.item.id,
			placed.item.enchantment,
			placed.item.amount,
			placed.item.identified,
			placed.item.power,
			placed.item.broken,
			coatType(placed.item),
			placed.item.coat.damage,
			placed.item.coat.until,
			placed.item.coat.drain,
			placed.item.hardened
		);
	for (const std::string& award : c.awards)
		out.put("award", award);
	for (const std::string& spell : c.spells)
		out.put("spell", spell);
	if (!c.quickSpell.empty())
		out.put("quick-spell", c.quickSpell);
	for (const Buff& b : c.buffs)
		putBuff(out, "buff", b);
}

// The explored cells as runs: unseen, seen, unseen... counts, apart by spaces (a 256 x 256 grid in a few hundred
// bytes).
std::string runsOf(const std::vector<std::uint8_t>& seen) {
	std::string out;
	std::uint8_t now = 0;
	size_t run = 0;
	for (const std::uint8_t cell : seen) {
		const std::uint8_t v = cell != 0 ? 1 : 0;
		if (v != now) {
			out += std::format("{} ", run);
			now = v;
			run = 0;
		}
		run++;
	}
	out += std::format("{}", run);
	return out;
}

void putMap(Out& out, const std::string& name, const MapState& s) {
	out.put("map-state", name);
	if (s.firstVisit > 0)
		out.put("visits", s.firstVisit, s.lastVisit);
	out.put("provoked", s.provoked);
	for (const auto& [key, d] : s.kills) {
		out.put("kill", key, d.x, d.y, d.z, d.yawDeg, d.looted);
		if (!d.looted && (d.emptied || !d.item.empty()))
			out.put("kill-item", key, d.emptied, d.item);
	}
	for (const auto& [key, w] : s.wasting)
		out.put("wasting", key, w.amount, w.seconds);
	for (const std::string& key : s.picked)
		out.put("picked", key);
	for (const auto& [key, f] : s.fruit)
		out.put("fruit", key, f.year, f.count, f.day);
	if (s.explored) {
		const ExploredGrid& e = *s.explored;
		out.put("explored", e.area.x, e.area.z, e.area.metres, e.area.cells, e.sight, runsOf(e.seen));
	}
	for (const auto& [key, m] : s.movers)
		out.put("mover", key, m.height, static_cast<int>(m.phase), m.waited);
	for (const std::string& id : s.marks)
		out.put("mark", id);
	for (const auto& [id, w] : s.plots)
		out.put("plot", id, w.building, w.craftsman, w.readyDay, w.burnt);
	for (const auto& [key, t] : s.traps)
		out.put("trap", key, t.seen, t.spent);
	for (const auto& [id, left] : s.chests) {
		out.put("chest", id);
		if (left.gold > 0) // plan chest-screen
			out.put("chest-gold", id, left.gold);
		for (const ChestItem& item : left.items)
			out.put("chest-item", id, item.key, item.known);
	}
}

// --- Reading ---

std::vector<std::string_view> splitFields(std::string_view line) {
	std::vector<std::string_view> out;
	for (size_t start = 0;;) {
		const size_t tab = line.find('\t', start);
		out.push_back(line.substr(start, tab == std::string_view::npos ? std::string_view::npos : tab - start));
		if (tab == std::string_view::npos)
			return out;
		start = tab + 1;
	}
}

template <typename T> bool number(std::string_view text, T& value) {
	const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
	return ec == std::errc() && end == text.data() + text.size();
}

template <size_t N> int nameIndex(const std::array<const char*, N>& names, std::string_view name) {
	for (size_t i = 0; i < N; i++)
		if (name == names[i])
			return static_cast<int>(i);
	return -1;
}

int positionOf(std::string_view name) {
	if (name.starts_with("ring") && name.size() > 4) {
		int n = 0;
		return number(name.substr(4), n) && n >= 1 && n <= RING_SLOTS ? static_cast<int>(Slot::Ring) + n - 1 : -1;
	}
	const int slot = nameIndex(SLOT_NAMES, name);
	return slot == static_cast<int>(Slot::Ring) ? -1 : slot;
}

// The lines of a text, its line breaks dropped (a \r too).
class Lines {
  public:
	explicit Lines(std::string_view text) : text_(text) {}
	bool next(std::string_view& line) {
		if (pos_ >= text_.size())
			return false;
		const size_t nl = text_.find('\n', pos_);
		line = text_.substr(pos_, nl == std::string_view::npos ? std::string_view::npos : nl - pos_);
		pos_ = nl == std::string_view::npos ? text_.size() : nl + 1;
		if (line.ends_with('\r'))
			line.remove_suffix(1);
		number_++;
		return true;
	}
	[[nodiscard]] int number() const { return number_; }

  private:
	std::string_view text_;
	size_t pos_ = 0;
	int number_ = 0;
};

// The head's lines up to head-end; false (`error`) on a bad one or no first line.
bool readHead(Lines& lines, SaveHead& head, std::string& error) {
	std::string_view line;
	if (!lines.next(line)) {
		error = "empty file";
		return false;
	}
	const std::vector<std::string_view> first = splitFields(line);
	if (first.size() < 2 || first[0] != MAGIC || !number(first[1], head.version) || head.version < 1) {
		error = "not a save game";
		return false;
	}
	while (lines.next(line)) {
		if (line == HEAD_END)
			return true;
		const std::vector<std::string_view> f = splitFields(line);
		const std::string_view tag = f[0];
		bool ok = f.size() >= 2;
		if (!ok)
			;
		else if (tag == "name")
			head.name = f[1];
		else if (tag == "map")
			head.map = f[1];
		else if (tag == "title")
			head.title = f[1];
		else if (tag == "saved")
			ok = number(f[1], head.savedAt);
		else if (tag == "played")
			ok = number(f[1], head.played);
		else if (tag == "minutes")
			ok = number(f[1], head.minutes);
		else if (tag == "portraits")
			for (size_t i = 0; i < head.portraits.size() && ok; i++)
				ok = i + 1 < f.size() && number(f[i + 1], head.portraits[i]);
		if (!ok) {
			error = std::format("line {}: bad {}", lines.number(), tag);
			return false;
		}
	}
	error = "cut short (no head-end)";
	return false;
}

class Reader {
  public:
	Reader(const SaveTables& t, GameState& g, std::vector<std::string>& warnings, std::string& error)
		: t_(t), g_(g), warnings_(warnings), error_(error) {}

	// One line of the body; false: the save is broken.
	bool line(int number, const std::vector<std::string_view>& f) {
		line_ = number;
		f_ = &f;
		const std::string_view tag = f[0];
		if (tag == "member")
			return member();
		if (tag == "map-state")
			return mapState();
		switch (section_) {
		case Section::Game:
			return gameLine(tag);
		case Section::Member:
			return memberLine(tag);
		case Section::Map:
			return mapLine(tag);
		}
		return true;
	}
	[[nodiscard]] bool members() {
		for (size_t i = 0; i < seen_.size(); i++) {
			if (!seen_[i])
				return broken(std::format("member {} missing", i + 1));
			const Character& c = g_.party.members[i];
			if (t_.partyTables.classRow(c.classId) == nullptr)
				return broken(std::format("member {}: unknown class '{}'", i + 1, c.classId));
		}
		return true;
	}

  private:
	enum class Section : std::uint8_t { Game, Member, Map };

	[[nodiscard]] std::string_view at(size_t i) const { return (*f_)[i]; }
	[[nodiscard]] bool has(size_t n) const { return f_->size() >= n + 1; } // the tag and n fields
	bool broken(const std::string& why) {
		error_ = std::format("line {}: {}", line_, why);
		return false;
	}
	bool bad() { return broken(std::format("bad {}", at(0))); }
	void warn(const std::string& why) { warnings_.push_back(std::format("save line {}: {}", line_, why)); }
	bool skipped() {
		warn(std::format("unknown line '{}' skipped", at(0)));
		return true;
	}
	template <typename T> bool num(size_t i, T& value) { return has(i) && number(at(i), value); }
	template <size_t N> int name(size_t i, const std::array<const char*, N>& names, const char* what) {
		const int k = has(i) ? nameIndex(names, at(i)) : -1;
		if (k < 0)
			warn(std::format("unknown {} '{}' skipped", what, has(i) ? at(i) : ""));
		return k;
	}

	// An item from fields i to i + 3 (id, enchantment, amount, identified), i + 4 (a potion's power, plan
	// alchemy-base: missing in an older save, the row's fixed power) and i + 5 (broken, plan repair-skill: missing in
	// an older save, whole), i + 6 to i + 8 (a weapon's coat: type, damage, until, plan weapon-oils: missing in an
	// older save, none), i + 9 (whether it drains, plan alchemy-elements: missing, no) and i + 10 (hardened, plan
	// alchemy-master: missing, no); none, a warning, when the tables lack it.
	bool item(size_t i, std::optional<Item>& out) {
		Item it;
		int identified = 1;
		if (!has(i + 3) || !num(i + 2, it.amount) || !num(i + 3, identified))
			return bad();
		it.id = at(i);
		it.enchantment = at(i + 1);
		it.identified = identified != 0;
		const ItemRow* row = t_.tables.item(it.id);
		if (row == nullptr) {
			warn(std::format("unknown item '{}' dropped", it.id));
			return true;
		}
		it.power = row->power;
		if (has(i + 4) && !num(i + 4, it.power))
			return bad();
		int broken = 0;
		if (has(i + 5) && !num(i + 5, broken))
			return bad();
		it.broken = broken != 0;
		if (has(i + 8) && !at(i + 6).empty()) {
			Coat coat;
			int drain = 0;
			if (!num(i + 7, coat.damage) || !num(i + 8, coat.until) || (has(i + 9) && !num(i + 9, drain)))
				return bad();
			coat.drain = drain != 0;
			if (const int type = name(i + 6, DAMAGE_TYPE_NAMES, "coat"); type >= 0) {
				coat.type = static_cast<DamageType>(type);
				it.coat = coat;
			}
		}
		int hardened = 0;
		if (has(i + 10) && !num(i + 10, hardened))
			return bad();
		it.hardened = hardened != 0;
		if (!it.enchantment.empty() && t_.tables.enchantment(it.enchantment) == nullptr) {
			warn(std::format("unknown enchantment '{}' dropped from {}", it.enchantment, it.id));
			it.enchantment.clear();
			it.amount = 0;
		}
		out = std::move(it);
		return true;
	}

	bool buff(std::vector<Buff>& to) {
		Buff b;
		if (!has(7) || !num(5, b.amount) || !num(6, b.until))
			return bad();
		b.spell = at(1);
		const int effect = name(2, SPELL_EFFECT_NAMES, "spell effect");
		const int school = name(3, SKILL_NAMES, "skill");
		const int rank = name(4, RANK_NAMES, "rank");
		const int condition = name(7, CONDITION_NAMES, "condition");
		if (effect < 0 || school < 0 || rank < 0 || condition < 0)
			return true;
		if (buffName(t_.tables, b).empty()) { // a spell's or a potion's (plan alchemy-elements)
			warn(std::format("unknown spell '{}' dropped", b.spell));
			return true;
		}
		b.effect = static_cast<SpellEffect>(effect);
		b.school = static_cast<Skill>(school);
		b.rank = static_cast<Rank>(rank);
		b.condition = static_cast<Condition>(condition);
		to.push_back(std::move(b));
		return true;
	}

	bool member() {
		int i = 0;
		if (!num(1, i) || i < 0 || i >= PARTY_SIZE || seen_[static_cast<size_t>(i)])
			return bad();
		seen_[static_cast<size_t>(i)] = true;
		member_ = &g_.party.members[static_cast<size_t>(i)];
		*member_ = Character{};
		section_ = Section::Member;
		return true;
	}

	// The party's fort (plan fort-buildings): the taxes, a building's keeper, a thing in the storage chest.
	bool fort(std::string_view tag) {
		FortBook& book = g_.party.fort;
		if (tag == "fort")
			return (num(1, book.chest) && num(2, book.week)) || bad();
		if (tag == "fort-keeper") {
			if (!has(3))
				return bad();
			if (t_.partyTables.fortRow(at(1)) == nullptr || t_.tables.npc(at(2)) == nullptr)
				warn(std::format("keeper '{}' of '{}' dropped", at(2), at(1)));
			else
				book.keepers[std::string(at(1))] = {std::string(at(2)), std::string(at(3))};
			return true;
		}
		if (tag != "fort-item")
			return true; // a later version's
		std::istringstream place{std::string(at(1))};
		int x = 0, y = 0;
		std::optional<Item> it;
		if (!(place >> x >> y))
			return bad();
		if (!item(2, it))
			return false;
		if (it)
			placeItem(book.storage, std::move(*it), x, y);
		return true;
	}

	bool mapState() {
		if (!has(1) || at(1).empty())
			return bad();
		map_ = &g_.maps[std::string(at(1))];
		section_ = Section::Map;
		return true;
	}

	// Hired help and followers (plan hirelings): missing in an older save, none.
	bool helper(std::string_view tag) {
		Party& party = g_.party;
		Hireling h;
		SettledAt place;
		if (!has(1) || (tag == "hireling" && !num(3, h.castDay)) ||
			(tag == "settled" && (!num(3, place.x) || !num(4, place.z))))
			return bad();
		h.npc = at(1);
		if (t_.tables.npc(h.npc) == nullptr) {
			warn(std::format("unknown person '{}' dropped", h.npc));
			return true;
		}
		if (tag == "follower")
			party.followers.push_back(h.npc);
		else if (tag == "settled") {
			if (!t_.tables.npc(h.npc)->movesTo.empty()) // lives in a building now (plan fort-steward), no walker
				return true;
			place.map = at(2);
			party.settled[h.npc] = place;
		} else if (h.profession = at(2); t_.partyTables.hireling(h.profession) == nullptr)
			warn(std::format("unknown profession '{}' dropped", h.profession));
		else
			party.hirelings.push_back(h);
		return true;
	}

	// A region's bounty (plan monthly-bounties).
	bool bounty() {
		Bounty b;
		if (!has(9) || !num(2, b.month) || !num(5, b.x) || !num(6, b.z) || !num(7, b.lastDay))
			return bad();
		b.monster = at(3);
		b.land = at(8);
		b.place = at(9);
		const int step = name(4, BOUNTY_STEP_NAMES, "bounty step");
		if (step < 0)
			return true;
		b.step = static_cast<BountyStep>(step);
		if (t_.tables.monster(b.monster) == nullptr) {
			warn(std::format("bounty: unknown monster '{}' dropped", b.monster));
			return true;
		}
		g_.party.bounties.regions[std::string(at(1))] = std::move(b);
		return true;
	}

	bool gameLine(std::string_view tag) {
		Party& party = g_.party;
		if (tag == "time")
			return num(1, g_.time.minutes) || bad();
		if (tag == "selected")
			return num(1, g_.selected) || bad();
		if (tag == "camera") {
			Camera& c = g_.cam;
			int grounded = 1, freeLook = 0;
			if (!num(1, c.body.x) || !num(2, c.body.z) || !num(3, c.body.feet) || !num(4, c.body.sector) ||
				!num(5, grounded) || !num(6, c.yawDeg) || !num(7, c.pitchDeg) || !num(8, freeLook))
				return bad();
			c.body.grounded = grounded != 0;
			c.body.fallTop = c.body.feet; // a save in the air: no fall's damage from before it
			c.freeLook = freeLook != 0;
			return true;
		}
		if (tag == "gold")
			return num(1, party.gold) || bad();
		if (tag == "food")
			return num(1, party.food) || bad();
		if (tag == "quest") {
			int given = 0, met = 0, done = 0;
			if (!num(2, given) || !num(3, met) || !num(4, done))
				return bad();
			if (!t_.partyTables.questOrTurn(at(1))) {
				warn(std::format("unknown quest '{}' dropped", at(1)));
				return true;
			}
			// Whose land it was given in (plan reputation): missing in an older save, nobody's.
			party.quests[std::string(at(1))] = {given != 0, met != 0, done != 0, has(5) ? std::string(at(5)) : "", {}};
			return true;
		}
		if (tag == "quest-piece") { // plan promotion-quests: missing in an older save, none brought
			const QuestRow* quest = t_.partyTables.quest(at(1));
			const auto builds = [this](const std::vector<QuestBuilder>& trade) { // plan fort-church
				return std::ranges::contains(trade, at(2), &QuestBuilder::npc);
			};
			if (quest == nullptr || (!std::ranges::contains(quest->goal.pieces, at(2), &QuestPiece::name) &&
									 std::ranges::none_of(quest->goal.by, builds)))
				warn(std::format("unknown piece '{}' of quest '{}' dropped", at(2), at(1)));
			else
				party.quests[std::string(at(1))].pieces.emplace(at(2));
			return true;
		}
		if (tag == "reputation") { // plan reputation: missing in an older save, 0 with everyone
			FactionStanding s;
			if (!num(2, s.points) || !num(3, s.donations) || !num(4, s.donatedFrom))
				return bad();
			if (t_.tables.faction(at(1)) == nullptr)
				warn(std::format("unknown faction '{}' dropped", at(1)));
			else
				party.standing[std::string(at(1))] = s;
			return true;
		}
		if (tag == "path") { // plan path-choice: missing in an older save, none chosen
			const auto* path = std::ranges::find(PATH_WORDS, at(1));
			if (path == PATH_WORDS.end())
				return bad();
			party.path = static_cast<Path>(path - PATH_WORDS.begin());
			return true;
		}
		if (tag == "bought") {
			int count = 0;
			if (!num(3, count))
				return bad();
			party.bought[std::string(at(1))][std::string(at(2))] = count;
			return true;
		}
		if (tag == "stock-week") { // plan quest-goods-sold-out: missing in an older save, the first week's stock
			int week = 0;
			if (!num(2, week))
				return bad();
			party.stockWeeks[std::string(at(1))] = week;
			return true;
		}
		if (tag == "note-mix") { // plan party-notes: missing in an older save, nothing noted
			if (const AlchemyRow* mix = t_.tables.mix(at(1), at(2)))
				party.notes.mixes.emplace(mix->input1, mix->input2);
			else
				warn(std::format("unknown mix '{}' and '{}' dropped", at(1), at(2)));
			return true;
		}
		if (tag == "note-trainer") { // the same
			const auto* part = std::ranges::find(TOWN_PART_NAMES, at(3));
			if (part == TOWN_PART_NAMES.end())
				return bad();
			if (t_.tables.npc(at(1)) == nullptr)
				warn(std::format("unknown trainer '{}' dropped", at(1)));
			else
				party.notes.trainers[std::string(at(1))] = {
					std::string(at(2)),
					static_cast<TownPart>(part - TOWN_PART_NAMES.begin())
				};
			return true;
		}
		if (tag == "bounty") // plan monthly-bounties: missing in an older save, none drawn
			return bounty();
		if (tag == "bounties") { // the same: none collected
			BountyBook& book = party.bounties;
			std::uint64_t raw = 0;
			if (!num(1, book.collected) || !num(2, book.gold) || !num(3, raw))
				return bad();
			book.rng.setRaw(raw);
			return true;
		}
		if (tag == "hireling" || tag == "follower" || tag == "settled")
			return helper(tag);
		if (tag.starts_with("fort")) // plan fort-buildings: missing in an older save, nothing of it yet
			return fort(tag);
		if (tag == "party-buff")
			return buff(party.buffs);
		if (tag == "shore") { // plan water-walk: missing in an older save, nowhere yet
			GameState::Shore shore{std::string(at(1))};
			if (!num(2, shore.x) || !num(3, shore.z))
				return bad();
			g_.shore = shore;
			return true;
		}
		if (tag == "talk-rng") {
			std::uint64_t raw = 0;
			if (!num(1, raw))
				return bad();
			g_.talkRng.setRaw(raw);
			return true;
		}
		return skipped();
	}

	bool memberLine(std::string_view tag) {
		Character& c = *member_;
		if (tag == "name")
			return has(1) ? (c.name = at(1), true) : bad();
		if (tag == "portrait")
			return num(1, c.portrait) || bad();
		if (tag == "sex") {
			const int k = name(1, SEX_NAMES, "sex");
			if (k >= 0)
				c.sex = static_cast<Sex>(k);
			return true;
		}
		if (tag == "class")
			return has(1) ? (c.classId = at(1), true) : bad();
		if (tag == "homeland") {
			const int k = name(1, HOMELAND_NAMES, "homeland");
			if (k >= 0)
				c.homeland = static_cast<Homeland>(k);
			return true;
		}
		if (tag == "attribute") {
			int value = 0;
			if (!num(2, value))
				return bad();
			if (const int k = name(1, ATTRIBUTE_NAMES, "attribute"); k >= 0)
				c.attributes[static_cast<size_t>(k)] = value;
			return true;
		}
		if (tag == "age")
			return num(1, c.age) || bad();
		if (tag == "level")
			return num(1, c.level) || bad();
		if (tag == "experience")
			return num(1, c.experience) || bad();
		if (tag == "skill-points")
			return num(1, c.skillPoints) || bad();
		if (tag == "skill") {
			SkillLevel k;
			if (!num(2, k.level))
				return bad();
			if (at(1) == "sling") { // left the game (plan crossbow-skill): its points come back
				for (int level = 1; level < k.level; level++)
					c.skillPoints += skillRaiseCost(level);
				return true;
			}
			const int skill = name(1, SKILL_NAMES, "skill");
			const int rank = name(3, RANK_NAMES, "rank");
			if (skill > 0 && rank >= 0) {
				k.rank = static_cast<Rank>(rank);
				c.skills[static_cast<size_t>(skill)] = k;
			}
			return true;
		}
		if (tag == "health")
			return (num(1, c.health) && num(2, c.healthMax)) || bad();
		if (tag == "mana")
			return (num(1, c.mana) && num(2, c.manaMax)) || bad();
		if (tag == "condition") {
			double since = 0.0;
			if (!num(2, since))
				return bad();
			if (const int k = name(1, CONDITION_NAMES, "condition"); k >= 0) {
				c.conditions.set(static_cast<size_t>(k));
				c.conditionSince[static_cast<size_t>(k)] = since;
			}
			return true;
		}
		if (tag == "resist") {
			int value = 0;
			if (!num(2, value))
				return bad();
			if (const int k = name(1, RESISTANCE_NAMES, "resistance"); k >= 0)
				c.resist[static_cast<size_t>(k)] = value;
			return true;
		}
		if (tag == "worn") {
			const int position = has(1) ? positionOf(at(1)) : -1;
			std::optional<Item> it;
			if (!item(2, it))
				return false;
			if (position < 0)
				warn(std::format("unknown doll position '{}' skipped", has(1) ? at(1) : ""));
			else if (it)
				c.doll[static_cast<size_t>(position)] = std::move(*it);
			return true;
		}
		if (tag == "item") {
			int x = 0, y = 0;
			std::optional<Item> it;
			if (!num(1, x) || !num(2, y) || !item(3, it))
				return false;
			if (it)
				placeItem(c.inventory, std::move(*it), x, y);
			return true;
		}
		if (tag == "award") {
			if (!has(1))
				return bad();
			if (t_.partyTables.award(at(1)) == nullptr)
				warn(std::format("unknown award '{}' dropped", at(1)));
			else
				c.awards.emplace_back(at(1));
			return true;
		}
		if (tag == "spell") {
			if (!has(1))
				return bad();
			if (t_.tables.spell(at(1)) == nullptr)
				warn(std::format("unknown spell '{}' dropped", at(1)));
			else
				c.spells.emplace_back(at(1));
			return true;
		}
		if (tag == "quick-spell") {
			if (has(1) && t_.tables.spell(at(1)) != nullptr)
				c.quickSpell = at(1);
			return true;
		}
		if (tag == "buff")
			return buff(c.buffs);
		return skipped();
	}

	// At its cell, else the first free one (its picture grew since), else dropped.
	void placeItem(InventoryGrid& grid, Item it, int x, int y) {
		const ItemCells cells = itemCellsOf(*t_.tables.item(it.id), t_.mediaDir);
		if (grid.place(it, x, y, cells))
			return;
		if (const auto free = grid.freeCell(cells)) {
			warn(std::format("item '{}' moved: no room at {} {}", it.id, x, y));
			grid.place(it, free->first, free->second, cells);
			return;
		}
		warn(std::format("item '{}' dropped: no room", it.id));
	}

	bool mapLine(std::string_view tag) {
		MapState& s = *map_;
		if (tag == "provoked") {
			int on = 0;
			if (!num(1, on))
				return bad();
			s.provoked = on != 0;
			return true;
		}
		if (tag == "visits") // plan region-monster-reset; an older save has none: the next arrival is the first
			return num(1, s.firstVisit) && num(2, s.lastVisit) ? true : bad();
		if (tag == "kill") {
			DeadMonster d;
			int looted = 0;
			if (!has(1) || !num(2, d.x) || !num(3, d.y) || !num(4, d.z) || !num(5, d.yawDeg) || !num(6, looted))
				return bad();
			d.looted = looted != 0;
			s.kills[std::string(at(1))] = d;
			return true;
		}
		if (tag == "kill-item") { // plan monster-loot; an older save has none: its corpses carry their gold alone
			int emptied = 0;
			if (!has(3) || !num(2, emptied))
				return bad();
			const auto kill = s.kills.find(std::string(at(1)));
			if (kill == s.kills.end())
				return true;
			std::string error;
			kill->second.emptied = emptied != 0;
			if (!at(3).empty() && parseItem(t_.tables, at(3), error))
				kill->second.item = at(3);
			else if (!at(3).empty())
				warn(std::format("a corpse's item dropped: {}", error));
			return true;
		}
		if (tag == "wasting") { // plan alchemy-elements; an older save has none
			Wasting w;
			if (!has(1) || !num(2, w.amount) || !num(3, w.seconds))
				return bad();
			s.wasting[std::string(at(1))] = w;
			return true;
		}
		if (tag == "picked")
			return has(1) ? (s.picked.emplace(at(1)), true) : bad();
		if (tag == "fruit") { // plan map-items; an older save has none: every tree full
			FruitPicked f;
			if (!has(4) || !num(2, f.year) || !num(3, f.count) || !num(4, f.day))
				return bad();
			s.fruit[std::string(at(1))] = f;
			return true;
		}
		if (tag == "mark") // plan fire-proving-grounds; an older save has none: nothing struck
			return has(1) ? (s.marks.emplace(at(1)), true) : bad();
		if (tag == "plot") { // plan map-stages; an older save has none: ruins
			PlotWork w;
			int burnt = 0;
			if (!has(5) || !num(4, w.readyDay) || !num(5, burnt))
				return bad();
			w.building = at(2);
			w.craftsman = at(3);
			w.burnt = burnt != 0;
			if (t_.tables.plotBuilding(w.building) == nullptr)
				warn(std::format("plot {}: no building {} any more", at(1), at(2)));
			else
				s.plots[std::string(at(1))] = std::move(w);
			return true;
		}
		if (tag == "trap") { // plan traps-secret-doors; an older save has none: all armed, nothing seen
			int seen = 0, spent = 0;
			if (!has(3) || !num(2, seen) || !num(3, spent))
				return bad();
			s.traps[std::string(at(1))] = {seen != 0, spent != 0};
			return true;
		}
		if (tag == "chest") // plan dungeon-chests; an older save has none: all shut
			return has(1) ? (s.chests.try_emplace(std::string(at(1))), true) : bad();
		if (tag == "chest-gold") { // plan chest-screen; an older save has none: it was taken at the opening
			int gold = 0;
			if (!has(2) || !num(2, gold) || gold < 0)
				return bad();
			s.chests[std::string(at(1))].gold = gold;
			return true;
		}
		if (tag == "chest-item") {
			std::string error;
			int known = 0; // plan chest-screen; an older save has no such field
			if (!has(2) || (has(3) && !num(3, known)))
				return bad();
			if (parseItem(t_.tables, at(2), error))
				s.chests[std::string(at(1))].items.push_back({std::string(at(2)), known != 0});
			else
				warn(std::format("a chest's item dropped: {}", error));
			return true;
		}
		if (tag == "explored")
			return explored(s);
		if (tag == "mover") {
			MoverState m;
			int phase = 0;
			if (!has(1) || !num(2, m.height) || !num(3, phase) || !num(4, m.waited) || phase < 0 ||
				phase > static_cast<int>(MoverPhase::ToFrom))
				return bad();
			m.phase = static_cast<MoverPhase>(phase);
			s.movers[std::string(at(1))] = m;
			return true;
		}
		return skipped();
	}

	bool explored(MapState& s) {
		ExploredGrid e;
		if (!num(1, e.area.x) || !num(2, e.area.z) || !num(3, e.area.metres) || !num(4, e.area.cells) ||
			!num(5, e.sight) || !has(6) || e.area.cells <= 0 || e.area.cells > EXPLORED_MAX_CELLS)
			return bad();
		const size_t cells = static_cast<size_t>(e.area.cells) * static_cast<size_t>(e.area.cells);
		e.seen.reserve(cells);
		std::string_view runs = at(6);
		std::uint8_t now = 0;
		while (!runs.empty()) {
			const size_t space = runs.find(' ');
			size_t run = 0;
			if (!number(runs.substr(0, space), run) || e.seen.size() + run > cells)
				return bad();
			e.seen.insert(e.seen.end(), run, now);
			now ^= 1U;
			runs = space == std::string_view::npos ? std::string_view{} : runs.substr(space + 1);
		}
		if (e.seen.size() != cells)
			return bad();
		s.explored = std::move(e);
		return true;
	}

	const SaveTables& t_;
	GameState& g_;
	std::vector<std::string>& warnings_;
	std::string& error_;
	int line_ = 0;
	const std::vector<std::string_view>* f_ = nullptr;
	Section section_ = Section::Game;
	Character* member_ = nullptr;
	MapState* map_ = nullptr;
	std::array<bool, PARTY_SIZE> seen_{};
};

} // namespace

std::string writeSave(const GameState& g, const SaveHead& head) {
	Out out;
	out.put(MAGIC, SAVE_VERSION);
	out.put("name", head.name);
	out.put("map", head.map);
	out.put("title", head.title);
	out.put("saved", head.savedAt);
	out.put("played", head.played);
	out.put("minutes", head.minutes);
	const std::array<int, PARTY_SIZE>& p = head.portraits;
	out.put("portraits", p[0], p[1], p[2], p[3]);
	out.put(HEAD_END);
	out.put("time", g.time.minutes);
	out.put("selected", g.selected);
	const Camera& c = g.cam;
	out.put(
		"camera",
		c.body.x,
		c.body.z,
		c.body.feet,
		c.body.sector,
		c.body.grounded,
		c.yawDeg,
		c.pitchDeg,
		c.freeLook
	);
	out.put("gold", g.party.gold);
	out.put("food", g.party.food);
	for (const auto& [id, q] : g.party.quests)
		out.put("quest", id, q.given, q.met, q.done, q.faction);
	for (const auto& [id, q] : g.party.quests)
		for (const std::string& piece : q.pieces)
			out.put("quest-piece", id, piece);
	for (const auto& [id, s] : g.party.standing)
		out.put("reputation", id, s.points, s.donations, s.donatedFrom);
	if (g.party.path != Path::None)
		out.put("path", PATH_WORDS[static_cast<size_t>(g.party.path)]);
	for (const auto& [shop, items] : g.party.bought)
		for (const auto& [item, count] : items)
			out.put("bought", shop, item, count);
	for (const auto& [shop, week] : g.party.stockWeeks)
		out.put("stock-week", shop, week);
	for (const auto& [region, b] : g.party.bounties.regions)
		out.put(
			"bounty",
			region,
			b.month,
			b.monster,
			BOUNTY_STEP_NAMES[static_cast<size_t>(b.step)],
			b.x,
			b.z,
			b.lastDay,
			b.land,
			b.place
		);
	out.put("bounties", g.party.bounties.collected, g.party.bounties.gold, g.party.bounties.rng.raw());
	for (const auto& [a, b] : g.party.notes.mixes) // plan party-notes
		out.put("note-mix", a, b);
	for (const auto& [npc, place] : g.party.notes.trainers)
		out.put("note-trainer", npc, place.region, TOWN_PART_NAMES[static_cast<size_t>(place.part)]);
	for (const Hireling& h : g.party.hirelings)
		out.put("hireling", h.npc, h.profession, h.castDay);
	for (const std::string& npc : g.party.followers)
		out.put("follower", npc);
	for (const auto& [npc, at] : g.party.settled)
		out.put("settled", npc, at.map, at.x, at.z);
	out.put("fort", g.party.fort.chest, g.party.fort.week); // plan fort-buildings
	for (const auto& [building, keeper] : g.party.fort.keepers)
		out.put("fort-keeper", building, keeper.npc, keeper.from);
	for (const PlacedItem& placed : g.party.fort.storage.items())
		putItem(out, "fort-item", std::format("{} {}", placed.x, placed.y), placed.item);
	for (const Buff& b : g.party.buffs)
		putBuff(out, "party-buff", b);
	if (g.shore)
		out.put("shore", g.shore->map, g.shore->x, g.shore->z);
	out.put("talk-rng", g.talkRng.raw());
	for (int i = 0; i < PARTY_SIZE; i++)
		putMember(out, i, g.party.members[static_cast<size_t>(i)]);
	for (const auto& [name, state] : g.maps)
		putMap(out, name, state);
	out.put(END);
	return out.take();
}

bool readSaveHead(std::string_view text, SaveHead& head) {
	Lines lines(text);
	std::string error;
	head = SaveHead{};
	return readHead(lines, head, error);
}

std::unique_ptr<GameState> readSave(
	std::string_view text,
	const SaveTables& tables,
	SaveHead& head,
	std::vector<std::string>& warnings,
	std::string& error
) {
	Lines lines(text);
	head = SaveHead{};
	if (!readHead(lines, head, error))
		return nullptr;
	if (head.map.empty()) {
		error = "no map";
		return nullptr;
	}
	auto game = std::make_unique<GameState>();
	game->mapDir = head.map;
	game->played = head.played;
	Reader reader(tables, *game, warnings, error);
	std::string_view line;
	bool ended = false;
	while (!ended && lines.next(line)) {
		if (line.empty())
			continue;
		if (line == END)
			ended = true;
		else if (!reader.line(lines.number(), splitFields(line)))
			return nullptr;
	}
	if (!ended) {
		error = "cut short (no END)";
		return nullptr;
	}
	if (!reader.members())
		return nullptr;
	game->selected = keepSelection(tables.partyTables, game->party, game->selected);
	reachTurns(tables.partyTables, game->party); // plan saturn-signs: an older save past a turn
	return game;
}
