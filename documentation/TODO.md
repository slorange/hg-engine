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

- **Routes 11 and 12** - Check the gate guard’s Route 2 directions, both outdoor signs, Cameron and Fisherman Barney’s post-battle line. Enter and leave the fishing house freely. Verify the single indoor guru gives the Old Rod first, counts down to the Good and Super Rods at 5 and 15 Water families, shares progress with other gurus and never duplicates a rod.
- **Trainer caps** - Check 15 badges still gives level 70 Gym Leaders. At 16, check ordinary trainers at 71–75, Gym rematches and other Silver fights at 75, Victory Road Silver and the League at 80, and player cap 80. After becoming Champion, verify the player can exceed 80 while Gym rematches stay at 75 and League rematches stay at 80.
- **Viridian Forest and Azalea Gym** - Enter the forest from both ends before and after earning the Hive Badge. Check Bugsy appears only after the badge, including before becoming Champion, mentions Leafeon and Ilex Forest, and never offers a phone number. On Thursday and another day, verify the Gym puzzle, first battle and rematch remain available.
- **Cinnabar and Seafoam Gym** - Check Blaine is always in the Gym, including on Tuesday and Thursday, and absent on Cinnabar before the Volcano Badge. Check the six-Trainer puzzle, updated guide, TM choice and rematch. After earning the badge, try the Flame Plate with a full Bag, then retry. Check his farewell, same-visit photo, disappearance after reentry and no duplicate reward. Test the two signs and ferry.
- **Seafoam B4F and Routes 20–21** - Check Articuno is absent at nine badges and present at ten without Champion status. Verify level 50, fleeing and returning, losing, knockout and Hall of Fame respawn, and permanent absence after capture. Check Lori’s introduction on Route 20 and Tyson’s post-battle line on Route 21.
- **Celadon Condominiums** - Visit Game Freak with no badges, check for no forced scene and get GB Sounds once. Check the rooftop story by day and at night using the in-game clock, including a full Bag and Spell Tag retry. Walk behind the house to the northeast Poké Ball with six Pokémon, then return with room. Verify a level 10 Eevee joins directly and the ball stays gone after reentry and reload.
- **Celadon leaders** - Check each pair with one and both badges on different weekdays. Start the street scene from either Erika or Jasmine and the 4F argument from either Falkner or Janine. Try both answers on separate saves. Verify no phone prompts, no repeats, Erika and Falkner photos, and all four Gym rematches.
- **Celadon shops and dialogue** - Check the pond, Erika’s intro, both sides of the Porygon joke and the 4F/5F stock hints. Redeem the Amulet Coin and confirm TM10 is absent from the prize menu and random pickups. Check wild Unown still hold TM10.
- **Cycling Road and Fuchsia Gym** - Check Biker Reese’s opening, post-battle and rematch lines. Beat Janine before facing Koga on a Kanto start. Check her Soul Badge speech and the Gym guide’s congratulations.
- **Route 19** - Visit the south gate before and after Blaine. Verify the same coast directions, open beach and working ferry both times.

- **Cycling Road — Toxic Plate** - Check the hint in southwestern Fuchsia. Confirm Charles names the challenge before battle without a Yes/No prompt and finishes the ditch joke before handing over the Plate. Beat Charles first on Route 18 and verify he reports 11 left. Check the count after reloading, with one left and after beating all 11 Route 17 Bikers. Also try Charles last by talking and by walking into his sight. Check a loss, a full Bag and retry, prior wins on an older save, and no duplicate Plate after reentry. Confirm other trainers still use their usual dialogue.

