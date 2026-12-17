# Pokémon Wandering Heart — Archived Design Ideas

These proposals are shelved. Their original descriptions are preserved for reference in case we revisit them. They have no place on the current roadmap or in the [future priority rankings](DESIGN-FUTURE.md#priority).

## Sections

- [Archive-1. Full Moon system](#archive-1-full-moon-system) (formerly Future-2)
- [Archive-2. Unlimited learned moves](#archive-2-unlimited-learned-moves) (formerly Future-3)

---

# Archive-1. Full Moon system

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

# Archive-2. Unlimited learned moves

Long-term desired design:

> **Pokémon retain every move they learn rather than being restricted to four moves.**

Learning a fifth move does not require permanently forgetting a previous one — genuinely more than four stored moves, not merely picking four before each battle from a larger list.

Expected to be technically difficult. Potentially affected: Pokémon data structures, save format, box storage, battle and move-selection UI, AI, move learning, evolution, scripts, and HGSS/HG-Engine assumptions.
