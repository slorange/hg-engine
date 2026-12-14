#ifndef CONFIG_H
#define CONFIG_H

#define GEN_CHAMPIONS 99

#ifdef DEBUG_BATTLE_SCENARIOS
#define GEN_LATEST GEN_CHAMPIONS
#else
#define GEN_LATEST 9
#endif

// APPLY_ANTIPIRACY will apply the typical anti-piracy code changes to your ROM automatically so that the game runs well on hardware (TWLmenu and R4 are both tested)
// comment out the lines if you do not want anti-piracy to be applied to your ROM
#define APPLY_ANTIPIRACY

// FAIRY_TYPE_IMPLEMENTED should be used if you want to implement the fairy type and overwrite type 9 in this project
// set FAIRY_TYPE_IMPLEMENTED to 0 if you do not want this to happen
#define FAIRY_TYPE_IMPLEMENTED 1

// TYPE_EFFECTIVENESS_GEN defines the type chart interactions you would like to use.
// Defining this as "5" or lower will revert Steel to resisting Ghost- and Dark-type moves.
// Type chart changes prior to Gen 4 (e.g. Gen 1) are not included.
#define TYPE_EFFECTIVENESS_GEN GEN_LATEST

// ALLOW_SAVE_CHANGES will allow save file field expansions for full feature implementation, but will break compatibility with PKHeX
// commenting out this define will disable kyurem's forme change method and keep saves compatible with pkhex
#define ALLOW_SAVE_CHANGES

// All outdoor Center doors share Route 32's interior; origin survives saving.
#define SHARED_POKEMON_CENTER

// CRY_PSEUDOBANK_START defines the first pseudobank to be used as cries in the sdat.  cries are loaded differently to save on RAM space
#define CRY_PSEUDOBANK_START 778

// EXPERIENCE_FORMULA_GEN defines the experience formula you would like to use.  Gens 5, 7, and 8 consider the difference between the attacker's level and the fainted's level to scale the experience gained.
// i.e. defining this as "5", "7", or "8" would use a scaled formula, whereas "6" and others would use the default formula.  There is a multiplier of 255 / 390 to not artificially inflate the experience given as well with higher base experience.
#define EXPERIENCE_FORMULA_GEN GEN_LATEST

// HIDDEN_ABILITIES defines whether or not Pokémon with their hidden ability bit set will receive their hidden abilities when being generated/changing form in battle.
// commenting this line out essentially disables hidden abilities to maintain default behavior, while leaving this as-is will introduce hidden abilities and all of their handling.
// just need to set the HIDDEN_ABILITIES_FLAG from the save and then every mon should be generated with its hidden ability until the flag is cleared from another script
#define HIDDEN_ABILITIES
#define HIDDEN_ABILITIES_FLAG          2600
#define HIDDEN_ABILITIES_STARTERS_FLAG 2601

// MEGA_EVOLUTIONS defines whether or not Pokémon that are able to mega evolve will be able to do so.
// commenting this line out essentially disables mega evolutions and maintains default behavior with respect to them.  leaving this as-is will introduce mega evolutions when applied to the game.
// #define MEGA_EVOLUTIONS

// PRIMAL_REVERSION defines whether or not Kyogre and Groudon, when holding their orbs, will be able to change form when sent out in battle.
// commenting this line out essentially disables primal reversion.  leaving this as-is will introduce primal reversions when applied to the game.
// #define PRIMAL_REVERSION

// Compile-time switches for the existing battle mechanic support.
#define IMPLEMENT_Z_MOVES 0
#define IMPLEMENT_DYNAMAX 0 // Includes Max Moves and shared Gigantamax mechanics.
#define IMPLEMENT_TERASTALLIZATION 0

// ITEM_POCKET_EXPANSION defines whether or not item pockets will be given extra slots in the save in order to provide space for new items that are implemented
// commenting this line out will prevent the item pockets from being expanded for the new items
#define ITEM_POCKET_EXPANSION

