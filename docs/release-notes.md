# Release notes

One section per tagged version, oldest first: the feature and bug plans solved since the tag before. Written by
`tools/plan.py` (solve, verdict) when the version drops its `-dev`, never by hand.

## 0.2.0 (2026-12-11)

Features:

* `map-outdoor`: Outdoor regions: heightmap, surface map, placed things, terrain drawing

## 0.3.0 (2026-12-11)

Features:

* `data-tables`: Monster, decor, item and enchantment tables with a validator

## 0.4.0 (2026-12-11)

Features:

* `map-indoor`: Indoor maps: sectors, rooms over rooms, textures, lights, decor

## 0.5.0 (2026-12-11)

Features:

* `first-person-movement`: Party movement with collision on terrain and in indoor maps

## 0.6.0 (2026-12-11)

Features:

* `object-collision`: Collision boxes for placed models and monsters

## 0.7.0 (2026-12-11)

Features:

* `outdoor-lighting`: Sun, sky and distance fog for outdoor maps
* `party-stats`: Party stats: characters, classes, attributes, skills

## 0.8.0 (2026-12-11)

Features:

* `party-ui`: The party bar, portraits and the RPG look of the UI

## 0.9.0 (2026-12-13)

Features:

* `inventory-screen`: Inventory screen and paper doll
* `item-skill-ranks`: Items that need a skill rank to use
* `map-links`: Doors, entrances, building screens and region travel
* `map-movers`: Moving doors and lifts, switches and keys
* `party-create`: Party creation screen
* `portraits`: Character portraits with expressions
* `unidentified-items`: Unidentified items: what they do before identifying

Bugs:

* `movement-unjoined-walls`: The party passes through a wall between sectors that do not join

## 0.10.0 (2026-12-13)

Features:

* `character-stats-page`: Character screen: the Stats page
* `right-click-info`: Info on right-click only, no hover tooltips (MM6-8)

## 0.11.0 (2026-12-13)

Features:

* `dark-character-screen`: Dark character screen: a granite sett grid, dark wood panels

## 0.12.0 (2026-12-13)

Features:

* `character-skills-page`: Character screen: the Skills page
* `forest-flora`: Forest and bog decor models: old oak, birch, spruce, reeds, dead tree

## 0.13.0 (2026-12-13)

Features:

* `village-buildings`: Village building models: log houses, smithy, tavern, granary, barn, well, altar, pier, palisade

## 0.14.0 (2026-12-14)

Features:

* `village-map`: The first region: a village at a forest edge

## 0.15.0 (2026-12-14)

Features:

* `awards-page`: Awards page on the character screen: quests done, promotions, knowledge
* `full-screen-screens`: The character and spellbook screens fill the window above the bar, no 3D view around them
* `inventory-ux`: Inventory: drink a potion on the doll, swap worn gear

## 0.16.0 (2026-12-14)

Features:

* `key-rebind`: Key rebind: A D strafe, X jumps, Space uses, Enter for the turn mode, Q attacks
* `monster-combat`: Monsters that move and fight, and the party fighting them

## 0.17.0 (2026-12-14)

Features:

* `realistic-shadows`: Realistic shadows from the lights and the sun

## 0.18.0 (2026-12-15)

Features:

* `knowledge`: Knowledge: things a character knows, bought for gold, no skill points, listed as awards
* `loading-screen`: Loading screen between party creation and the world
* `skeletal-models`: Skeletal models: rigged meshes in glTF next to MD3
* `time-of-day`: Passage of time: a clock, day and night, sunrise and sunset
* `village-npcs`: Village residents: people behind the doors and their talk
* `village-walkers`: Village walkers: villagers out in the streets

Bugs:

* `fast-loading`: Loading Pagirys takes 24 s: a vsync swap per decor and a slow walk grid

## 0.19.0 (2026-12-15)

Features:

* `calendar`: Calendar and rest: rough time for all, exact dates with the calendar knowledge
* `hud-food-gold`: HUD: food and gold counts above the sundial

## 0.19.1 (2026-12-15)

Bugs:

* `create-screen-resize`: Party creation screen ignores a window resize: drawing stuck bottom-left, hover wrong
* `lithuanian-letters`: Lithuanian letters are skipped in game texts

