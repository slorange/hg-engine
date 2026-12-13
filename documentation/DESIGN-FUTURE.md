# Pokémon Wandering Heart — Future & Addon Systems

Deferred systems and wishlist items. **Sections are not listed in intended implementation order**
>
> **Index:** [`DESIGN.md`](DESIGN.md)
>

## Sections

| Section |
| ------- |
| [Future-1. Daycare, Breeding & EV Training](#future-1-daycare-breeding--ev-training) |
| [Future-2. Full Moon system](#future-2-full-moon-system) |
| [Future-3. Unlimited learned moves](#future-3-unlimited-learned-moves) |
| [Future-4. Map editing — world connectivity wishlist](#future-4-map-editing--world-connectivity-wishlist) |
| [Future-7. Trainer party improvements](#future-7-trainer-party-improvements) |
| [Future-8. Dynamic battle rosters](#future-8-dynamic-battle-rosters) |
| [Future-10. Living trainers & interactions](#future-10-living-trainers--interactions) |
| [Future-12. Legendary and Mythical Pokémon](#future-12-legendary-and-mythical-pokémon) |
| [Future-14. Other potential changes](#future-14-other-potential-changes) |
| [Priority](#priority) |

---

# Future-1. Daycare, Breeding & EV Training

Egg production, IV training, and EV training progress during gameplay.

## Daycare

### Breeding

- Preserve vanilla breeding eligibility and classify each pair as compatible or incompatible. All compatible pairs produce eggs at the same rate regardless of species or original Trainer.
- Randomize egg production, averaging one egg every six minutes of gameplay (five per in-game day).
- Store up to five uncollected eggs. Production pauses while storage is full.
- Uncollected eggs stay in storage when the player swaps or withdraws either parent. The player can take the whole batch or permanently leave it with the Day Care Man to rehome.
- Remove incense requirements. Pokémon always produce their baby forms where applicable.
- Preserve Everstone Nature inheritance.
- Reduce Egg cycle from 256 steps to 64 steps. 
- Calculate each offspring IV independently using `max(random(0, 31), floor((parentA_IV + parentB_IV) / 2))`.

### IV training

- Replace passive EXP gain with IV training.
- Each Pokémon gains 12 IV points per in-game day, one point at a time. Each point goes to a randomly selected stat below 31. The same stat can be selected multiple times.
- Charge a ₽300 base fee plus ₽300 per IV point gained, payable upon withdrawal.
- Training and billing stop for each Pokémon when all six IVs reach 31.
- The player receives a Pokégear call when training brings all Pokémon currently deposited to perfect IVs.

## EV Boot Camp

Open the Pokémon Training Camp in the former Day Care house on Route 5.

- Accept up to five Pokémon simultaneously.
- Select one of the six stats for all enrolled Pokémon to train.
- Each Pokémon gains 72 EVs in the selected stat per in-game day.
- Charge ₽50 per EV gained, payable upon withdrawal.
- Pokémon remain enrolled until withdrawn.
- Respect the 252 per-stat and 510 total EV caps.
- Automatically remove EVs from randomly selected other stats with EVs when needed to make room. Protect the highest off-target stat. Ties protect the first stat in the training program menu.
- Training and billing stop for each Pokémon when its selected stat reaches 252 EVs.
- The player receives a Pokégear call when training brings all Pokémon currently enrolled to 252 EVs in the selected stat.

## EV removal

- Existing EV-reducing berries adjust individual stats.
- Pokémon Center NPCs offer free full EV resets for a selected Pokémon.
- EV Boot Camp redistributes EVs automatically.

## Time progression

- Breeding and training follow the existing in-game clock, which runs at one in-game day per 30 minutes of gameplay.
- IV and EV points accrue throughout gameplay as training time accumulates, without waiting for a day rollover.
- Sleeping and time spent offline do not advance breeding, IV training, or EV training.
- Pokégear notifications are limited to the Daycare IV training and EV Boot Camp completion calls. Each service calls once per training cycle.
- If a Pokémon already meets the training goal at enrollment, the facility worker tells the player immediately in person. Enrollment itself never triggers a completion call.

---

# Future-2. Full Moon system

A full-moon system should be a meaningful world feature — not only a hook for Moon Ball mechanics.

Possible system:

- full moon every X in-game days;
- lasts several nights;
- special encounters;
- NPC dialogue/world changes;
- quests/events;
- potentially special legendary/mythical content;
- Darkrai/Lunala-related content depending on generation scope;
- **Ursaring → Ursaluna** (or equivalent full-moon evolution hook for cross-gen lines).

Do not implement Moon Ball capture rules without this broader system.

### Moon Ball

**8×** against every member of an evolutionary family containing a Moon Stone evolution.

During a full moon: **8× against all Pokémon** — niche normally, strong general-purpose ball during the event.

### Open design questions

- Full-moon calendar cadence and duration.
- Which encounters, NPCs, and quests change during the event.
- Moon Ball crafting source (Apricorn colour TBD).

---

# Future-3. Unlimited learned moves

Long-term desired design:

> **Pokémon retain every move they learn rather than being restricted to four moves.**

Learning a fifth move does not require permanently forgetting a previous one — genuinely more than four stored moves, not merely picking four before each battle from a larger list.

Expected to be technically difficult. Potentially affected: Pokémon data structures, save format, box storage, battle and move-selection UI, AI, move learning, evolution, scripts, and HGSS/HG-Engine assumptions.

---

# Future-4. Map editing — world connectivity wishlist

Deferred until reliable HGSS map/geometry editing is possible.

## Local map fixes

- Replace the Route 42 ferry NPC with a physical bridge.
- Remove the Route 4 one-way ledge currently handled by the "ledge bump" NPC.
- Add a small island in Union Cave B2F at Lapras’s former spot so the plate sits on dry land.

## Johto underground network

Expand caves into a connected underground travel network.

- **Union Cave** — Slowpoke Well; Dark Cave; Ruins of Alph (underground).
- **Dark Cave** — Union Cave; Mt. Mortar; Mt. Silver; Ice Path; Tohjo Falls.
- **Mt. Mortar** — Ice Path.

Johto caves should function as a secondary transportation network, not isolated one-off dungeons. Preserve dungeon identity — not one indistinguishable tunnel system.

## New surface / water connections

- Water route: Route 40 / Whirl Islands ↔ Goldenrod Harbor.
- Route: Olivine ↔ National Park.

## Kanto connections

- Viridian City ↔ Route 16.
- South of Mt. Moon: Route 3 ↔ Route 4; branch south toward Celadon City.
- Water route: Route 27 ↔ Route 21.

## Design goal

Multiple legitimate paths through the world: surface roads, water routes, interconnected caves, and fast travel between discovered cities. The underground network rewards exploration without being required for basic city/Gym access.

---

# Future-7. Trainer party improvements

Build on [Battle-5](DESIGN-BATTLES.md#battle-5-generated-trainer--gym-parties).

## Roster curation

- Create a usable Sketched moveset for Smeargle before adding it to the eligible pool.
- Consider curated lists for other trainer classes as needed.
- Mitigate shared team weaknesses. Distinguish 2× and 4× weaknesses so Brock doesn't end up with 4× Grass weaknesses.

## Moveset and stat tuning

- Go through [Data-6 § Trainer damaging moves](DESIGN-DATA.md#trainer-damaging-moves) and set modifiers where needed.
- Score physical and special moves using the Pokémon’s offensive stats and evaluate actual matchup coverage. Evaluate Body Press using Defense.
- Compare damage and status when filling later slots. Proposed status scores are **S = 150, A = 100, B = 60, C = 30**. Revisit damage-plus-utility scoring after playtesting the current bonuses.
- Review special move scores against what the battle AI can use. Check HP-dependent and retaliatory damage for Super Fang, Endeavor, Final Gambit, Counter, Mirror Coat, Metal Burst, and Comeuppance. Review variable power for Crush Grip, Electro Ball, Flail, Reversal, Fling, Frustration, Natural Gift, Present, Return, and Spit Up. Review conditional damage and usage costs for Assurance, Avalanche, Brine, Facade, Fury Cutter, Hex, Payback, Power Trip, Revenge, Stored Power, Venoshock, and Weather Ball. Consider Fling, Natural Gift, Beltch.
- Choose natures that fit the physical or special set and EV spread. Consider more focused Gym Leader EV spreads at higher badge counts.
- Rank abilities into tiers and use those tiers to tune selection odds. Proposed hidden ability rates are **20% for ordinary trainers** and **30% for Gym trainers**. The earlier proposal also specified **10% in the wild**.
- Consider whether to tune PP, form, gender, friendship, ball, and shininess.

## Held-item scoring and conditions

Give each held item a score and explicit eligibility conditions. Keep badge gates as minimum unlocks and evaluate every unlocked item that fits the Pokémon. Use the score to favor stronger or better-fitting items. An early unlock can remain a strong choice when it suits the species, moveset, ability, or role. Decide score values, how much randomness to retain, and how to resolve ties during the tuning pass.

Defer Power Herb, White Herb, Flame Orb, Toxic Orb, Black Sludge, Big Root, Light Clay, weather rocks, Grip Claw, Iron Ball, Lagging Tail, Shed Shell, Lansat Berry, Wide Lens, Zoom Lens, and Choice items until the synergy pass.

## Synergy

- Evaluate combinations such as Swift Swim with Drizzle, Guts with Flame Orb, and recoil attacks with Rock Head or Magic Guard. Avoid combinations such as Choice Band with Swords Dance.
- Pair Sleep Talk with Rest and Dream Eater with a sleep-inducing move when the AI can use the combination.
- Allow distinct entry hazards together, favor complementary hazards, and consider placing hazard setters in the lead.
- Pair Sleep Talk with Rest and Dream Eater with a sleep-inducing move when the AI can use the combination. Keep both moves excluded from normal selection until the pairing rules are in place.
- Revisit Protect and Substitute once the selector can recognize sets that benefit from them. Both start at B tier because their value depends on the rest of the set.
- Score recoil attacks for the holder’s actual ability. Account for Rock Head or Magic Guard where the ability prevents the relevant recoil. Also revisit damage scoring for Technician with eligible low-power moves, Skill Link with variable-hit moves, and Contrary with moves that normally lower the user’s stats.
- Evaluate weather across the team, such as a Drizzle setter supporting a teammate with Swift Swim. Evaluate weather rocks alongside the setter and the teammates that benefit from that weather.
- Evaluate status orbs alongside the abilities and moves that can take advantage of them, such as Flame Orb with Guts. Consider Sticky Barb with Trick or Switcheroo only after checking whether the trainer AI can use the swap.
- Score Choice items against the full moveset. Avoid combinations that interfere with the set’s purpose, such as Choice Band with Swords Dance.
- Give Power Herb and White Herb explicit conditions tied to the moves that benefit from them. Review Wide Lens and Zoom Lens against the set’s actual accuracy needs and check whether the AI can take advantage of Zoom Lens.
- Revisit Acrobatics once moves and items can be chosen together. Its current score assumes a held item, so any bonus should depend on whether the set is expected to use it without one.
- Check each proposed combination against battle AI move selection and usage. Keep speculative bonuses deferred until the AI can actually use the interaction.

---

# Future-8. Dynamic battle rosters

[Battle-6](DESIGN-BATTLES.md#battle-6-in-battle-pc-and-six-slot-rosters) covers the implemented six-slot player roster and PC access. The remaining work concerns battle-specific roster sizes, defeat rules, EXP, and opponent benches.

## Battle-specific roster sizes and defeat

Set the number of Pokémon each side can commit for a trainer battle, such as four per side in a 4v4. Reevaluate how roster slots are counted and how wipeouts end the battle at smaller limits. Decide whether an eligible boxed Pokémon should be offered when the last usable battle-party Pokémon faints and a roster slot is still available. The current game can end the battle in that situation, including after a solo party member faints.

Consider allowing each side to commit at most one Pokémon of a given species per battle.

Extend battle PC access and roster tracking to Double Battles, including when both active Pokémon need replacements.

Use the vanilla PC hand cursor and each box’s selected wallpaper artwork in the battle box picker.

## EXP recipients with smaller rosters

At each EXP award, cap the number of recipients at the roster size. Give priority to eligible Pokémon that have entered the battle, then fill remaining places from eligible field Pokémon that have yet to enter, in field-party order. Skip fainted or level-capped Pokémon and continue down the list until the places are filled or the list is exhausted.

## Opponent benches and counter-picking

Give opponents a collection larger than their committed roster and have the AI choose when to commit a new Pokémon. Both sides begin with limited information about the other side's collection. Revealing a counter spends a roster slot.

---

# Future-10. Living trainers & interactions

**Deferred.** [Battle-5](DESIGN-BATTLES.md#battle-5-generated-trainer--gym-parties) generates parties for the existing trainer encounters. Renewable TMs come from the sources in [Items-2](DESIGN-ITEMS.md#items-2-tms) and [Items-4](DESIGN-ITEMS.md#items-4-shops).

## Living trainers

Ordinary Pokémon trainers should not primarily exist as static NPCs permanently staring at a single tile waiting for the player.

Trainers are intended to create the illusion of a population travelling through Johto and Kanto on Pokémon journeys of their own.

They can:

- move around cities;
- travel between locations;
- appear on routes;
- walk through grass;
- have different levels of progression;
- interact with the player in multiple ways;
- appear to be battling each other.

Each trainer has or represents a badge progression level. Trainer progression distributions may be influenced by location. The player should generally battle trainers whose progression is reasonably comparable to their own.

### Simulation requirements

The game does NOT necessarily need to permanently simulate hundreds of individual NPCs throughout the entire world.

A technically simpler system may generate or populate trainers when maps load while maintaining the **illusion** of a persistent travelling trainer population.

The experiential goal matters more than literally simulating every trainer off-screen.

## Trainer interactions

Living trainers are not exclusively battle dispensers.

- A trainer may ask for a species location. If the player has encountered the requested Pokémon, they can provide a location from **generated ecology** ([Wilds-6](DESIGN-WILDS.md#wilds-6-per-save-wild-ecology-shuffle)). Rewards: items, money, encounter info, TMs, etc.
- Trainers may tell the player where undiscovered species can be found (ecology data). Gym Leaders offer [Pokémon hints](DESIGN-BATTLES.md#pokémon-hints) after the first Gym clear and after rematch wins.
- Some trainers request trades or buy/sell items (sink for duplicates; source for rare TMs / held gear).
- Some trainers provide renewable access to otherwise rare TMs ([Items-2](DESIGN-ITEMS.md#items-2-tms)) — alternative to putting everything in static marts.
- Information about nearby undefeated Gyms or scaled teams; additional lightweight interactions TBD.

## Technical investigation

- map spawning; movement; persistence; generated identities; badge counts; generated collections; map transitions; save-state requirements;
- ecology-linked location requests; reward economy; trade and item-exchange UI; TM distribution hooks.

---

# Future-12. Legendary and Mythical Pokémon

Legendary and Mythical Pokémon are found through fixed encounters, roaming, and special events. Some encounters keep their vanilla locations, while others give players a reason to revisit landmarks in Johto and Kanto. The [Pokémon Research Society](DESIGN-WORLD.md#world-7-pokémon-research-society) helps players find several Mythical Pokémon.

## Johto and Kanto landmarks

Articuno stays in the Seafoam Islands and Zapdos stays outside the Power Plant. Moltres moves from Mt. Silver to Cinnabar Island, which also hosts Regirock and Heatran. Regice joins Articuno in the Seafoam Islands, and Registeel joins Zapdos outside the Power Plant. Cerulean Cave is home to both Mewtwo and Regigigas.

At shared locations with a vanilla encounter, that Pokémon appears first. The added Pokémon appear after a later unlock. One option is to require the player to catch the original Pokémon and clear the Elite Four. The final condition is undecided.

Raikou and Entei roam Johto, while Suicune's encounter remains on Route 25. Lugia stays in the Whirl Islands and Ho-Oh stays in Bell Tower. Uxie, Mesprit, and Azelf are all found at the Lake of Rage.

## Roamers and shared questlines

Latias and Latios both roam Kanto on the same save. The Power Plant restoration quest has been removed. The new trigger for Latias and Latios is undecided.

The Embedded Tower houses Kyogre, Groudon, and Rayquaza. Players can encounter both Kyogre and Groudon on one save, allowing them to pursue Rayquaza without a version-exclusive trade. The original progression places Kyogre and Groudon after Red, using the Blue and Red Orbs respectively, and uses the Jade Orb for Rayquaza after obtaining both Pokémon.

Dialga, Palkia, and Giratina are all obtainable through the Ruins of Alph and Sinjoh Ruins questline on the same save. The exact sequence for granting all three is open.

## Research Society and special events

The Society offers location hints for Mew, Jirachi, Deoxys, and Shaymin. Mew's location is still a choice between Nugget Bridge and the S.S. Aqua harbor. Jirachi is at the top of Olivine Lighthouse, Deoxys is at the Route 3 meteorites, and Shaymin is in Erika's Gym.

The Society awards the GS Ball for Celebi's encounter at the Ilex Forest shrine and gives Manaphy as an Egg. Phione is obtained through breeding. Completing plate research earns the Azure Flute, which starts the path to Arceus at the Ruins of Alph and leads to an encounter at the Sinjoh Ruins.

Cresselia and Darkrai are tied to a moon event. Its timing and encounter details are open.

## Encounter requirements

The location plan leaves badge gates and encounter levels open. Vanilla uses Kanto access for Articuno and 16 badges for Zapdos, Moltres, and Mewtwo. In Johto, the Burned Tower event releases Raikou and Entei, Eusine's chase leads to Suicune, and the Silver Wing and Rainbow Wing unlock Lugia and Ho-Oh respectively.

---

# Future-14. Other potential changes

Ideas that do not have their own `Future-*` section yet.

- **Starting city and starter selection** — move both choices from Mom’s script to Oak’s intro so players make them before waking up.
- **Portable resting** — consider a tent, sleeping bag, or camping system that lets players rest outside towns to advance time.
- **Move Tutor** — make special move tutoring available from any Pokémon Center through the [shared hub](DESIGN-WORLD.md#world-5-shared-pokémon-center-hub).
- **Specialty Trader** — let players exchange items or currencies for selected rewards through the [shared hub](DESIGN-WORLD.md#world-5-shared-pokémon-center-hub). Inventory and pricing TBD.
- **Game Corner Coin income** — [prize menus](DESIGN-DATA.md#data-1-game-corner-prize-pools) work today and all prizes cost 50 Coins during playtesting. Players currently earn Coins through **Voltorb Flip**. Potential sources include buying Coins for ¥, trainer payouts, the Amulet Coin, Voltorb Flip changes, and department-store bundles. Exchange rates, UI, and tiered prize pricing are TBD.
- **Move balance** — every type needs viable early-, mid-, and late-game attacks; consider thematic type changes (e.g. Cut → Grass or Bug) and buffs to weak 20 BP moves.
- **Pokémon learnsets** — every species should have appropriate STAB through progression plus some coverage options.
- **Evolution levels** — review evolution levels. Ponyta → Rapidash at level 40 is tragic
- **Pokémon balance** — every species reasonably viable; encounter rarity roughly reflects power; adjust BST, abilities, and learnsets as needed.
- **Battle AI** — increase switching for type matchups when no good damaging move is available.
- **Seperate Blackthorn and Battle Frontier shops** — give each shop its own inventory so Blackthorn’s themed stock can change independently of the Battle Frontier.
- Other Misc notes in [SCRATCHPAD.txt](SCRATCHPAD.txt)
- **Precision Ball** — increased catch rate when the target has exactly **1 HP** remaining.
- **Weather Ball** — increased catch rate during active weather (rain, sun, hail, sandstorm).
- **Pokédex Ball** — catch rate scales with **Pokédex completion percentage**.
- **Reversal Ball** — catch multiplier rises as the species' **base catch rate** falls (rarer species easier to catch).
- **New key items** - reusable Escape Rope, toggleable Repel
- **More frequent Headbutt & Fishing encounters**

## Portable PC in Pokémon selection

Consider offering a boxed Pokémon picker wherever a service acts on one Pokémon. Candidates include move tutors, the Move Reminder and Move Deleter, nickname and appraisal services, grooming and friendship checks, photos and species requests, NPC trades, and future EV training and resets.

Bag and held-item targeting would need to preserve the chosen item and return to the same flow. Union Room and Battle Frontier registration need a separate decision about whether boxed Pokémon can be picked under their team and eligibility rules.

---

# Priority

Working scores for what to build next. [Future-14](#future-14-other-potential-changes) groups several ideas and has no score.

**Score** = Vision + Excitement + Uniqueness + Presence − 2 × Difficulty. Difficulty is counted twice because a hard item should have to clear a higher bar, and the other columns tend to rise and fall together. The Difficulty column itself still means “higher is harder.” Ties break toward the higher Vision score.

| Column | What it measures |
| ------ | ---------------- |
| **Score** | Vision + Excitement + Uniqueness + Presence − 2×Difficulty. |
| **Vision** | How much the road-trip identity needs this. A **5** means the hack is about it. |
| **Excitement** | How much we want to work on it. |
| **Difficulty** | Expected effort and risk. Higher is harder. Only unlimited moves is a **5**. Subtracted twice in the total. |
| **Uniqueness** | How unlike other romhacks this is. A **1** is common hack craft. |
| **Presence** | How often a player feels it on a normal run. A **1** is a single side track; a **5** shows up every session. |
| **Depends on** | What should exist first. |

| Item | Score | Vision | Excitement | Difficulty | Uniqueness | Presence | Notes |
| ---- | :---: | :----: | :--------: | :--------: | :--------: | :------: | ---------- |
| [Future-8](#future-8-dynamic-battle-rosters) Dynamic rosters | 10 | 5 | 3 | 4 | 5 | 5 | Partially implemented |
| [Future-10](#future-10-living-trainers--interactions) Living trainers | 9 | 5 | 4 | 4 | 4 | 4 | — |
| [Future-7](#future-7-trainer-party-improvements) Trainer party improvements | 7 | 3 | 2 | 1 | 1 | 3 | Partially implemented |
| [Future-3](#future-3-unlimited-learned-moves) Unlimited moves | 6 | 3 | 3 | 5 | 5 | 5 | — |
| [Future-1](#future-1-daycare-breeding--ev-training) Daycare, Breeding & EV Training | 4 | 2 | 3 | 2 | 2 | 1 | — |
| [Future-4](#future-4-map-editing--world-connectivity-wishlist) Map connectivity | 2 | 4 | 2 | 4 | 1 | 3 | — |
| [Future-2](#future-2-full-moon-system) Full moon | 1 | 1 | 1 | 2 | 2 | 1 | — |