// IMPLEMENT_BDHCAM_ROUTINE defines whether or not the BDHCam routine (by Mikelan) will be built into the ROM.  this is necessary to get it shiftable because DSPRE writes it to a fixed location
// uncommenting this line will include it in your ROM
#define IMPLEMENT_BDHCAM_ROUTINE

// IMPLEMENT_TRANSPARENT_TEXTBOXES should be used if you want to implement transparent textboxes
// uncommenting this line out will enable transparent textboxes
// #define IMPLEMENT_TRANSPARENT_TEXTBOXES

// IMPLEMENT_WILD_DOUBLE_BATTLES defines whether or not grass tiles will have a 10% chance of starting a wild double battle
// commenting this line out disables wild double battles entirely
// NOTE:  wild double battles are currently unstable and broken.  i would not use them at this time.  see this issue for updates on this problem: https://github.com/BluRosie/hg-engine/issues/86
// #define IMPLEMENT_WILD_DOUBLE_BATTLES

// IMPLEMENT_CAPTURE_EXPERIENCE defines whether or not capturing wild pokemon will net experience
// commenting this line out disables capture experience
#define IMPLEMENT_CAPTURE_EXPERIENCE

// IMPLEMENT_CRITICAL_CAPTURE defines whether or not throwing a poké ball has a certain percent chance of a guaranteed capture called a critical throw
// commenting this line out disables critical captures
// #define IMPLEMENT_CRITICAL_CAPTURE

// if critical capture generation is 9 or above, then the critical capture animation will be triggered if the mon is going to be caught and has already been caught.
// this will also make the critical capture species only count the regional dex species.
#define CRITICAL_CAPTURE_GENERATION GEN_LATEST

// IMPLEMENT_NEW_EV_IV_VIEWER defines whether or not pressing L, R, or Select in the pokémon summaries will display EV's, IV's, or the raw stat
// commenting this line out disables the building of the new EV/IV viewing system
#define IMPLEMENT_NEW_EV_IV_VIEWER

// IMPLEMENT_LEVEL_CAP enforces Battle-2 badge caps via GetLevelCap() (10 + 4×badges, 80 at 16; 100 after Hall of Fame / gameClear).
// UNCAP_CANDIES_FROM_LEVEL_CAP lets Rare Candies raise level above the badge cap (EXP still stops at cap).
// ALLOW_LEVEL_CAP_EVOLVE lets Rare Candy on a mon exactly at cap trigger level-up evolutions (e.g. evolve-at-32 while capped at 32).
#define IMPLEMENT_LEVEL_CAP
#define UNCAP_CANDIES_FROM_LEVEL_CAP
// #define ALLOW_LEVEL_CAP_EVOLVE

// System flags that need to be enabled for the player to use the gimmick. If you want to change them, remember to change them in flags.s as well for consistency
#define FLAG_MEGA_EVOLUTION_ENABLED  2518
#define FLAG_Z_MOVE_ENABLED          2519
#define FLAG_DYNAMAX_ENABLED         2520
#define FLAG_TERASTALIZATION_ENABLED 2521

// UPDATE_OVERWORLD_POISON will remove overworld poison if enabled
// comment the line out below to retain overworld poison
#define UPDATE_OVERWORLD_POISON

// DISABLE_END_OF_TURN_WEATHER_MESSAGE removes the weather messages at the end of the turn.  instead the bottom screen icon can be used
// uncomment the line out to get this functionality
// #define DISABLE_END_OF_TURN_WEATHER_MESSAGE

// IMPLEMENT_SEASONS currently implements season mechanics. Used for changing forms of Deerling and Sawsbuck.
// Comment the line out to disable this functionality (Gen 6+)
#define IMPLEMENT_SEASONS
// #define IMPLEMENT_SEASONS

// IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS allows wild species to appear with different forms if it has multiple forms.
// Normally you will use monwithform, encounterwithform, headbuttencounterwithform to specify different forms (similar to Gen 5+)
// Uncomment this line to enable this functionality
// #define IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS

