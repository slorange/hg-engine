# Pokémon Wandering Heart — Release TODO

Work that must ship before **initial release**. [DESIGN-FUTURE.md](DESIGN-FUTURE.md) is intentionally out of scope here.

---

## Known bugs

| ID | Symptom | Notes |
| -- | ------- | ----- |
| **KB-26** | The post-battle evolution check skips a Pokémon that leveled up on the bench and was sent to the PC. | Let a party Pokémon gain enough shared EXP to evolve without entering battle. Replace it with a Pokémon from the PC and leave it in the PC until the battle ends. The original Pokémon should still get its evolution check. |

---

## Needs testing

Implemented or suspected-fixed items that still need an in-game playtest before they can be removed.

- **Mt. Moon — Silver** - Approach from Route 3 and Route 4 on separate saves. Check that the battle starts beside Silver, everyone faces correctly, and Silver walks away without getting stuck. Verify a loss allows a retry and a win prevents repeats, including on saves that beat him before this change.
- **Mt. Moon — rival progression** - Beat Silver after completing the Dragon’s Den double battle. Check that the double battle stays complete and Indigo Plateau rematches remain available on their usual days.
- **Mt. Moon Square** - Check the shopkeeper’s companion gives the Monday-night hint. Return on Monday night to see the Clefairy dance and collect the Moon Stone.
- **Routes 3 and 4** - Check Ander’s post-battle line makes no assumption about Johto and Hank explains full-party EXP. Pay $100 for the Route 4 ledge boost and confirm you can reach Mt. Moon from Cerulean.
- **Pewter City** - Beat Blue before challenging Brock. Enter Pewter Gym at different times of day and verify Brock is present for the first battle and rematches. Check Brock’s greeting, Jerry’s post-battle line and the old man’s dialogue on a Kanto start. Confirm the old man still gives the Silver Wing only once.
- **Route 27 — regional border** - Cross from both directions without a forced introduction. Talk to the guide for the border explanation. Check that Reena’s first battle and phone rematch no longer assume a New Bark start.
- **Route 27 — friendship house** - Check the new greeting and try the first conscious Pokémon at 149 and 150 friendship. Verify the woman gives TM37 Sandstorm once at 150 or higher.
- **Tohjo Falls — Earth Plate** - Enter the hidden room behind the waterfall and collect the Earth Plate beside the broken radio. Check that a full Bag allows a retry, the pickup stays gone after re-entry, and the Research Society registers the Plate. Verify the radio and Celebi/Giovanni scene still work when available.
- **Route 2 — Cut access** - Before badge two, travel between Viridian and Vermilion through Diglett’s Cave in both directions without Cut. Confirm the northern tree still forces the trip to Pewter through Viridian Forest until Cut is available.
- **Route 2 — research aide** - Before reporting research, check that the aide recommends the Pokémon Research Society at any Pokémon Center. Report one discovery, then verify the aide gives one Bottle Cap and never repeats the gift. Check that a full Bag allows a retry and that a save that received Sacred Ash can still claim the cap.
- **Viridian City** - Visit before Cinnabar with zero badges. Check Blue’s introduction, the Gym sign and the spectator. Verify Cameron offers photos when present, the Trainer House sign works, and neither interaction triggers Oak’s call. Confirm the rod guru and Dream Eater gift still work.
- **Cherrygrove City — Silver** - Approach the Route 29 crossing from each direction on separate saves. Verify Rival Silver appears without a naming prompt or Trainer Card scene, a loss allows a retry, and a win prevents repeats. Check that the guide, New Bark lab and Mom’s intro events stay skipped.
- **Pallet Town — Oak and Daisy** - Check the house sign and dialogue before and after earning Kanto badges. Verify Daisy still offers grooming and Blue’s number, beating Blue triggers no call from Oak, and Oak still evaluates the Pokédex and offers photos without giving Rock Climb or unlocking Mt. Silver.
- **Pallet Town — after Red** - Verify no starter scene or Poké Balls appear and Mr. Pokémon offers the Orb directly. Try an older save awaiting a starter by visiting Oak’s lab first. Confirm rematching Red leaves quest progress intact and Oak still gives the Jade Orb when eligible.
- **Route 29 ↔ Route 46 gatehouse** - With zero badges, walk through in both directions. Verify that neither crossing triggers a warning or forces a step back, and that both NPCs still give their usual advice.
- **Pickup ability** - After battles, verify that Pickup can grant one held item to a Pokémon with an empty slot and preserves any item already held. Check the reward cutoffs at levels 40 and 80 and verify that level 100 yields only Pokémon upgrades.

---

## World ([DESIGN-WORLD.md](DESIGN-WORLD.md))

- **Post-battle party heal timing** - Healing currently waits for the first overworld step to avoid battle-overlay crashes. Move recovery to the end of battle when returning to the field.
- **Remaining Arceus Plate locations** - Finalize and place Mind, Spooky, Zap, Stone, Flame, Toxic, and Sky, including the planned postgame gates. See [World-7 Plate research](DESIGN-WORLD.md#plate-research).
- Add a shiny icon to Pokémon in PC.

---

## Items ([DESIGN-ITEMS.md](DESIGN-ITEMS.md))

- **Pokéathlon prizes** - Update the prize exchange to stock the planned Pokéathlon rewards.
- **Additional Apricorn tree locations** - Add trees at new locations beyond the existing 60. Then reduce harvest rates from 3-5 to 2-3 Apricorns per harvest.

---

## Story Cleanup ([DESIGN-STORY.md](DESIGN-STORY.md))

### Services and items

- Copycat / S.S. Ticket story (partial) - Displaced-interior scripts still vanilla ([Story-1](DESIGN-STORY.md#story-1-starting-city-and-home))
- Steven (Gen 3 Champion) scenes - https://chatgpt.com/c/6b06fca4-b518-83ea-bfc7-d409947410ea

---

## Needs Design Decision

- **Apricorn regrowth clock** - Whether or not to tie tree regrowth to the accelerated clock
- **Safari Zone**
- **Swarms**
- **Kanto rival encounters** - Choose three Silver battles from the following — Route 22, Nugget Bridge, Lavender Town, S.S. Aqua, and the existing Mt. Moon. Consider their proximity when choosing.
- **New Apricorn tree locations**

---

## Lategame

- Rival Victory Road, Indigo Plateau - The intro sets Silver's hide flags at these locations. Verify which triggers still run and update the dialogue.

## Postgame

- **Battle Frontier prizes** - See [Items-1](DESIGN-ITEMS.md#bug-catching-contest-pokéathlon-and-battle-frontier).
- **Azure Flute reward and Arceus encounter** - Award the Azure Flute for registering all 17 Plates and connect the Ruins of Alph to the Arceus encounter at the Sinjoh Ruins. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Other Research Society completion rewards** - Restore repeatable TM10 for catching all 28 Unown forms, and decide and implement the reward for completing the 502-species Pokédex. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Tier 5 Research Society redemptions** - Enable token exchanges for the two Master Ball claims and six Mythical Pokémon opportunities. See [World-7 Tier 5 rewards](DESIGN-WORLD.md#planned-tier-5-rewards).
