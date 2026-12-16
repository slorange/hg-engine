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

- **Saffron — Copycat** - With Mom’s Pass, visit the Vermilion Fan Club before and after talking to Copycat. Only her request should make the Clefairy doll available. Take it, leave the club without a Steven or Lati event, then save and reload. Confirm the member cannot give a second doll.
- **Copycat — Mind Plate** - Try returning the doll with a full item pocket. Keep the Lost Item until the Plate fits. Verify the doll reappears in her room, the Lost Item is gone, the Pass still works and the Society registers the Plate. Revisit Copycat, her mother and the neighbor. Check both player appearances for mimicry and no repeat gift.
- **Route 7 and Silph Co.** - Check the Celadon gate guard’s Game Corner and Saffron Mart directions. Use an Up-Grade on Porygon and a Dubious Disc on Porygon2. Confirm the Silph guard gives only a Rotom hint. Test the elevator without Rotom and with Rotom leading, then check the appliance room and return trip.
- **Saffron Gym and Dojo** - Check Sabrina is in the Gym on Monday and Friday as well as during a scheduled Dojo rematch on an older save. Check the guide’s type advice, teleporters and direct rematch. Talk to the Black Belt before and after defeating Kiyo. For a Saffron start, check Mr. Psychic still gives TM29 through the New Bark house.
- **Magnet Train** - On separate saves take the first ride from Saffron and Goldenrod before meeting Copycat. Check normal ticket dialogue, no Power Plant announcement and successful travel both ways. Check the outdoor directions in Saffron on a Kanto start.
- **Routes 5 and 6 — Underground Path** - Before visiting the Power Plant, enter from each end and walk through in both directions. Check both signs, the northern entrance NPC and the two hidden items. Verify the Route 5 Training Camp and Route 6 twins still work.
- **Underground Path — Uncle Rage** - Talk to him without a RageCandyBar. Try a full Bag, then make room and collect TM64 Explosion. Check the countdown and Ka-Boom, then reenter from the other end and confirm he only talks about the echo. If carrying a RageCandyBar, verify he leaves it alone.
- **Saffron gates and Route 8** - Visit with zero badges. Check that the Route 5 guard keeps his dating questions without assuming a Johto start. Battle Harris and Tyrone and check their follow-up lines. Confirm both Route 7 and Route 8 Underground Path doors stay sealed.
- **Lavender — House of Memories** - Talk to Mr. Fuji with the first conscious Pokémon at 219 and 220 friendship. Try a fainted lead and a full Bag. Make room and confirm he gives the Spooky Plate once, returns to his original greeting and the Society registers the Plate.
- **Lavender — Radio Station** - Visit before the Power Plant. Check that one Director is present, the guard explains the staff-only floors and the Music Director mentions the EXPN Card. Get the free upgrade, tune in to Kanto broadcasts and revisit both directors. Confirm no repeated gift or Rocket and power outage references.
- **Lavender — town and Mart** - Check the outdoor flute story and the Mart’s Pokémon Center crafting hint. Verify the Name Rater still works and the Volunteer Pokémon House still directs visitors to Mr. Fuji.
- **Route 10 — Zapdos** - With nine badges including Blue’s, check that Zapdos is absent and the Manager describes occasional trouble. With ten badges and Blue unbeaten, check that the Manager says Zapdos is outside. On a separate run, encounter it at level 50 without speaking to the Manager first.
- **Power Plant — Zap Plate** - Flee or lose, then return and confirm Zapdos is available and the Manager gives no reward. Test capture and knockout separately. Try claiming the Plate with a full Bag, make room and collect it exactly once. After entering the Hall of Fame, check that only a knocked-out Zapdos returns and the Manager gives no duplicate.
- **Power Plant — staff and Surge** - Check the magnetic evolution hints and trade Dugtrio for Magneton. After catching Zapdos, visit Route 10 and Vermilion Gym between 9 AM and noon. Surge should stay in the Gym, offer no phone registration and remain available for direct rematches. Verify the Gym puzzle before the first win.
- **Rock Tunnel — Stone Plate** - On B1F, check that the southwest item ball cannot be reached before smashing a rock. Try each approach on separate saves. Verify the ball always gives the Stone Plate, stays gone after reentry and leaves the other pickups independent.
- **Fishing Gurus — rod progression** - Visit the gurus on Routes 12, 32, 34 and 44, in Olivine, Viridian, Vermilion and Fuchsia, and at the Route 24/25 boundary from both sides. Earn the Old, Good and Super Rods at different sites. Check that progress carries over and repeat visits never duplicate a rod. Test the Route 44 ferry separately.
- **Fishing Gurus — Johto interactions** - Read the Route 34 signs, collect Kate’s Pixie Plate and check that the Day Care introduction stays skipped. In Olivine, talk to the sailors and walk past the Gym without triggering the rival or phone scenes. Try Cameron at both locations when present.
- **Fishing Gurus — Kanto interactions** - Read signs and try Cameron when present on Route 12 and in Fuchsia and Vermilion. Check Fuchsia’s shard trades. With the Suicune chase active, trigger the Vermilion encounter and verify that Eusine’s scene finishes and the chase advances.
- **Cerulean City and Gym** - On a new save, visit before the Power Plant. Check the Misty fan, east house, Gym guide, Diana, Joy and Misty for stale theft, date or Johto references. Check both statues before and after victory, the TM choice and direct rematch. No Rocket or Machine Part should appear.
- **Routes 24 and 25** - Talk to both people on the bridge and read the Sea Cottage sign. Beat the six Trainers and Pat, then check Kevin gives one Nugget and battles. Revisit the cape when Misty is there with and without a Water-type lead. Check the photo offer and fallback dialogue without a phone registration prompt or scheduled rematch.
- **Cerulean Cave** - Check that the guard blocks entry after beating Blue and again with all 16 badges before entering the Hall of Fame. Return as Champion and verify the entrance is clear, matching Mt. Silver.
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
- **Cherrygrove City — Silver** - Approach the Route 29 crossing from each direction on separate saves. Verify Rival Silver appears without a naming prompt or Trainer Card scene, a loss allows a retry, and a win prevents repeats. Check that the guide, New Bark lab and Mom’s intro events stay skipped. - Test failed, character becomes unmovable but no Silver appears.
- **Pallet Town — Oak and Daisy** - Check the house sign and dialogue before and after earning Kanto badges. Verify Daisy still offers grooming and Blue’s number, beating Blue triggers no call from Oak, and Oak still evaluates the Pokédex and offers photos without giving Rock Climb or unlocking Mt. Silver.. - Playtest Note: Thinking we should remove the day of the week requirement for her grooming.
- **Pallet Town — after Red** - Verify no starter scene or Poké Balls appear and Mr. Pokémon offers the Orb directly. Try an older save awaiting a starter by visiting Oak’s lab first. Confirm rematching Red leaves quest progress intact and Oak still gives the Jade Orb when eligible.
- **Route 29 ↔ Route 46 gatehouse** - With zero badges, walk through in both directions. Verify that neither crossing triggers a warning or forces a step back, and that both NPCs still give their usual advice.
- **Pickup ability** - After battles, verify that Pickup can grant one held item to a Pokémon with an empty slot and preserves any item already held. Check the reward cutoffs at levels 40 and 80 and verify that level 100 yields only Pokémon upgrades.