// Some forms only exist in their debut games, with accompying mechanics. IMPLEMENT_GONE_SPECIES_MECHANICS lets these forms' mechanics coexist with the latest mechanics. Examples include Noble Pokémon
#define IMPLEMENT_DEXIT_FORMS_MECHANICS

// EXPAND_PC_BOXES will expand the amount of pc boxes if enabled to 30
// comment out the line below to keep the max at 18
#define EXPAND_PC_BOXES

// SHINY_ODDS: actual odds are SHINY_ODDS / 65536 (512 => 1/128; vanilla was 8 => ~1/8192)
// note that changing this still has no chance of spawning shiny mons in for trainers like the tutorial's method does
// this will change existing mons too!  if you want to change the odds of wild mons only, you will have to add a certain amount of pid rerolls to the AddWildPartyPokemon routine
#define SHINY_ODDS 512

// FRIENDSHIP_EVOLUTION_THRESHOLD defines the amount of friendship needed to evolve mons with friendship-related evolutions
// modern generations have this value at 160, older ones at 220.  still max out at 255
#define FRIENDSHIP_EVOLUTION_THRESHOLD 160

// Friendship grants additional bonuses.
// Comment out the line below to revert back to Gen 5- behaviour
// #define FRIENDSHIP_EFFECTS

// RESTORE_ITEMS_AT_BATTLE_END will restore held items that are single-use at the end of battle (Gen 9),
// including berries. Comment out to revert to Gen 8- behavior (held items not renewed after battle).
#define RESTORE_ITEMS_AT_BATTLE_END

// When defined, Thief/Covet/swap loot is sent to the bag only after wild battles (not trainer).
// Comment out to allow bagging those items after trainer battles too.
#define BATTLE_END_BAG_STOLEN_HELD_ITEMS_WILD_ONLY

// HEAL_AFTER_BATTLE fully restores the player's party (HP, PP, status) when any battle ends
// comment out the line below to revert to vanilla attrition
#define HEAL_AFTER_BATTLE

// FULL_PARTY_EXP_SHARE gives every non-fainted party member the full battle EXP amount (not split)
// comment out the line below to revert to vanilla EXP distribution
#define FULL_PARTY_EXP_SHARE

// TRAINER_LEVEL_SCALING remaps trainer party levels to the badge-tier band
// cap = 10 + 4 * badges (max 70 at 15 badges, 80 at 16); trainer levels random in [cap-4, cap]
// comment out the line below to revert to vanilla fixed trainer levels
#define TRAINER_LEVEL_SCALING

// TRAINER_LEVEL_APPROPRIATE_MOVES assigns last four level-up moves at scaled level
// uses InitBoxMonMoveset (same as wild); requires TRAINER_LEVEL_SCALING
#define TRAINER_LEVEL_APPROPRIATE_MOVES

// TRAINER_SPECIES_STAGE_ADJUST downgrades/upgrades species to match scaled level
// (level-up chains + synthetic trade/stone edges); requires TRAINER_LEVEL_SCALING
#define TRAINER_SPECIES_STAGE_ADJUST

// Generate opponent species from the Wandering Heart dex. Requires trainer scaling and stage adjustment.
#define TRAINER_RANDOM_SPECIES

// STRONGER_TRAINER_CAP_LEVEL sets stronger trainers to the badge level cap exactly.
// Requires TRAINER_LEVEL_SCALING. Ordinary trainers use the [cap-4, cap] band.
#define STRONGER_TRAINER_CAP_LEVEL

// IMPLEMENT_WILD_DISTANCE_LEVEL_CAPS replaces vanilla wild encounter levels with
// distance-from-start-city caps precomputed from scripts/dev/Route Levels/.
#define IMPLEMENT_WILD_DISTANCE_LEVEL_CAPS