- **Vermilion** - Check the Mart and pier dialogue on a Kanto start. Keep the southern house’s distant-town line. Confirm the captain mentions Plates without giving an item before or after Blue, including on a repeat trip.
- **S.S. Aqua** - Sail both directions without doing either quest. Start hide-and-seek, leave, return, find the girl on B1F and receive one Ability Patch. Test a full Bag and retry, a previous crossing on an older save, and the sailor battle before and after the search. Check that the reunion never announces the wrong port and the reward cannot repeat.
- **Diglett’s Cave** - Check Brock before and after the Boulder Badge at different times. Decline the Bonsly trade for a photo, then trade for Thunder Fang Rhyhorn. Confirm photos still work on reentry, no second trade or phone prompt appears and Brock remains in Pewter Gym.
- **Silph Co.** - Test the elevator without Rotom and with Rotom leading, then check the appliance room and return trip.
- **Magnet Train** - On separate saves take the first ride from Saffron and Goldenrod before meeting Copycat. Check normal ticket dialogue, no Power Plant announcement and successful travel both ways. Check the outdoor directions in Saffron on a Kanto start.
- **Route 10 — Zapdos** - With nine badges including Blue’s, check that Zapdos is absent and the Manager describes occasional trouble. With ten badges and Blue unbeaten, check that the Manager says Zapdos is outside. On a separate run, encounter it at level 50 without speaking to the Manager first.
- **Routes 24 and 25** - Talk to both people on the bridge and read the Sea Cottage sign. Beat the six Trainers and Pat, then check Kevin gives one Nugget and battles. Revisit the cape when Misty is there with and without a Water-type lead. Check the photo offer and fallback dialogue without a phone registration prompt or scheduled rematch.
- **Pallet Town — after Red** - Verify no starter scene or Poké Balls appear and Mr. Pokémon offers the Orb directly. Try an older save awaiting a starter by visiting Oak’s lab first. Confirm rematching Red leaves quest progress intact and Oak still gives the Jade Orb when eligible.
- **Route 29 ↔ Route 46 gatehouse** - With zero badges, walk through in both directions. Verify that neither crossing triggers a warning or forces a step back, and that both NPCs still give their usual advice.
- **Pickup ability** - After battles, verify that Pickup can grant one held item to a Pokémon with an empty slot and preserves any item already held. Check the reward cutoffs at levels 40 and 80 and verify that level 100 yields only Pokémon upgrades.

---

## World ([DESIGN-WORLD.md](DESIGN-WORLD.md))

- **Post-battle party heal timing** - Healing currently waits for the first overworld step to avoid battle-overlay crashes. Move recovery to the end of battle when returning to the field.
- Add a shiny icon to Pokémon in PC.

---

## Items ([DESIGN-ITEMS.md](DESIGN-ITEMS.md))

- **Ability Capsule and Ability Patch messages** - Before using either item, name the Ability the Pokémon will lose and the Ability it will gain. After a successful change, repeat the new Ability’s name in the confirmation message.
- **Pokéathlon prizes** - Update the prize exchange to stock the planned Pokéathlon rewards.
- **Additional Apricorn tree locations** - Add trees at new locations beyond the existing 60. Then reduce harvest rates from 3-5 to 2-3 Apricorns per harvest.

---

## Pokémon and evolutions

- **[Eight regional evolutions](DESIGN-DATA.md#later-generation-and-regional-evolutions)** — Implement and test all eight methods on the existing forms. Make Barb Barrage available to Qwilfish, verify the daytime and nighttime Razor Claw branches, preserve existing evolutions, and update the Pokédex to cover all 510 species.

---

## Kanto Pass

### Story Cleanup ([DESIGN-STORY.md](DESIGN-STORY.md))

- S.S. Ticket story (partial) - Check the displaced interior scripts ([Story-1](DESIGN-STORY.md#story-1-starting-city-and-home)).
- Steven (Gen 3 Champion) scenes - https://chatgpt.com/c/6b06fca4-b518-83ea-bfc7-d409947410ea
- Any dialog references to Team rocket/Power Plant quest or coming from Johto

### Rival Fights
- **Kanto rival encounters** - Choose three Silver battles from the following — Route 22, Nugget Bridge, Lavender Town, S.S. Aqua, and the existing Mt. Moon. Consider their proximity when choosing.

### Apricorn locations
- Johto has 17 locations, to Kanto's 6 (and one in between)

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