## 0.20.0 (2026-12-15)

Features:

* `monster-info`: Monster info screen: right-click any monster
* `monster-resistances`: Monster resistances as percentages per damage type, physical included

## 0.21.0 (2026-12-15)

Features:

* `bat-cave`: The bat cave near the first village

## 0.22.0 (2026-12-15)

Features:

* `foraging`: Foraging: mushrooms, berries and herbs picked in the region
* `village-quests`: The first quests: gather, the rats in the granary, the bats

## 0.23.0 (2026-12-16)

Features:

* `magic-normal-spells`: Magic: casting and the normal-rank spells of the elemental and self schools

## 0.24.0 (2026-12-16)

Features:

* `classic-mouse-mode`: Classic mouse mode: right-click on the world shows info, no right-drag look
* `skill-starting-items`: Starting items by the skills picked at creation
* `turn-mode`: Turn mode: Enter stops the world, characters and monsters act in recovery order

## 0.24.1 (2026-12-16)

Bugs:

* `portrait-sex-name`: Party creation: the portrait sets the sex (read-only) and draws a name

## 0.25.0 (2026-12-17)

Features:

* `class-homelands`: Classes: homelands and new names
* `knowledge-per-person`: Knowledge per character, starting knowledge by homeland

## 0.25.1 (2026-12-17)

Bugs:

* `inventory-free-look-pointer`: Inventory has no pointer in free look

## 0.26.0 (2026-12-17)

Features:

* `village-shops`: Village trade: smith, herb woman, tavern

## 0.27.0 (2026-12-17)

Features:

* `foraging-knowledge`: Foraging becomes a knowledge

## 0.28.0 (2026-12-17)

Features:

* `weather-sunlight`: Weather and sunlight: sun glare, drifting clouds

## 0.29.0 (2026-12-17)

Features:

* `rain`: Rain and snow: falling rain, snow in winter

## 0.30.0 (2026-12-17)

Features:

* `animal-pen`: A fenced field with farm animals
* `village-animals`: Village animals and wildlife

## 0.31.0 (2026-12-18)

Features:

* `main-menu`: Main menu: new game, options, exit

## 0.32.0 (2026-12-18)

Features:

* `baltic-faces`: Baltic faces: the default portraits and villagers look Baltic

## 0.33.0 (2026-12-19)

Features:

* `cartography`: Cartography: the map screen only for a party that can read maps
* `map-screen`: Map screen: the current area, as far as the party has seen it
* `village-props`: Village props: a windmill, a stable, flower beds, carts, beer barrels

## 0.34.0 (2026-12-19)

Features:

* `always-run`: Always run setting
* `magic-guilds`: Magic guilds: membership per character

## 0.35.0 (2026-12-19)

Features:

* `invitation-letter`: The duke's letter of invitation: in the packs at the start, readable
* `languages`: Languages: the party talks only with people whose tongue a member speaks

## 0.36.0 (2026-12-20)

Features:

* `save-load`: Save and load: slots, quick save, the first save format

## 0.37.0 (2026-12-21)

Features:

* `alchemy-base`: Alchemy: the empty bottle, five basic colours, potion power, explosions
* `training-hall`: Training hall: levels for gold, skill points, health and mana

Bugs:

* `enchant-weapon-damage`: Weapon enchantments of Fire and of Frost add no damage on a hit

## 0.38.0 (2026-12-21)

Features:

* `letters-runes`: Reading: letters for Christian books and spell books, rune lore for Baltic signs

## 0.39.0 (2026-12-21)

Features:

* `kernave-city`: Kernavė, the duke's city: the second region, north of Pagirys, and its Baltic district

## 0.40.0 (2026-12-21)

Features:

* `duke-castle`: The duke's castle: a timber castle on Kernavė's highest hill fort
* `kernave-duke`: Kernavė's duke: the hall on the hill, Vytenis, the letter handed over

## 0.41.0 (2026-12-21)

Features:

* `germanic-faces`: Germanic faces: portraits for Germanic characters
* `mpfb-hair`: MPFB hair and beards: card hair from the installed packs instead of clay shells
* `slavic-faces`: Slavic faces: portraits for Slavic characters

## 0.42.0 (2026-12-21)

Features:

