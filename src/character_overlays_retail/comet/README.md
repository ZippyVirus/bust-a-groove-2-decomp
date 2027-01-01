# Comet (character 2)

All of Comet's overlay: 49 routines (21,264 bytes), its data block and its variables. All 49 give retail's exact bytes with
the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `comet.h` | types, variables and routines, each with its offset in the overlay |
| `overlay.c` | the routines, in retail's order; the first 38 come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | the button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 91 child 1 (P1, loaded at `801CC510`) and row 92 child 0 (P2, `801D3B64`). The second
costume's files (rows 163 and 164) hold the same bytes.

## The attack: a cage

It is in `../shared/cage.c`, because Sushi Boy has it too. It is a state machine with two slots, so that a second attack can
start while the first one still ends. `f` is the number of frames the attack was asked to take.

| State | Until | What happens |
|---|---|---|
| Rise | `f/2` | a sparkle rises from the attacker's hand in each frame (up to 48) |
| Fly | `3f/4` | each sparkle goes a quarter of the way to the opponent in each frame; then six rings start above it |
| Drop | `f` | the rings fall, lie down on the floor and spread for 32 frames |
| Judge | at once | hit, missed or countered? |
| Shrink | `f/4` | the opponent and its companion get smaller by 1/16 in each frame, then vanish in flashes |
| Hop | `9f/4` | in their place hop small pictures, one of four kinds each |
| Hop and glow | `5f/2` | the pictures change; kind 1 throws sparks, kind 2 has three flames |
| Grow | full size | the dancers are drawn again and grow by 1/16 in each frame |
| Rest | `13f/4` | the time runs twice as fast, then the slot is free |
| Miss | `f` | the rings finish on the floor, then Rest |
| Counter | `3f/4` | all sparkles burst, attacker and target change places, and new rings fall on the new target: back to Drop |

The times count from where the timer was last set to 0: at the start, by Judge and by Grow. Divisions round down.
On stage 11 the overlay also tells the stage.

**The small picture's height** is a bounce: its speed falls by 1 (and 1/85 of its size) in each frame, and the floor sends it
back with a sixteenth of it.

**A ring** is eight points around a middle, each from the one before by an eighth of a turn, and the same eight points 250
higher. Between neighbours stands one half-transparent picture, so a ring is eight of them.

## The rest

- **Hands:** events of the clips (1..6, 1200, 1201) choose one of four shapes for each hand.
- **Face:** 101..106 copy one of three shapes over each eye, 201 and 202 one of two over the mouth. The mouth changes every
  120 frames. A blink starts by chance, 1 in 256 for each frame; 301 and 302 turn that on and off, 303 and 304 are winks.
- **The model is drawn here,** by one routine for each costume. Each walks over the tree of nodes and draws some of them
  nearer to the viewer: the fifth one by 16 steps in costume 1, four others by 8 steps in costume 2.

## Worth knowing

- **Each side's source named its own texture array.** P2's code starts from `8005330C` with P1's offsets, where one array
  `[side][record]` would give other offsets. `CAGE_TEX` in `comet.h` therefore depends on the side.
- **The loops over the two targets read a third.** They fetch the next dancer before they count. What lies there is never
  used, but the C has to declare it: a modern compiler may otherwise take the loop for an endless one.
- **Looking for a free flash has no end.** `FlashAdd` asks only afterwards whether the record it found is one of the sixteen.
- **A ring point's fourth halfword is never set.** Retail copies what the stack held, and nothing reads it. The behaviour
  units leave these bytes out of the comparison.
- **Left over:** the burst of a counter stores a goal for every sparkle that nothing reads, and one word of the data block
  (`comet_unused`) belongs to no routine.
- **Not known:** whether the names of the 13 node numbers in `Comet_Setup` are the original's. They fit the compiler's order.

What it looks like was read from the code only.
