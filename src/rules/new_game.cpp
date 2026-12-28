#include "new_game.h"
#include "fight_state.h"
#include "../world/game_time.h"
#include "../world/monster_row.h"
#include <utility>

GameState newGameState(const PartyTables& tables, Party party, const NewGameStart& start) {
	GameState game;
	game.party = std::move(party);
	game.mapDir = start.mapDir;
	game.cam = start.camera;
	game.selected = keepSelection(tables, game.party, 0);
	if (start.character >= 0)
		game.selected = selectMember(tables, game.party, game.selected, start.character);
	game.fight = FightState(start.seed);
	game.party.bounties.rng = Rng(start.seed); // plan monthly-bounties
	game.time.setClock(start.minute.value_or(start.fixed ? FAIR_MINUTE : START_MINUTE));
	if (start.date)
		game.time.passDays(gameDayOf(*start.date) - 1);
	game.sky = start.weather ? start.weather : start.fixed ? std::optional(SkyKind::Clear) : std::nullopt;
	for (Character& c : game.party.members) // the start's conditions set in now (plan magic-normal-spells)
		c.conditionSince.fill(game.time.minutes);
	return game;
}