* `baltic-folk-signs`: Real Baltic folk signs in the rune atlas

## 0.43.0 (2026-12-21)

Features:

* `mpfb-brows-walkers`: MPFB brows and lashes on the portraits, card hair on the walkers

## 0.44.0 (2026-12-21)

Features:

* `identify-monster`: Identify Monster skill: the monster info screen shows what the party knows
* `passive-skills`: Passive misc skills: Bodybuilding, Meditation, Learning, Armsmaster
* `repair-skill`: Broken items and the Repair skill
* `talk-tiles-fit`: Talk tiles that fit: wide tiles and paging

## 0.45.0 (2026-12-22)

Features:

* `self-runes`: Rune stones for the normal spirit, mind and body spells
* `skill-teachers`: Skill teachers: a new skill (none to normal) learned from its trade's teacher
* `weapon-oils`: Weapon oils: a dark mix on a weapon, extra damage of its element for a while

## 0.46.0 (2026-12-22)

Features:

* `action-sounds`: In-game action sounds: drinking, learning a spell, mixing a potion and more
* `animal-click-no-attack`: Clicking a village animal does not attack it: animals cannot talk
* `cave-doors`: Cave entrance and exit models: a wooden door in the rock
* `creation-fixed-skills-label`: Character creation: no "(the class's)" after the class skills
* `credits`: Credits page in the main menu
* `foldable-items`: Foldable items: a folded picture in the grid, the full one on the doll
* `free-shot`: Free shot: a bow with no target shoots straight, at the pointer in free look
* `graphics-options`: Options tabs: a Graphics tab for the display and quality settings
* `item-info-box`: Classic item info box: picture left, gold title, Type, numbers, description, Value
* `living-portraits`: Living portraits: blinks, glances and yawns at random
* `talk-tile-icons`: Talk tile icons: quest and coin, paid tiles with price and state
* `ui-scale`: UI scale option: the party bar and the screens larger or smaller
* `world-map`: World map beyond a single area

## 0.47.0 (2026-12-22)

Features:

* `bog-dead`: The bog's dead: the first undead, in Raganu raistas
* `pagan-town`: Medvėgalis, a pagan hill-fort town: the Baltic stop of the duke's errand
* `peoples-houses`: Germanic and Slavic houses and a wooden church: models of the other peoples
* `rank-trainers`: Rank trainers: expert, master and grandmaster taught for gold

Bugs:

* `q-skips-archers`: Q stops at a character without a bow, the next archer never shoots

## 0.48.0 (2026-12-22)

Features:

* `alchemy-elements`: Alchemy: the element essences, their white and dark mixes, timed resistances
* `coach`: The coach: stables ride between regions
* `guild-houses`: Guild houses of water, earth, body, spirit and mind
* `kernave-districts`: Kernavė's Germanic and Slavic districts

Bugs:

* `spells-through-walls`: Spell bolts and sparks fly through hills and indoor walls

## 0.48.1 (2026-12-22)

Bugs:

* `identify-no-hint`: An item you cannot identify does not say what it takes

## 0.49.0 (2026-12-22)

Features:

* `church-temple`: Church and temple: healing and donations
* `kernave-guilds`: Kernavė's seven magic guilds, with a highest rank
* `party-conditions`: Monsters cause conditions on characters, and what each condition does
* `spell-scrolls`: Spell scrolls: a spell cast once from an item, by anyone

Bugs:

* `free-look-screen-turn`: Free look: the mouse turns the view under the open inventory or spellbook

## 0.50.0 (2026-12-23)

Features:

