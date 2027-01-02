#ifndef NOTES_H
#define NOTES_H

// The party's notes (plan party-notes): the quest log, the mixes that worked, the rank trainers met. Everything is
// noted for every party (Party::quests, Party::notes); only one with a conscious member who knows letters can read it.
// GL-free; the screen: notes_screen.h; tests/unit/notes_test.cpp.

#include "character.h"
#include "../world/region.h"
#include "../world/tables_fwd.h"
#include "../world/talk.h"
#include <string>
#include <string_view>

// Whether the party can read its notes: a conscious member knows letters.
[[nodiscard]] bool readsNotes(const Party& party);
constexpr const char* NOTES_UNREAD = "Nobody here can read or write.";

// A mix of the two items came out (BrewOutcome::Brewed): noted once, whichever way round.
void noteMix(const Tables& tables, Party& party, std::string_view a, std::string_view b);

// Talked to a person with these words at a place (their door, or where they walk): noted if they teach ranks. Met again
// elsewhere, the newer place counts.
void noteTrainer(Party& party, const NpcRow& who, const Talk& talk, const TrainerNote& place);

// Where (x, z) lies in the region's town: from the town's middle (the median of its houses' doors, so a far house does
// not move it), its reach the doors' median distance. A region with too few doors has no town: its title alone.
[[nodiscard]] TrainerNote townPlace(const Region& region, const std::string& title, float x, float z);
// "in the middle of Kernavė", "in south-east Kernavė", "in northern Kernavė", "south-east of Kernavė"; without a part
// "in Kernavė".
[[nodiscard]] std::string placeText(const TrainerNote& place);

#endif
