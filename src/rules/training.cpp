#include "training.h"
#include "character_stats.h"

#include <algorithm>
#include <format>

int skillPointsBy(int level) {
	int points = 0;
	for (int l = 2; l <= level; l++)
		points += skillPointsAt(l);
	return points;
}

int skillPointsBetween(const Character& from, const Character& to) {
	int points = 0;
	for (size_t s = 0; s < SKILLS; s++)
		for (int l = std::max(from.skills[s].level, 1); l < to.skills[s].level; l++)
			points += skillRaiseCost(l);
	return points;
}

TrainCheck canTrainLevel(const Party& party, int member, int maxLevel) {
	if (member < 0 || member >= PARTY_SIZE)
		return TrainCheck::NoOne;
	const Character& c = party.members[static_cast<size_t>(member)];
	if (!conscious(c))
		return TrainCheck::Unable;
	if (c.level >= maxLevel)
		return TrainCheck::Cap;
	if (!canTrain(c))
		return TrainCheck::Experience;
	if (party.gold < trainingPrice(c.level))
		return TrainCheck::Gold;
	return TrainCheck::Ok;
}

TrainCheck trainLevel(const Tables& tables, const PartyTables& partyTables, Party& party, int member, int maxLevel) {
	const TrainCheck check = canTrainLevel(party, member, maxLevel);
	if (check != TrainCheck::Ok)
		return check;
	Character& c = party.members[static_cast<size_t>(member)];
	party.gold -= trainingPrice(c.level);
	const int healthMax = c.healthMax;
	const int manaMax = c.manaMax;
	c.level++;
	c.skillPoints += skillPointsAt(c.level);
	updateMaxima(tables, partyTables, c);
	c.health += std::max(0, c.healthMax - healthMax);
	c.mana += std::max(0, c.manaMax - manaMax);
	return check;
}

std::string trainText(const Party& party, int member, TrainCheck check) {
	if (check == TrainCheck::NoOne)
		return "No one to train";
	const Character& c = party.members[static_cast<size_t>(member)];
	switch (check) {
	case TrainCheck::Ok:
		return std::format(
			"{} trains to level {} for {} gold: {} skill points",
			c.name,
			c.level,
			trainingPrice(c.level - 1),
			skillPointsAt(c.level)
		);
	case TrainCheck::Unable:
		return std::format("{} cannot train now", c.name);
	case TrainCheck::Cap:
		return std::format("{} is level {}: no one here trains past it", c.name, c.level);
	case TrainCheck::Experience:
		return std::format(
			"{} needs {} experience for level {}: has {}",
			c.name,
			experienceFor(c.level + 1),
			c.level + 1,
			c.experience
		);
	case TrainCheck::Gold:
		return std::format(
			"Training {} to level {} costs {} gold: the party has {}",
			c.name,
			c.level + 1,
			trainingPrice(c.level),
			party.gold
		);
	case TrainCheck::NoOne:
		break;
	}
	return "No one to train";
}

std::string trainTitle(const Party& party, int member, int maxLevel, TrainCheck check) {
	if (check == TrainCheck::NoOne)
		return trainText(party, member, check);
	const Character& c = party.members[static_cast<size_t>(member)];
	switch (check) {
	case TrainCheck::Cap:
		return std::format("Can't train above level {}", maxLevel);
	case TrainCheck::Experience:
		return std::format("{} XP needed for level {}", experienceFor(c.level + 1) - c.experience, c.level + 1);
	case TrainCheck::Ok:
	case TrainCheck::Gold:
		return std::format("Train to level {} for {}", c.level + 1, trainingPrice(c.level));
	case TrainCheck::Unable:
	case TrainCheck::NoOne:
		break;
	}
	return trainText(party, member, check);
}

std::string trainOffer(int maxLevel) {
	return std::format("I train anyone up to level {}, for {} gold a level they have.", maxLevel, TRAINING_PRICE);
}
