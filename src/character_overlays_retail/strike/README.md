# Strike (character 1)

All of Strike's overlay: 28 routines (12,476 bytes), its data block and its variables. All 28 give retail's exact bytes
with the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `strike.h` | types, variables and routines, each with its offset in the overlay |
| `overlay.c` | the routines, in retail's order; two of them come from `../shared/` |
| `data.c` | the constants and the data block |
| `commands.inc` | his button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 107 child 1 (P1, loaded at `801CC510`) and row 108 child 0 (P2, `801D3B64`). The second
costume's files (rows 179 and 180) hold the same bytes.

## What he does

**The attack breaks the screen.** It is a state machine with two slots, so that a second attack can start while the first
one still ends:

1. **Crack** (as long as the attack is announced): a crack opens in the air at his hand and turns, and sparks fly round
   the target, four new ones a frame.
2. **Judge:** was the target hit? A miss ends the attack.
3. **Shatter:** after a hit the screen breaks into 56 half-transparent shards. They were laid out when the attack started,
   in eight rough rings round the screen's centre. Each frame a shard moves a quarter of its distance from the centre
   sideways and an eighth up or down, so the outer ones are faster.
4. **Wait** 64 updates, **end**, and back to **idle**.
5. **Counter:** if the target countered, attacker and target change places. The sparks fly round Strike for a while, the
   screen flashes white, and the attack is judged again.

When two Strikes hit each other, only the one on side 0 breaks the screen. On stage 11 the overlay also tells the stage.

**Hands, colours, arms, face.** His clips send events that choose one of three shapes for each hand, put something in the
hand, copy one of two palettes to the row the model uses, show one of two faces, and make an arm spin.

## Worth knowing

- **Slot 1 takes every attack.** `Strike_AttackStart` looks at slot 0 and uses slot 1 while slot 0 is idle; nothing ever
  starts slot 0.
- **One shard is read from behind its array.** The last shard takes a corner that does not exist. The bytes there are
  whatever lies next on the stack. Nobody sees it: the drawing loop leaves that shard out.
- **A spark's fourth halfword is never set.** Retail copies what the stack held, and nothing reads it. The behaviour units
  leave these bytes and the corner above out of the comparison.
- **Not known:** two event codes that do nothing. The compiled `switch` shows that there were some, not their numbers.
