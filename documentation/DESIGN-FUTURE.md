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
| [Future-8. Dynamic battle rosters & universal PC](#future-8-dynamic-battle-rosters--universal-pc) |
| [Future-10. Living trainers & interactions](#future-10-living-trainers--interactions) |
| [Future-11. Pokémon Research Society](#future-11-pokémon-research-society) |
| [Future-12. Legendary and Mythical Pokémon](#future-12-legendary-and-mythical-pokémon) |
| [Future-14. Other potential changes](#future-14-other-potential-changes) |
| [Priority](#priority) |

---

# Future-1. Daycare, Breeding & EV Training

Egg production, IV improvement, and EV training progress by in-game days.

## Daycare

### Breeding

- Remove all incense requirements. Pokémon always produce their baby forms where applicable.
- Retain vanilla breeding compatibility and Everstone Nature inheritance.
- Calculate each offspring IV independently using `max(random(0, 31), floor((parentA_IV + parentB_IV) / 2))`.

### IV training

- Replace passive EXP gain with IV improvement.
- Each training interval increases a random IV by 1, capped at 31.
- Charge per successful IV increase upon withdrawal.

### Open decisions

- Egg production frequency.
- IV improvement frequency and price.
- Whether selecting an already-maxed IV wastes the training attempt.

## EV Boot Camp

Repurpose the former Kanto Daycare into an EV training facility inspired by Gen VIII Poké Jobs.

- Accept up to five Pokémon simultaneously.
- Select one of the six stats for all enrolled Pokémon to train.
- Each Pokémon gains 36 EVs per day, reaching 252 in seven days from zero.
- Respect the 252 per-stat and 510 total EV caps.
- When the total cap is reached, remove EVs from random other non-zero stats to accommodate gains in the selected stat.
- Charge upon withdrawal based on the daily rate × Pokémon count × training days.

### Open decisions

- Daily training price.
- Fixed-duration or open-ended enrollment.
- Whether days after reaching the selected stat’s cap are billable.

## EV removal

- Existing EV-reducing berries adjust individual stats.
- An NPC in the shared Pokémon Center resets all EVs on a selected Pokémon.
- Boot camp training redistributes EVs automatically.

The EV reset service price is open.

## Time progression

Determine whether advancing in-game days through the resting system counts toward breeding and training.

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

## Notes since the latest playthrough
- Check whether regular Trainers select moves randomly and whether they can use Gym Leader AI. 
- Could make Gym Leaders stronger, reduce their evolution requirements to use the early Stone evolutions, better IVs EVs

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

# Future-8. Dynamic battle rosters & universal PC

## Dynamic roster rules

**Each trainer's entire collection is their bench. The actual battle roster forms dynamically as Pokémon are revealed.**

Suppose a battle is 4v4. The player does not choose four Pokémon before battle. They initially choose one send-out; the opponent does the same.

Whenever the player may send out or switch, they may select:

1. a Pokémon already committed to this battle; or
2. an unused Pokémon from their entire collection.

The first time a unique Pokémon enters, it **permanently consumes one roster slot**. After the agreed number of unique Pokémon have entered, **the roster is locked**. Fainted Pokémon continue to occupy slots. The opponent follows the same rules.

- Consider allowing each side to commit at most one Pokémon of a given species per battle. Once a species is committed, a second individual of that species would be ineligible for the rest of the battle.

## EXP recipients

At each EXP award, up to as many Pokémon can gain EXP as there are roster slots per side. In a 4v4 battle, up to four of the player's Pokémon receive EXP.

1. Give priority to Pokémon that have entered the battle so far, including any selected from storage.
2. Fill any remaining EXP slots with eligible Pokémon that have yet to enter, starting at the top of the field party.

Skip Pokémon that are fainted or already at the level cap and continue down the priority list until all EXP slots are filled or no eligible Pokémon remain. For example, if two Pokémon have entered a 4v4 and one is level-capped, the other participant and the first three eligible nonparticipants in field-party order receive EXP.

## Counter-picking and information

Dynamic counter-picking is intentional. Neither side initially knows the other's full collection. Revealing a counter spends a roster slot — **advantage and commitment**. NPC AI should eventually understand this rather than selecting independently.

## PC / collection access

The player's storage is accessible anywhere: overworld, trainer battles, wild battles. No requirement to visit a Center PC to reorganize.

Exact wild-battle UI/selection behaviour is a technical design problem.

## Field party vs full collection

The six field Pokémon determine the follower, overworld presentation, party order, and which nonparticipants are next in line for EXP.

The entire collection: accessible anywhere including in battle; trainer-battle bench.

> **The player's collection is their team.**

### Field HMs from the full collection

An eligible species **anywhere in the collection** (party or box) can perform an unlocked overworld HM / Flash / Headbutt action — **the Pokémon need not know the move** on that slot. Badge unlock order from [World-3](DESIGN-WORLD.md#badge--field-abilities-single-reference) still gates *which* field abilities exist; this changes *who* can execute them. **Battle use** stays separate: HMs (and Flash / Headbutt) remain teachable moves for combat when the player wants them on the active roster.

## Technical investigation

- accessing boxed Pokémon from battle;
- introducing a boxed Pokémon into an active battle;
- tracking committed roster slots;
- dynamically generated opponent collections;
- opponent counter-picking AI;
- wild-battle PC access;
- battle UI;
- overworld / trainer / wild battle access vs vanilla party assumptions.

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

### Pokémon location requests

A trainer may ask for a species location. If the player has encountered the requested Pokémon, they can provide a location from **generated ecology** ([Wilds-6](DESIGN-WILDS.md#wilds-6-per-save-wild-ecology-shuffle)). Rewards: items, money, encounter info, TMs, etc.

### Encounter information

Trainers may tell the player where undiscovered species can be found (ecology data). Gym Leaders offer [Pokémon hints](DESIGN-BATTLES.md#pokémon-hints) after the first Gym clear and after rematch wins.

### Pokémon trades / item trading

Some trainers request trades or buy/sell items (sink for duplicates; source for rare TMs / held gear).

### TMs

Some trainers provide renewable access to otherwise rare TMs ([Items-2](DESIGN-ITEMS.md#items-2-tms)) — alternative to putting everything in static marts.

### Gym advice / other quests

Information about nearby undefeated Gyms or scaled teams; additional lightweight interactions TBD.

## Field population (living trainers)

Investigate map-level trainer generation, movement, placement, location-weighted distributions, and non-battle interactions. Existing trainers receive their levels at battle start under [Battle-2](DESIGN-BATTLES.md#trainer-scaling).

## Technical investigation

- map spawning; movement; persistence; generated identities; badge counts; generated collections; map transitions; save-state requirements;
- ecology-linked location requests; reward economy; trade and item-exchange UI; TM distribution hooks.

---

# Future-11. Pokémon Research Society

The Pokémon Research Society has representatives in every [Pokémon Center hub](DESIGN-WORLD.md#world-5-shared-pokémon-center-hub). The left researcher explains the Society and offers advice. The middle researcher registers discoveries, reports progress, and issues research tokens. The right researcher trades tokens for rewards.

The Society tracks Arceus Plates, [Unown forms](DESIGN-WORLD.md#world-6-unown-collection-quest), and Pokédex entries. Its rewards include items and Pokémon unavailable through regular ecology, including additional starters and, eventually, legendary or mythical Pokémon.

## Plate research

All **17 plates**, including the Pixie Plate, are distributed across Johto and Kanto. Some are reserved for the postgame to gate the final reward. The researcher registers each plate and returns it to the player. Locations either replace unused vanilla quests and locations or encourage exploration in unnecessary caves.

Proposed locations

- **Meadow** — Sprout Tower (done)
- **Insect** — Lapras's spot in Union Cave or Farfetch'd quest (done, Lapras)
- **Pixie** — Route 34 trainer trio or Copycat quest (done, Route 34 trio)
- **Iron** — Olivine Lighthouse (done)
- **Fist** — Mt mortar (done)
- **Splash** — Red Gyarados (done)
- **Icicle** — Ice Path or Seafoam (done)
- **Draco** — Dragon's Den (done)
- **Dread** — Dark Cave (done)
- **Mind** — Whirl Islands or Copycat quest
- **Spooky** — Lavender Town
- **Zap** — Power Plant
- **Earth** — Diglett's Cave
- **Stone** — Rock Tunnel
- **Flame** — Burned Tower or Seafoam
- **Toxic** — Route 13/14
- **Sky** — Outside Mt. Silver

Plates will be boosted to grant a larger damage bonus than ordinary type-boosting items.

### Hidden Power

Using a plate on a Pokémon sets its Hidden Power to the plate's type. The plate is not consumed. (done)

## Progress tracking

The three research tracks contribute to a shared progress total. Plates account for **34%**, Unown forms for **28%**, and caught Pokédex entries for **38%**. The Pokédex track includes all **502 species** in [Wilds-5](DESIGN-WILDS.md#wilds-5-pokémon-generations--content-scope). Each plate adds **2 percentage points**, each Unown form adds **1 percentage point**, and roughly **13 Pokédex entries** add **1 percentage point**. The Society displays the three counts and rounds the overall percentage down to a whole number.

Players earn one research token at each 2% milestone. The tier sequence from 2% to 100% is `1, 1, 1, 2, 1, 1, 2, 1, 2, 1 | 2, 1, 3, 2, 1, 3, 2, 1, 3, 4 | 3, 1, 2, 2, 5, 3, 2, 4, 1, 3 | 2, 3, 4, 2, 5, 3, 5, 4, 5, 3 | 5, 4, 5, 3, 5, 4, 5, 4, 4, 4`. In total this awards 12 Tier 1, 11 Tier 2, 10 Tier 3, 9 Tier 4, and 8 Tier 5 tokens. The middle researcher issues unclaimed tokens when the player checks in. Each tier stacks in the Bag, and players cannot sell, toss, or give away tokens.

## Tiered Rewards

Players redeem tickets for Pokémon or items in five reward tiers. Pokemon are removed from the list if they are already registered in the pokedex. Items can only be claimed the listed number of times

| Tier | Pokémon rewards |
| ---- | --------------- |
| 1 | Kecleon, Delibird, Spinda, Chatot, 3x apricorn bundle, 3x rare candies, 2x evo item bundle |
| 2 | 12 starter Pokémon, evo item bundle, bottle cap bundle |
| 3 | Togepi, Wynaut, Riolu, Lapras, Munchlax, Spiritomb, evo item bundle, bottle cap bundle, mint bundle, Ability Capsule |
| 4 | Ability Patch x3, Gold Bottle cap x3, mint bundle x3 |
| 5 | Six Mythical Pokémon opportunities, Masterball x2 |

Togepi, Wynaut, Riolu, and Munchlax are awarded as Eggs and require a free party slot. The other Pokémon in tiers 1–4 are awarded at level 10 and go to the PC if the party is full. Each Egg reward can be claimed once.

Each Apricorn bundle contains five Apricorns in each of four distinct random colors. Each Rare Candy claim gives five candies, up to three claims. Each evolution bundle grants four independent draws from the evolution stones and dedicated evolution items used by the release roster. Fire, Water, Leaf, and Thunder Stones have twice the weight of each other item. Each Bottle Cap bundle gives three Bottle Caps. Each mint bundle gives an Adamant Mint, a Modest Mint, and three other distinct random mints.

### Mythical Pokémon

Tier 5 generally gives players a clue about a sighting or an encounter. Manaphy is awarded as an Egg.

- **Mew** — Nugget Bridge or outside the S.S. Aqua
- **Deoxys** — the Route 3 meteorites
- **Manaphy** — Egg reward
- **Celebi** — GS Ball reward
- **Shaymin** — Erika's Gym
- **Jirachi** — Olivine Lighthouse

## Bonus rewards

Registering every plate earns the **Azure Flute**. Bringing it to the Ruins of Alph brings us to the Sinjoh Ruins for an Arceus encounter.

Completing the Unown collection and completing the Pokédex also earn bonus rewards. The rewards are undecided.

---

# Future-12. Legendary and Mythical Pokémon

Legendary and Mythical Pokémon are found through fixed encounters, roaming, and special events. Some encounters keep their vanilla locations, while others give players a reason to revisit landmarks in Johto and Kanto. The [Pokémon Research Society](#future-11-pokémon-research-society) helps players find several Mythical Pokémon.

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
- **Separate Blackthorn and Battle Frontier shops** — give each shop its own inventory so Blackthorn’s themed stock can change independently of the Battle Frontier.
- Other Misc notes in [SCRATCHPAD.txt](SCRATCHPAD.txt)
- **Precision Ball** — increased catch rate when the target has exactly **1 HP** remaining.
- **Weather Ball** — increased catch rate during active weather (rain, sun, hail, sandstorm).
- **Pokédex Ball** — catch rate scales with **Pokédex completion percentage**.
- **Reversal Ball** — catch multiplier rises as the species' **base catch rate** falls (rarer species easier to catch).

---

# Priority

Working scores for what to build next. [Future-14](#future-14-other-potential-changes) is a list of leftovers, not one feature, so it has no row.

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

| Item | Score | Vision | Excitement | Difficulty | Uniqueness | Presence | Depends on |
| ---- | :---: | :----: | :--------: | :--------: | :--------: | :------: | ---------- |
| [Future-8](#future-8-dynamic-battle-rosters--universal-pc) Dynamic rosters | 10 | 5 | 3 | 4 | 5 | 5 | — |
| [Future-10](#future-10-living-trainers--interactions) Living trainers | 9 | 5 | 4 | 4 | 4 | 4 | — |
| [Future-7](#future-7-trainer-party-improvements) Trainer party improvements | 7 | 3 | 2 | 1 | 1 | 3 | — |
| [Future-11](#future-11-pokémon-research-society) Pokémon Research Society | 7 | 3 | 3 | 2 | 2 | 3 | — |
| [Future-3](#future-3-unlimited-learned-moves) Unlimited moves | 6 | 3 | 3 | 5 | 5 | 5 | — |
| [Future-1](#future-1-daycare-breeding--ev-training) Daycare, Breeding & EV Training | 4 | 2 | 3 | 2 | 2 | 1 | — |
| [Future-4](#future-4-map-editing--world-connectivity-wishlist) Map connectivity | 2 | 4 | 2 | 4 | 1 | 3 | — |
| [Future-2](#future-2-full-moon-system) Full moon | 1 | 1 | 1 | 2 | 2 | 1 | — |