// Wild holds: species table 65/15/20 (Compound Eyes 70/30/0). If still empty, 50% fallback
// hold (100% with Compound Eyes); that hold is 50% World-7 berry / 50% Apricorn.
#define IMPLEMENT_WILD_BERRY_HOLD

// Per-save wild ecology on first Mom intro (Future-5 PoC). Generation only; encounters not wired yet.
#define IMPLEMENT_ECOLOGY_GENERATION

// DEBUG_WILD_LEVEL_CAP_EXACT sets wild level to the distance cap exactly (route testing).
// Comment out for random levels in [WILD_LEVEL_CAP_MIN, cap].
// #define DEBUG_WILD_LEVEL_CAP_EXACT

// AI_CAN_GRAB_ITEMS allows to use Trick, Switcheroo, (Thief still todo) on the Player and actually grab items. This can result in lost items.
#define AI_CAN_GRAB_ITEMS

// PROTEAN_GENERATION defines the behavior that Protean should exhibit, where it either changes type every move (<=8) or changes type once per appearance in battle (>=9)
#define PROTEAN_GENERATION GEN_LATEST

// BATTLE_BOND_GENERATION defines the behavior that Battle Bond should exhibit, where it either changes Greninja's Form to Ash-Greninja (<=8) or it raises Atk, Spatk, Speed once per battle (>=9)
#define BATTLE_BOND_GENERATION GEN_LATEST

// CORROSIVE_GAS_IMPLIED_BEHAVIOUR defines the behavior that Corrosive Gas should exhibit, where it either does it does not affect a Kyogre, a Groudon, or species holding their respective Mega Stones to not lose their Blue Orb, Red Orb, and Mega Stones respectively (TRUE), or affects species in the above cases (FALSE).
#define CORROSIVE_GAS_IMPLIED_BEHAVIOUR TRUE

// SNOW_WARNING_GENERATION controls whether to summon Snow or Hail when the ability is activated.
// 9 or above: Snow
// Otherwise: Hail
#define SNOW_WARNING_GENERATION 8

// IMPLEMENT_REUSABLE_REPELS defines whether or not a prompt to use another repel automatically appears upon the previous repel being used up
#define IMPLEMENT_REUSABLE_REPELS

// UPDATE_VITAMIN_EV_CAPS changes the cap on the vitamins from 100 to 252 per recent generations
#define UPDATE_VITAMIN_EV_CAPS

// DISABLE_ITEMS_IN_TRAINER_BATTLE will disable the usage of items in trainer battles. This is also true for the AI.
#define DISABLE_ITEMS_IN_TRAINER_BATTLE

// REUSABLE_TMS will make TMs infinite and hide the quantity number.
//#define REUSABLE_TMS

// DELETABLE_HMS lets an HM move be replaced when a Pokémon learns a new move.
// HM items stay in the bag. PartyMenu_LearnMoveToSlot only consumes TMs and TRs.
#define DELETABLE_HMS

// MART_EXPANSION allows for adding and modifying items to the mart inventories
#define MART_EXPANSION

// POKEATHLON_EXPANSION allows for adding and modifying items to the Pokéathlon shop inventories
// #define POKEATHLON_SHOP_EXPANSION

// STATIC_HP_BAR updates the HP bar to increase/decrease at a fixed rate like later generations
#define STATIC_HP_BAR

// UPDATED_MACHINE_MOVE_LABELS modernizes bag label rendering for machine moves (TMs, HMs, and TRs)
// to more closely match later generations. Note that disabling this will break TMs > 99 rendering in the bag
// Comment out the line below to disable this feature
#define UPDATE_MACHINE_MOVE_LABELS

// Configs the ball capture ratio. 4 emulates the behaviour in HeartGold. However, due to the modernization of
// the capture formula, it is only an estimate. Some are left as 4 to be less disruptive. Use GEN_LATEST for vanilla behaviour
#define NEST_BALL_GENERATION   GEN_LATEST
#define NET_BALL_GENERATION    GEN_LATEST
#define REPEAT_BALL_GENERATION GEN_LATEST
#define TIMER_BALL_GENERATION  GEN_LATEST
#define DUSK_BALL_GENERATION   GEN_LATEST
#define QUICK_BALL_GENERATION  GEN_LATEST
#define SAFARI_BALL_GENERATION 4
#define LURE_BALL_GENERATION   4
#define SPORT_BALL_GENERATION  4
#define MOON_BALL_GENERATION   GEN_LATEST

