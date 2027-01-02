#include "far_sight.h"

MonsterDot monsterDot(const Monster& m, bool looted) {
	if (m.alive())
		return threatens(m) ? MonsterDot::Enemy : MonsterDot::Friend;
	return !looted && m.corpse() ? MonsterDot::Corpse : MonsterDot::None;
}

void addMonsterDot(FarSightDots& dots, const Monster& m, bool looted) {
	switch (monsterDot(m, looted)) {
	case MonsterDot::Enemy:
		dots.enemies.push_back({m.x, m.z});
		break;
	case MonsterDot::Friend:
		dots.friends.push_back({m.x, m.z});
		break;
	case MonsterDot::Corpse:
		dots.corpses.push_back({m.x, m.z});
		break;
	case MonsterDot::None:
		break;
	}
}

void addItemDots(FarSightDots& dots, const ForageState& forage, bool forages, Rank rank) {
	if (rank < Rank::Expert)
		return;
	for (size_t i = 0; i < forage.spots().size(); i++)
		if (const ForageSpot& s = forage.spots()[i]; (s.lying || forages) && !forage.picked(i))
			dots.items.push_back({s.x, s.z});
}

void addChestAndTrapDots(FarSightDots& dots, const ChestState& chests, const TrapState& traps, Rank rank) {
	if (rank < Rank::Master)
		return;
	for (size_t i = 0; i < chests.chests().size(); i++)
		if (!chests.empty(i))
			dots.traps.push_back({chests.chests()[i].x, chests.chests()[i].z});
	for (size_t i = 0; i < traps.all().size(); i++) {
		const TrapState::Thing& t = traps.all()[i];
		if (traps.spent(i) || t.kind == TrapState::Kind::Chest)
			continue;
		if (t.kind == TrapState::Kind::Floor)
			dots.traps.push_back({t.x, t.z});
		else if (rank >= Rank::Grandmaster)
			dots.secrets.push_back({t.x, t.z});
	}
}
