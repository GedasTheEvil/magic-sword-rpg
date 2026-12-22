#ifndef ACTION_SOUNDS_H
#define ACTION_SOUNDS_H

#include "../audio/sound.h"
#include "../rules/action_event.h"

// The sounds of the party's own actions outside the fight (plan action-sounds; tools/audio/actions.py makes them):
// one-shots on the effects channels, not placed in the world. The fight has its own (Fight).
class ActionSounds {
  public:
	explicit ActionSounds(bool sound); // false (--no-sound, a shot): loads none, plays nothing
	void play(const ActionEvent& event) const;

  private:
	Sound pickUp_, putDown_, equipCloth_, equipMetal_, drink_, learn_, refused_, brew_, explode_, openSpellbook_,
		castRefused_;
};

#endif
