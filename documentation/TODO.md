# Pokémon Wandering Heart — Release TODO

Work that must ship before **initial release**. [DESIGN-FUTURE.md](DESIGN-FUTURE.md) is intentionally out of scope here.

**Policy** (why we remove vanilla content): [DESIGN-STORY.md § Story-3](DESIGN-STORY.md#story-3-story-and-script-policy). **Recipes:** [HACK-NOTES.md](HACK-NOTES.md).

Once a change has been user tested and commit ready, remove it from this file and update [CHANGELOG.md](../CHANGELOG.md) if player-visible.

---

## Known bugs

| ID | Symptom | Notes |
| -- | ------- | ----- |
Currently, none :-)
---

## Needs testing

Implemented or suspected-fixed items that still need an in-game playtest before they can be removed.

- **Gym ecology hints above the catch cap** - Choose a wild hint whose lowest ordinary encounter level exceeds the current catch cap. Verify that the Leader gives the correct minimum badge count. After reaching that count, request the same hint on a rematch and verify that the badge warning is gone.
- **Power Plant / Machine Part** - Verify that the Power Plant is in the expected state when the Magnet Train is available without the quest.
- **Ruins of Alph and roaming Unown** - On a fresh run, solve all four picture puzzles and verify each records completion. Check that neither roamer appears before the fourth puzzle and that it unlocks both. Find level 45 `!` in Johto and `?` in Kanto. Verify fleeing, HP and status persistence, the catch cap, and that a knocked-out roamer returns after the next League clear while a caught one stays gone.
- **Poké Ball catch rates** - Test changed balls. Cover Fast and Heavy bracket boundaries, Fast’s legendary beast bonus, Level’s anchors and intermediate ratios, Dusk’s cave floors and outdoor day/night rates, Love’s gender and Egg Group cases, Friend’s family bonus and 200 friendship, Dream’s sleep. Include non-qualifying controls. Try Using Save States, repeated attempts and comparable balls with known outcomes. Eg Dream -> Pokeball & Dusk @ night
- **Pickup ability** - After battles, verify that Pickup can grant one held item to a Pokémon with an empty slot and preserves any item already held. Check the reward cutoffs at levels 40 and 80 and verify that level 100 yields only Pokémon upgrades.

---

## Wilds ([DESIGN-WILDS.md](DESIGN-WILDS.md))

- **Wild ecology - remaining methods & specials** - **Still:** Swarms, Safari Zone
- **Distance caps - Safari Zone** - **Not yet** hooked to distance table

---

## World ([DESIGN-WORLD.md](DESIGN-WORLD.md))

- **Unown roamer map markers** - Show the current routes of Unown `!` in Johto and Unown `?` in Kanto on the Pokégear map using the same marker behavior as other roamers.
- **Remove dev badge gate (Route 29 → 46)** - PoC **2-badge** gatehouse must go before release
- **Endgame badge guards** - Ship **Route 23** + Victory Road / League and **Route 28** + Mt. Silver.
- **Dark Cave & Rock Tunnel (Flash)** - Entrance message until Flash (1 badge).
- **Post-battle party heal timing** - Healing currently waits for the first overworld step to avoid battle-overlay crashes. Move recovery to the end of battle when returning to the field.
- **Remaining Arceus Plate locations** - Finalize and place Mind, Spooky, Zap, Earth, Stone, Flame, Toxic, and Sky, including the planned postgame gates. See [World-7 Plate research](DESIGN-WORLD.md#plate-research).

---

## Items ([DESIGN-ITEMS.md](DESIGN-ITEMS.md))

- **Pokéathlon prizes** - Update the prize exchange to stock the planned Pokéathlon rewards.
- **Additional Apricorn tree locations** - Add trees at new locations beyond the existing 60. Then reduce harvest rates from 3-5 to 2-3 Apricorns per harvest.
- **Arceus Plate damage bonus** - Increase the matching-type damage bonus for held Plates above the bonus from ordinary type-boosting items. See [World-7 Plate research](DESIGN-WORLD.md#plate-research).

---

## Postgame

- **Battle Frontier prizes** - See [Items-1](DESIGN-ITEMS.md#bug-catching-contest-pokéathlon-and-battle-frontier).
- **Azure Flute reward and Arceus encounter** - Award the Azure Flute for registering all 17 Plates and connect the Ruins of Alph to the Arceus encounter at the Sinjoh Ruins. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Other Research Society completion rewards** - Restore repeatable TM10 for catching all 28 Unown forms, and decide and implement the reward for completing the 502-species Pokédex. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Tier 5 Research Society redemptions** - Enable token exchanges for the two Master Ball claims and six Mythical Pokémon opportunities. See [World-7 Tier 5 rewards](DESIGN-WORLD.md#planned-tier-5-rewards).

---

## Story Cleanup ([DESIGN-STORY.md](DESIGN-STORY.md))

### Remaining rival events

- Cherrygrove City - Silver is hidden by the intro. Restore the encounter and update the dialogue.
- Victory Road, Indigo Plateau - The intro sets Silver's hide flags at these locations. Verify which triggers still run and update the dialogue.
- Mt. Moon - Verify the encounter and dialogue.
- Route 22 – Giovanni event - The intro sets the hide flag for Silver's appearance.

### Services and items

- Copycat / S.S. Ticket story (partial) - Displaced-interior scripts still vanilla ([Story-1](DESIGN-STORY.md#story-1-starting-city-and-home))
- Steven (Gen 3 Champion) scenes - https://chatgpt.com/c/6b06fca4-b518-83ea-bfc7-d409947410ea

### HM and progression teaching

- Rock Climb – Professor Oak in Pallet Town - Remove HM reward script.

## Needs Design Decision

- **Apricorn regrowth clock** - Whether or not to tie tree regrowth to the accelerated clock
- **Safari Zone**
- **Rival Kanto Encounter locations**