* `coach-medvegalis`: The coach between Kernavė and Medvėgalis; Kernavė's fares 20 gold a day
* `coach-schedules`: Coach schedules: the day of the week decides where the coach goes
* `crossbow-skill`: Crossbow: a skill of its own, crossbows, the Hunter's path bonus, no more slings
* `fort-guards`: Ąžuolkalnis: a guard on patrol, an archer, a tent, an archery target
* `kernave-shops`: Kernavė's shops and townsfolk: tavern and inn, market, smith
* `leitis-gear`: Leitis gear: the duke's guards' armour, shield, helm and spear
* `leitis-guards`: Leitis: the duke's castle guards
* `magic-shop`: Magic shop: scrolls and rune sticks, rings, amulets, belts, boots, cloaks, some enchanted
* `mipmap-audit`: Mipmaps: every texture drawn in the 3D world mipmapped, measured
* `monster-loot`: Monster loot: items and enchanted items from corpses
* `pagan-shops`: Medvėgalis' shops and villagers
* `quest-deliver`: Quests: a deliver goal, a needs chain and an advance
* `tavern-bed`: A bed at the tavern: rest the night for gold, no food
* `tier3-perks`: Third tier perks: Paladin magic, skill bonuses
* `travel-locks`: Travel not offered until it is granted: the way to the fort
* `village-guards`: Village guards: Baltic hunters with bow, axe and fur
* `weak-half-damage`: A weak character does half damage, spells too
* `weekdays`: Weekdays: seven named days

Bugs:

* `free-look-load-pointer`: A save made in free look loads without the mouse captured
* `house-text-overflow`: A long talk text runs out of its box over the tiles in houses

## 0.51.0 (2026-12-23)

Features:

* `pagan-chief`: Medvėgalis' chief and sanctuary: Skirmantas, the krivis

## 0.52.0 (2026-12-23)

Features:

* `bog-cave`: The bog cave: the dead's lair under Raganu raistas, the Fighter's proof of bravery
* `order-castle`: The Order's red-brick castle: the first stone castle model set
* `slavic-kremlin`: The wooden kremlin: rampart, log wall, towers, terem, onion-domed church
* `stone-church`: A stone church model for the Order's lands

Bugs:

* `skin-buffer-stall`: Skinned models: the frame waits 4 to 5 ms, maybe on the shared joint buffer

## 0.53.0 (2026-12-23)

Features:

* `reputation`: Reputation with the faction a region belongs to

## 0.54.0 (2026-12-26)

Features:

* `alchemy-grey`: Alchemy: the grey potion and regeneration over time
* `alchemy-master`: Alchemy: master potions (attack, damage, armour) and hardening an item
* `animal-models`: Animal models from a ready-made set: a trial with the wolf and the cow
* `animal-sounds`: Animal sounds: the farm, the birds, the forest
* `banya`: The bathhouse: rest and healing for gold
* `belozersk-town-life`: Belozersk: boats, the scales, guards at the kremlin, yards with fences
* `building-detail-textures`: Tiling detail textures on buildings: crisp walls from close by
* `building-normal-maps`: Normal maps for buildings, near the party only
* `dukes-errand`: The duke's errand: letters to three lords, the land grant as the reward
* `dungeon-chests`: Chests in the dungeons
* `errand-gifts`: The errand's gifts: the chief's favour, amber, the sable fur
* `fall-damage`: A long fall hurts
* `fire-proving-grounds`: The fire proving grounds: a dungeon in Pagirys, the Proof of fire
* `grove-temple`: Pagirys: the oak temple in the sacred grove, healing, donations, skills
* `hirelings`: Hired help: two hirelings with profession bonuses, quest followers
* `hud-icons-rendered`: HUD icons for food and gold, rendered in 3D
* `kernave-north-wall`: Kernavė: the palisade closed round the north, a north gate, what it encloses
* `laumkiemis-yard`: Laumkiemis: roads that arrive, whole fences, boats and horses
* `light-path-resistances`: Flat resistances of the Light path
* `magic-expert`: Magic: the expert-rank spells, those on effects the game has
* `magic-expert-effects`: Magic: the expert spells that bring a new effect
* `magic-master`: Magic: the master-rank spells of fire, air, water and earth
* `magic-master-self`: Magic: the master-rank spells of spirit, mind and body
* `mail-armour-item`: A mail hauberk: one armour item per armour skill
* `map-music`: Music: one soundtrack per map, free medieval, Baltic, Slavic and dungeon tracks
* `medvegalis-fort-life`: Medvėgalis: the bailey's wall closed with a gate, warriors on the fort, a lived-in green
* `monk-walker`: Monks of the Order walk Ritterburg, by the church
* `monster-conditions`: Monster conditions: slowed, stunned, held, frightened, calmed
* `monster-spells`: Monster spells, against the party's resistances
* `morning-mist`: Morning mist: low mist in valleys and over water at dawn
* `nature-ambience`: Ambient nature sounds: wind, birdsong, water, night, by place and hour
* `night-lights`: Lights of the night: the party's light, lit windows, the fire altar
* `order-commander`: Ritterburg's commander and people: Konrad von Wolfsee, a crusader; a monk
* `order-shops`: Ritterburg's shops: church, bookseller, inn, merchant, armourer
* `order-town`: Ritterburg, an Order town: the Christian stop of the duke's errand
* `orthodox-priest-walker`: An Orthodox priest walks Belozersk, by the cerkvė
* `peoples-outbuildings`: Stables, barns and storehouses of the Germanic and Slavic towns, a second house shape
* `pirtis`: The pirtis: the Baltic bathhouse in Kernavė and Medvėgalis
* `promotion-quests`: Second-tier promotion: a quest per class
* `repair-identify-in-use`: Work for Repair and Identify item
* `ritterburg-quarters`: Ritterburg: a market, a craftsmen's lane, gardens and a tithe yard
* `skill-trainers`: Teachers for every rank a class can reach
* `slavic-prince`: Belozersk's prince and people: Mstislav, the boyar
* `slavic-shops`: Belozersk's market, tavern, smith and church
* `slavic-town`: Belozersk, a Slavic prince's town: the Slavic stop of the duke's errand
* `town-horses`: Horses and a covered wagon at the stables
* `town-props`: Market stalls, hanging signs, boats and the prince's scales
* `traps-secret-doors`: Traps and secret doors: perception and disarm traps get their use
* `vaidila-walker`: A vaidila, the Baltic priest, walks the sacred grove
* `water-walk`: Water Walk: the party walks over deep water
* `weapon-armour-ranks`: What the ranks of the weapon and armour skills do
* `windmill-sails`: Windmill sails turn
* `wolves`: Wolves: the first monster of this world's forests

