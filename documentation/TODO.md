# Pokémon Wandering Heart — Release TODO

Work that must ship before **initial release**. [DESIGN-FUTURE.md](DESIGN-FUTURE.md) is intentionally out of scope here.

---

## Known bugs

| ID | Symptom | Notes |
| -- | ------- | ----- |
| **KB-26** | The post-battle evolution check skips a Pokémon that leveled up on the bench and was sent to the PC. | Let a party Pokémon gain enough shared EXP to evolve without entering battle. Replace it with a Pokémon from the PC and leave it in the PC until the battle ends. The original Pokémon should still get its evolution check. |
| **KB-27** | Visual glitches on the field screen that eventually lead to a blackout | Menu is still fine so I can save and restart so I've been ignoring this but it's been a bug since very early on in the romhack. Though it may be getting worse, hard to say. |

---

## Needs testing

Implemented or suspected-fixed items that still need an in-game playtest before they can be removed.

- **Cycling Road — Toxic Plate** - Check the hint in southwestern Fuchsia. Confirm Charles names the challenge before battle without a Yes/No prompt and finishes the ditch joke before handing over the Plate. Beat Charles first on Route 18 and verify he reports 11 left. Check the count after reloading, with one left and after beating all 11 Route 17 Bikers. Also try Charles last by talking and by walking into his sight. Check a loss, a full Bag and retry, prior wins on an older save, and no duplicate Plate after reentry. Confirm other trainers still use their usual dialogue.
- **S.S. Aqua** - Confirm the captain mentions Plates without giving an item before or after Blue, including on a repeat trip. Sail both directions without doing either quest. Start hide-and-seek, leave, return, find the girl on B1F and receive one Ability Patch. Test a full Bag and retry, a previous crossing on an older save, and the sailor battle before and after the search. Check that the reunion never announces the wrong port and the reward cannot repeat.
- **Silph Co.** - Test the elevator without Rotom and with Rotom leading, then check the appliance room and return trip.
- **Pallet Town — after Red** - Verify no starter scene or Poké Balls appear and Mr. Pokémon offers the Orb directly. Try an older save awaiting a starter by visiting Oak’s lab first. Confirm rematching Red leaves quest progress intact and Oak still gives the Jade Orb when eligible.
- **Pickup ability** - After battles, verify that Pickup can grant one held item to a Pokémon with an empty slot and preserves any item already held. Check the reward cutoffs at levels 40 and 80 and verify that level 100 yields only Pokémon upgrades.

---

## World ([DESIGN-WORLD.md](DESIGN-WORLD.md))

- **Post-battle party heal timing** - Healing currently waits for the first overworld step to avoid battle-overlay crashes. Move recovery to the end of battle when returning to the field.
- Add a shiny icon to Pokémon in PC.

---

## Items ([DESIGN-ITEMS.md](DESIGN-ITEMS.md))

- **Ability Capsule and Ability Patch messages** - Before using either item, name the Ability the Pokémon will lose and the Ability it will gain. After a successful change, repeat the new Ability’s name in the confirmation message.
- **Pokéathlon prizes** - Update the prize exchange to stock the planned Pokéathlon rewards.

---

## Other

- **[Eight regional evolutions](DESIGN-DATA.md#later-generation-and-regional-evolutions)** — Implement and test all eight methods on the existing forms. Make Barb Barrage available to Qwilfish, verify the daytime and nighttime Razor Claw branches, preserve existing evolutions, and update the Pokédex to cover all 510 species.
- Don't show stat popup on level up

---

## Kanto Pass

### Story Cleanup ([DESIGN-STORY.md](DESIGN-STORY.md))

- S.S. Ticket story (partial) - Check the displaced interior scripts ([Story-1](DESIGN-STORY.md#story-1-starting-city-and-home)).
- Steven (Gen 3 Champion) scenes - https://chatgpt.com/c/6b06fca4-b518-83ea-bfc7-d409947410ea
- Any dialog references to Team rocket/Power Plant quest or coming from Johto

### Rival Fights
- **Kanto rival encounters** - Choose three Silver battles from the following — Route 22, Nugget Bridge, Lavender Town, S.S. Aqua, and the existing Mt. Moon. Consider their proximity when choosing.

### Arceus Plate Locations
- Place the final Plate, Sky, outside Mt. Silver. See [World-7 Plate research](DESIGN-WORLD.md#plate-research).

## Additional Cleanup
- All references to starting in Newbarktown
- All methods to acquire gym leader phone numbers. Look into these one at a time, we like gym leaders being out in the world, but we don't need the phone numbers for rematch. We also don't like having them missing from their gyms, so even if they're out there we want them available in the gym.

---

## Needs Design Decision

- **Apricorn regrowth clock** - Whether or not to tie tree regrowth to the accelerated clock
- **Safari Zone**
- **Swarms**

---

## Lategame

- Rival Victory Road, Indigo Plateau - The intro sets Silver's hide flags at these locations. Verify which triggers still run and update the dialogue.

## Postgame

- **Battle Frontier prizes** - See [Items-1](DESIGN-ITEMS.md#bug-catching-contest-pokéathlon-and-battle-frontier).
- **Separate Blackthorn and Battle Frontier shops** - Give each shop its own inventory so Blackthorn’s themed stock can change independently of the Battle Frontier.
- **Azure Flute reward and Arceus encounter** - Award the Azure Flute for registering all 17 Plates and connect the Ruins of Alph to the Arceus encounter at the Sinjoh Ruins. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Other Research Society completion rewards** - Decide and implement rewards for catching all 28 Unown forms and completing the 502-species Pokédex. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Tier 5 Research Society redemptions** - Enable token exchanges for the two Master Ball claims and six Mythical Pokémon opportunities. See [World-7 Tier 5 rewards](DESIGN-WORLD.md#planned-tier-5-rewards).