// If caught, the Pokémon's friendship is set to 200 in Generations II through VII, or 150 in Generation VIII onwards.
#define FRIEND_BALL_GENERATION GEN_LATEST

// THUNDER_STORM_WEATHER_ELECTRIC_TERRAIN makes the Thunder & Storm map header weathers set permanent
// Electric Terrain (and rain) in battle
// #define THUNDER_STORM_WEATHER_ELECTRIC_TERRAIN

// FOG_SETS_MISTY_TERRAIN makes the Fog map header weather set permanent Misty Terrain in battle
// #define FOG_WEATHER_MISTY_TERRAIN

// NATURAL_GIFT_POWER_GEN defines the power of Natural Gift based on generation. Gen 6 or higher are modernized values.
#define NATURAL_GIFT_POWER_GEN GEN_LATEST

// BLOCK_LEARNING_UNIMPLEMENTED_MOVES prevents learning moves that are not implemented
// based on the move having FLAG_UNUSABLE_UNIMPLEMENTED
#define BLOCK_LEARNING_UNIMPLEMENTED_MOVES

// VANILLA_PARADOX_BOOSTER_ENERGY_BEHAVIOUR makes the Paradox Booster item behave as it does in vanilla, where the
// DLC paradox forms can have Booster Energy tricked onto them.
// Further info: vxtwitter.com/DaWoblefet/status/1737659599480565762
// Comment out this define so all Paradox forms behave the same vis a vis Booster Energy
#define VANILLA_PARADOX_BOOSTER_ENERGY_BEHAVIOUR

// VANILLA_MYTHICALS disallows non vanilla mythical pokemon to be treated as mythical
// Vanilla behaviour adds shiiontic as a mythical more info here: https://xcancel.com/Sibuna_Switch/status/1613414136079323137
// if VANILLA_MYTHICALS is not defined, but you can change that in the EXTRA_MYTHICALS macro if you want to
// add or remove mythicals as you see fit
#define VANILLA_MYTHICALS

// DISABLE_CRITICAL_HP_WARNING should be used if you want to disable the warning whenever your pokemon is at critical health
// comment out this line if you do not want this to happen
#define DISABLE_CRITICAL_HP_WARNING

// UNSEEN_FIST_GENERATION defines the behavior that Unseen Fist should exhibit, where it either completely ignores Protect (<=8) or deals 0.25x Damage (>=9)
#define UNSEEN_FIST_GENERATION GEN_CHAMPIONS

// PREVENT_SELECTING_BERRY_PREREQUISITE_MOVES_GENERATION actiavtes the struggle check for Belch/Stuff Cheeks in Generations before Champions
#define PREVENT_SELECTING_BERRY_PREREQUISITE_MOVES_GENERATION GEN_LATEST

// ENTIRE_PARTY_AFFECTS_ROCK_SMASH causes the abilities of all party Pokemon to influence the odds of getting an item from breaking rocks, rather than just the following Pokemon.
// #define ENTIRE_PARTY_AFFECTS_ROCK_SMASH

// SKIP_TUTORIAL_INFO will skip the tutorial when starting a new game and go straight to Professor Oak greeting you.
// uncomment the line out to get this functionality
#define SKIP_TUTORIAL_INFO

// OPENWORLD_STORY_SKIP_AND_STARTING_ITEMS: Mom intro grants (Pass, Ticket, Berry Pots, …) plus
// openworld_story_skip_flags.inc on new saves; gates start-city / train / Mahogany OnLoad patchers.
#define OPENWORLD_STORY_SKIP_AND_STARTING_ITEMS