Bugs:

* `building-black-faces`: Black faces on the terem, one wood for two on the church
* `creatures-fences`: Animals, walkers and monsters pass fences or push at them
* `door-prompt-names`: The prompt at a door names the building, not its id
* `quest-goods-sold-out`: Shops never restock: the errand's gifts can sell out
* `talk-tiles-order`: Talk tiles: quests first, then services, then topics
* `women-headdress`: Headscarves look like helmets, the Germanic veil has holes, the Slavic collar is a blob

## 0.55.0 (2026-12-26)

Features:

* `animals-fight-back`: Animals fight back while at half health or more, then flee
* `archer-practice`: The fort archer shoots at his target
* `building-screen`: The building screen: a picture of the inside, an action bar on the right
* `cows-from-set`: The cows of the maps take the new cow model
* `house-looks`: Houses new and old: fresh wood, fresh paint, weathered wood, flaked paint for every people
* `monsters-fight-monsters`: Monsters can attack other monsters

## 0.56.0 (2026-12-26)

Features:

* `bull`: A bull beside the cows
* `forest-wildlife`: Forest wildlife: deer, stags and foxes
* `wolves-hunt-deer`: Wolves hunt deer, where the party can see it

Bugs:

* `kill-experience-minimum`: A kill gives everyone its full experience, never divided, at least 1

## 0.57.0 (2026-12-27)

Features:

* `building-pictures`: Pictures of the insides: every trade, church, guild and hall its own

Bugs:

* `sun-glare-stall`: Looking at a low sun halts the CPU until the GPU is done

## 0.58.0 (2026-12-27)

Features:

* `map-stages`: Map content that follows the story: plots, scaffolds, buildings that burn

## 0.59.0 (2026-12-28)

Features:

* `magic-master-teachers`: The master and grandmaster teachers of magic, one on each path
* `monster-time-of-day`: Monsters stronger or weaker by the time of day
* `nykstukai`: The nykštukai: the little people of the abandoned fort
* `path-choice`: The path choice: the party's Christian or Pagan path and what it gates
* `tavern-food-days`: Tavern food: filled up to the tavern's days, never stacked
* `vilkakalnis-region`: Vilkakalnis: the region, the burnt village and the fort full of nykštukai

Bugs:

* `kernave-castle-ramp`: Kernavė: the ramp to the duke's castle is too steep to walk at its top
* `vilkakalnis-floating-ruins`: Vilkakalnis: burnt ruins stand half in the air on slopes

