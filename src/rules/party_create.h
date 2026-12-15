#ifndef PARTY_CREATE_H
#define PARTY_CREATE_H

#include "../core/ui_layout.h"
#include "character.h"
#include "party_tables.h"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The party creation screen (plan party-create, design.md Party), GL-free: four characters made before the game, the
// default party as the preset. Per character a portrait, a name, a sex, a tier 1 class, the bonus points spread over
// the class's attributes and two skills picked from its list (the creation rule, character.h). The layout on the
// 160 x 100 canvas (y up), what the pointer is on and what a click does. src/game/party_create_view.h draws it;
// tests/unit/party_create_test.cpp checks it.

constexpr size_t NAME_LETTERS = 14; // a name's letters: it fits the party bar's info box and the screen's card

struct PartyCreation {
	std::array<CreationChoice, PARTY_SIZE> choices;
	int member = 0; // the character the lower panel shows
	bool editingName = false; // typed text goes to the shown character's name
	std::string refusal; // why the last click or Accept was refused; empty: none
};

// The preset: the default party (party_default.tsv), the first character shown.
[[nodiscard]] PartyCreation startCreation(const PartyTables& tables);
// The tier 1 classes, in the table's order: the ones creation offers.
[[nodiscard]] std::vector<const ClassRow*> creationClasses(const PartyTables& tables);

// --- Changes, each to the shown character (a card's portrait arrows: that card's) ---

// The next (delta 1) or the one before (-1) of the PORTRAITS, wrapping round.
void stepPortrait(PartyCreation& creation, int member, int delta);
// The next or the one before of creationClasses, wrapping round: the attributes to its bases, the picks kept that are
// on its list, the rest from its list in order.
void stepClass(const PartyTables& tables, PartyCreation& creation, int delta);
void toggleSex(PartyCreation& creation);
// An attribute one up (a bonus point spent, within its max) or one down (a point back, within its min). False when
// refused; `refusal` says why.
bool raiseAttribute(const PartyTables& tables, PartyCreation& creation, Attribute a);
bool lowerAttribute(const PartyTables& tables, PartyCreation& creation, Attribute a);
// A skill of the class's list picked, or unpicked when it was; refused (false, `refusal`) once STARTING_SKILLS are
// picked.
bool togglePick(const PartyTables& tables, PartyCreation& creation, Skill skill);
// Typed text added to the name (printable ASCII only, up to NAME_LETTERS); the last letter taken off.
void typeName(PartyCreation& creation, std::string_view text);
void eraseName(PartyCreation& creation);

// What keeps Accept refused: creationErrors of each character, after its name ("Ruta: skills: 1 picked, not 2";
// "Character 2: name: none" without one). Empty: Accept starts the game.
[[nodiscard]] std::vector<std::string> creationRefusals(const PartyTables& tables, const PartyCreation& creation);
// The party made (createCharacter each, the start knowledge: plan knowledge) when creationRefusals is empty; else
// none, `refusal` its first line.
[[nodiscard]] std::optional<Party> acceptCreation(const PartyTables& tables, PartyCreation& creation);

// --- Layout and clicks ---

struct CreationCard {
	ui::Rect card; // the hit area: shows that character
	ui::Rect face, prev, next; // the portrait and its arrows
	ui::Rect name; // the name's field: a click edits it
	ui::Rect line; // the class and sex under it
};

struct CreationAttributeRow {
	ui::Rect row; // the name and its bonus
	ui::Rect lower, value, raise;
};

struct PartyCreationLayout {
	ui::Rect page; // the framed panel over the whole canvas
	ui::Rect title; // its title's row
	std::array<CreationCard, PARTY_SIZE> cards;
	ui::Rect details; // the shown character's field under the cards
	ui::Rect classPrev, className, classNext;
	ui::Rect sex; // a tile: male or female
	ui::Rect stats; // health and mana, two lines
	ui::Rect refusal; // the reason Accept was refused, two lines
	ui::Rect accept, reset; // Accept starts the game; Reset brings the shown character's preset back
	ui::Rect points; // the points left, over the attributes
	std::array<CreationAttributeRow, ATTRIBUTES> attributes;
	ui::Rect skillsTitle, fixed; // "Skills", the class's two fixed ones (two lines)
	ui::Rect picksTitle; // "Pick 2", over the tiles
	std::vector<ui::Rect> picks; // a tile per skill of the class's list, two columns, top down
};

// The layout for a class list of `pickCount` skills; the canvas is fixed (ui::visibleArea fits it to the window).
[[nodiscard]] PartyCreationLayout partyCreation(int pickCount);

enum class CreationPart : std::uint8_t {
	None,
	Card, // index: the character
	PortraitPrev, // index: the character
	PortraitNext,
	Name, // index: the character
	ClassPrev,
	ClassNext,
	Sex,
	Lower, // index: the attribute
	Raise,
	Pick, // index: in the class's list
	Accept,
	Reset,
};
struct CreationHit {
	CreationPart part = CreationPart::None;
	int index = -1;
};

// The part under a canvas point.
[[nodiscard]] CreationHit creationAt(const PartyCreationLayout& layout, float x, float y);
// A click on it: the change it makes (a name's field starts its editing, anywhere else ends it). The party when
// Accept made it.
std::optional<Party> creationClick(const PartyTables& tables, PartyCreation& creation, CreationHit hit);

#endif