// OPENWORLD_TESTING_GRANTS enables dev-only extras while prototyping (e.g. 100 Rare Candies + all HMs from Mom).
// Disable before builds for others or any release candidate.
#define OPENWORLD_TESTING_GRANTS

// Optional dev bisect: Mom sets pret story flags in [START, END] (throwaway saves). See HACK-NOTES.
// #define OPENWORLD_STORY_FLAG_SWEEP
// #define OPENWORLD_STORY_FLAG_SWEEP_START 100
// #define OPENWORLD_STORY_FLAG_SWEEP_END   399

// GYM_BADGE_COUNT_FIELD_REWARDS grants HMs / field unlocks from Gym Leaders by total badge count.
#define GYM_BADGE_COUNT_FIELD_REWARDS

// OPENWORLD_FIELD_MOVES_NO_BADGE_GATE skips vanilla per-Gym badge checks when using HMs
// from the party menu, shared obstacle scripts, and A-button Surf shore interactions.
// Other map/story gates (Flash caves, etc.) are unchanged.
#define OPENWORLD_FIELD_MOVES_NO_BADGE_GATE

// OPENWORLD_FLY_MAP: full Kanto scroll on Fly/town map + cross-region fly spots (flypoint flags unchanged).
#define OPENWORLD_FLY_MAP


// IMPLEMENT_ACCELERATED_GAME_CLOCK: 30 real minutes = one in-game day (48 game seconds per real second).
// Real DS RTC remains the input; GF_RTC hooks scale time-of-day for field play. See HACK-NOTES.
#define IMPLEMENT_ACCELERATED_GAME_CLOCK
#define GAME_CLOCK_GAME_SECONDS_PER_REAL_SECOND 48
#define GAME_CLOCK_REAL_SECONDS_PER_GAME_DAY   1800

// Daycare playtesting: award IV points and produce eligible eggs every three gameplay seconds.
// #define DAYCARE_FAST_TEST
#define DAYCARE_FAST_TEST_SECONDS 3u

// Training Camp playtesting: award one EV per gameplay second.
// #define EV_CAMP_FAST_TEST

// Champions-specific move configurations. Set to 0 to use Scarlet/Violet values.
#define CHAMPIONS_POWER_CHANGES         1
#define CHAMPIONS_TYPE_CHANGES          1
#define CHAMPIONS_ACC_CHANGES           1
#define CHAMPIONS_PP_CHANGES            0
#define CHAMPIONS_EFFECT_CHANCE_CHANGES 1

// EXPAND_TRAINER_PRIZE_MONEY allows for additional trainers to have prize money associated.
// Enable if you add new trainer classes or want to edit existing prize money ratios.
// Refer to src/battle/trainermoney.c (battle overlay 130)
#define EXPAND_TRAINER_PRIZE_MONEY

// EXPAND_TRAINER_GENDER_TABLE allows for adding/editing trainer genders.
// Enable if you add new trainer classes or want to edit existing trainer genders.
// Refer to src/pokemon.c
#define EXPAND_TRAINER_GENDER_TABLE

// EXPAND_MUSIC_TABLES allows for changing or expanding music tables.
// Refer to src/music_tables.c
#define EXPAND_MUSIC_TABLES

// EXPAND_ROAMERS allows for changing or expanding roamers.
// Refer to src/field_roamer.c
#define EXPAND_ROAMERS

// PLAY_MON_VICTORY_POSE enables the victory pose for Pokémon when fainting an opponent.
// Comment out this define if you want to disable this feature.
// #define PLAY_MON_VICTORY_POSE

// Fishing Rod guru progression: unique Water-type evolutionary families in the Pokédex.
#ifndef FISHING_ROD_GOOD_FAMILIES
#define FISHING_ROD_GOOD_FAMILIES 5
#endif
#ifndef FISHING_ROD_SUPER_FAMILIES
#define FISHING_ROD_SUPER_FAMILIES 15
#endif

#endif