## 0.60.0 (2026-12-28)

Features:

* `bandits-thieves`: Bandits and thieves: the first human enemies
* `food-as-days`: Food counts days, a rest costs by the place
* `fort-steward`: The steward, the folded tent and the first camp
* `proofs-giver`: The four proofs' giver moves to the temple in Kernavė
* `region-monster-reset`: A region's monsters come back every two years
* `vilkakalnis-mine`: The old mine under Vilkakalnis: sky-iron, black wire and the scouts' trail

## 0.61.0 (2026-12-28)

Features:

* `bandit-camp`: The bandit camp in Pagirys: the first lair
* `chest-screen`: A chest opens to its inside: the party picks what to take
* `fort-church`: The fort's church: the Order's investment, the Missionary's promotion to Cleric
* `lesson-prices`: Prices of memberships, knowledge and new skills
* `monthly-bounties`: The month's bounty: a monster to kill, paid by the elder or the steward
* `training-tent`: Laumkiemis's training tent in the hill fort
* `village-horde`: Vilkakalnis village full of nykštukai; the old mine's name; the four proofs' reputation

Bugs:

* `gate-tower-gaps`: Sky shows under the towers of the hill fort's gate

## 0.62.0 (2026-12-29)

Features:

* `region-borders`: Land past a region's edge: no cliff, the travel prompt comes sooner

## 0.63.1 (2026-12-30)

Features:

* `armsmaster-melee`: Armsmaster helps melee weapons only
* `bandit-lair`: The bandit lair near Medvėgalis: the ransomed daughter
* `fort-buildings`: The fort's buildings: plots, common craftsmen, prosperity and taxes
* `sword-types`: Sword types: nine swords, eight two-handed swords

Bugs:

* `guards-fight-alone`: Anybody of a town attacked fights alone, and it costs no reputation

## 0.64.0 (2026-12-30)

Features:

* `hud-spellbook-rendered`: HUD spellbook button: a book and a rune stone, rendered in 3D
* `mace-types`: Mace types: nine maces, from the crude mace to the bulava
* `rune-stone-looks`: Rune stone looks by rank: rendered stones, more signs the higher the rank
* `saturn-signs`: The link to Saturn opens: signs before the raid
* `skill-info-box`: Skill info box: name, description, what each rank does, bonus (MM8's layout)
* `spell-book-looks`: Spell book looks: rendered books, richer the higher the rank

## 0.65.0 (2026-12-31)

Features:

* `dagger-types`: Dagger types: seven daggers, from the kitchen knife to the damask dagger

## 0.66.0 (2026-12-31)

Features:

* `axe-types`: Axe types: nine axes, eight two-handed axes, halberds and poleaxes among them

## 0.67.0 (2026-12-31)

Features:

* `rune-stick-looks`: Rune stick looks: rendered sticks, each school its own wood
* `spear-types`: Spear types: ten spears, pitchforks and tridents among them
* `spell-scroll-looks`: Spell scroll looks: rendered scrolls, richer the higher the rank
* `staff-types`: Staff types: six staves, from the hazel branch to the amber staff

## 0.68.0 (2027-01-02)

Features:

* `family-easter-egg`: Easter egg: a father and two sons by the lake
* `lords-vassals-text`: The lords' words: the duke's letters please them, and nobody says what is in them
* `lore-audit`: Lore audit: the duke's peace, his vassals, Ancient magic
* `map-items`: Map items: apples from the trees, a fisherman's fish, lucky horseshoes by the coach
* `minimap-zoom`: Minimap zoom: a magnifying glass with + and -, for a party with cartography
* `party-notes`: Notes: the quest log, the mixes that worked, the trainers met
* `spellbook-button-wider`: The spellbook button twice as wide

## 0.69.0 (2027-01-02)

Features:

* `villager-hands`: Villagers' and guards' hands with fingers, a knife in an attacking villager's

## 0.70.0 (2027-01-02)

Features:

* `far-sight-dot-colours`: Far Sight: dots by colour for friends, enemies, the dead, items, traps and chests
* `travel-training-heal`: Travel and training heal the party; a fed journey cures weakness
