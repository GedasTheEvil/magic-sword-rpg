#include "action_sounds.h"
#include "../core/paths.h"
#include <string>

namespace {

// The fight's gain (fight.cpp): the files' own levels set them against each other (tools/audio/actions.py, SOUNDS).
constexpr float GAIN = 0.7f;
// An explosion with no tier; each tier adds the same step, a grandmaster's at full.
constexpr float EXPLOSION_GAIN = 0.4f;

float explosionGain(int tier) {
	return EXPLOSION_GAIN + (1.f - EXPLOSION_GAIN) * static_cast<float>(tier) / (ActionEvent::TIERS - 1);
}

} // namespace

ActionSounds::ActionSounds(bool sound) {
	if (!sound)
		return;
	const auto load = [](Sound& to, const std::string& directory, const char* file) {
		to.Load(Paths::find(MEDIA_DIR "sounds/" + directory, file).c_str());
	};
	load(pickUp_, "items", "item_pick_up.wav");
	load(putDown_, "items", "item_put_down.wav");
	load(equipCloth_, "items", "equip_cloth.wav");
	load(equipMetal_, "items", "equip_metal.wav");
	load(drink_, "items", "potion_drink.wav");
	load(learn_, "items", "spell_learn.wav");
	load(refused_, "ui", "refused.wav");
	load(brew_, "items", "potion_brew.wav");
	load(explode_, "items", "potion_explode.wav");
	load(openSpellbook_, "ui", "spellbook_open.wav");
	load(castRefused_, "items", "spell_fizzle.wav");
}

void ActionSounds::play(const ActionEvent& event) const {
	switch (event.kind) {
	case ActionEvent::Kind::None:
		break;
	case ActionEvent::Kind::PickUp:
		pickUp_.Play(GAIN);
		break;
	case ActionEvent::Kind::PutDown:
		putDown_.Play(GAIN);
		break;
	case ActionEvent::Kind::EquipCloth:
		equipCloth_.Play(GAIN);
		break;
	case ActionEvent::Kind::EquipMetal:
		equipMetal_.Play(GAIN);
		break;
	case ActionEvent::Kind::Drink:
		drink_.Play(GAIN);
		break;
	case ActionEvent::Kind::Learn:
		learn_.Play(GAIN);
		break;
	case ActionEvent::Kind::Refused:
		refused_.Play(GAIN);
		break;
	case ActionEvent::Kind::Brew:
		brew_.Play(GAIN);
		break;
	case ActionEvent::Kind::Explode:
		explode_.Play(explosionGain(event.tier));
		break;
	case ActionEvent::Kind::OpenSpellbook:
		openSpellbook_.Play(GAIN);
		break;
	case ActionEvent::Kind::CastRefused:
		castRefused_.Play(GAIN);
		break;
	}
}