---

## World ([DESIGN-WORLD.md](DESIGN-WORLD.md))

- **Post-battle party heal timing** - Healing currently waits for the first overworld step to avoid battle-overlay crashes. Move recovery to the end of battle when returning to the field.
- Add a shiny icon to Pokémon in PC.

---

## Items ([DESIGN-ITEMS.md](DESIGN-ITEMS.md))

- **Pokéathlon prizes** - Update the prize exchange to stock the planned Pokéathlon rewards.
- **Additional Apricorn tree locations** - Add trees at new locations beyond the existing 60. Then reduce harvest rates from 3-5 to 2-3 Apricorns per harvest.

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
- Finalize and place Flame, Toxic, and Sky. See [World-7 Plate research](DESIGN-WORLD.md#plate-research).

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
- **Azure Flute reward and Arceus encounter** - Award the Azure Flute for registering all 17 Plates and connect the Ruins of Alph to the Arceus encounter at the Sinjoh Ruins. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Other Research Society completion rewards** - Restore repeatable TM10 for catching all 28 Unown forms, and decide and implement the reward for completing the 502-species Pokédex. See [World-7 completion rewards](DESIGN-WORLD.md#planned-completion-rewards).
- **Tier 5 Research Society redemptions** - Enable token exchanges for the two Master Ball claims and six Mythical Pokémon opportunities. See [World-7 Tier 5 rewards](DESIGN-WORLD.md#planned-tier-5-rewards).
