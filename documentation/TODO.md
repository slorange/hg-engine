# Pokémon Wandering Heart — Release TODO

Work that must ship before **initial release**. [DESIGN-FUTURE.md](DESIGN-FUTURE.md) is intentionally out of scope here.

---

## Known bugs

| ID | Symptom | Notes |
| -- | ------- | ----- |
Currently, none :-)
---

## Needs testing

Implemented or suspected-fixed items that still need an in-game playtest before they can be removed.

- **Route 29 ↔ Route 46 gatehouse** - With zero badges, walk through in both directions. Verify that neither crossing triggers a warning or forces a step back, and that both NPCs still give their usual advice.
- **Power Plant / Machine Part** - Verify that the Power Plant is in the expected state when the Magnet Train is available without the quest.
- **Pickup ability** - After battles, verify that Pickup can grant one held item to a Pokémon with an empty slot and preserves any item already held. Check the reward cutoffs at levels 40 and 80 and verify that level 100 yields only Pokémon upgrades.

---

## World ([DESIGN-WORLD.md](DESIGN-WORLD.md))

- **Post-battle party heal timing** - Healing currently waits for the first overworld step to avoid battle-overlay crashes. Move recovery to the end of battle when returning to the field.
- **Remaining Arceus Plate locations** - Finalize and place Mind, Spooky, Zap, Earth, Stone, Flame, Toxic, and Sky, including the planned postgame gates. See [World-7 Plate research](DESIGN-WORLD.md#plate-research).
- Add a shiny icon to Pokémon in PC.

---

## Items ([DESIGN-ITEMS.md](DESIGN-ITEMS.md))

- **Pokéathlon prizes** - Update the prize exchange to stock the planned Pokéathlon rewards.
- **Additional Apricorn tree locations** - Add trees at new locations beyond the existing 60. Then reduce harvest rates from 3-5 to 2-3 Apricorns per harvest.

---

## Story Cleanup ([DESIGN-STORY.md](DESIGN-STORY.md))

### Remaining rival events

- Cherrygrove City - Silver is hidden by the intro. Restore the encounter and update the dialogue.
- Mt. Moon - Verify the encounter and dialogue.
- Route 22 – Giovanni event - The intro sets the hide flag for Silver's appearance.

### Services and items

- Copycat / S.S. Ticket story (partial) - Displaced-interior scripts still vanilla ([Story-1](DESIGN-STORY.md#story-1-starting-city-and-home))
- Steven (Gen 3 Champion) scenes - https://chatgpt.com/c/6b06fca4-b518-83ea-bfc7-d409947410ea

### HM and progression teaching

- Rock Climb – Professor Oak in Pallet Town - Remove HM reward script.

---

## Needs Design Decision

- **Apricorn regrowth clock** - Whether or not to tie tree regrowth to the accelerated clock
- **Safari Zone**
- **Swarms**
- **Rival Kanto Encounter locations**
- **New Apricorn tree locations**

---

## Lategame

- Rival Victory Road, Indigo Plateau - The intro sets Silver's hide flags at these locations. Verify which triggers still run and update the dialogue.

## Postgame

- **Battle Frontier prizes** - See [Items-1](DESIGN-ITEMS.md#bug-catching-contest-pokéathlon-and-battle-frontier).
- **Azure Flute reward and Arceus encounter** - Award the Azure Flute for registering all 17 Plates and connect the Ruins of Alph to the Arceus encounter at the Sinjoh Ruins. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Other Research Society completion rewards** - Restore repeatable TM10 for catching all 28 Unown forms, and decide and implement the reward for completing the 502-species Pokédex. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Tier 5 Research Society redemptions** - Enable token exchanges for the two Master Ball claims and six Mythical Pokémon opportunities. See [World-7 Tier 5 rewards](DESIGN-WORLD.md#planned-tier-5-rewards).
