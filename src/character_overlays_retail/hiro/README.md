# Hiro (character 8)

All of Hiro's overlay: 44 routines (17,184 bytes), its data block and its variables. All 44 give retail's exact bytes with
the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `hiro.h` | types, variables and routines, each with its offset in the overlay, and the numbers the shared files ask for |
| `overlay.c` | the routines, in retail's order; 30 of them come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | the button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 95 child 1 (P1, loaded at `801CC510`) and row 96 child 0 (P2, `801D3B64`). The second costume's
files hold the same bytes.

## The attack: a card

It is Hustle Kong's, routine for routine, so it is in `../shared/card.c` and told in `../hustle_kong/README.md`. Hiro's own
numbers: the sound of a hit (`0x1805`), the texture (number 1 of his records) and the node of his hand.

## The two things he can lose

His prop is a model of its own with two nodes. It has no clip; the events of his dance move it.

**From his hand.** Event 1810 hangs node 0 on his hand. At 1811 he lets go: the game notes where it is and how it is turned,
makes the model 16 times smaller and draws it by itself with a scale of its own. An angle grows by 24 in each frame. Up to a
quarter turn (`0x400`, 43 frames) the thing sinks by 768 along a sine; from there to half a turn it sinks to the floor. All the
time it moves on along z, 18 in each frame.

**From his head** (second costume only). At 1820 or 1821 his head changes to the one without it, and node 1 falls to the floor
in 32 frames and turns as it falls. This happens once in a match.

## The smoke that nobody sees

After each pose the chance is 1 in 256 that smoke starts at his head. `Hiro_SmokeStart` notes the place, and that is all: nothing
calls the two routines that would show it. `Hiro_SmokeAnimate` is complete: 20 pictures of 4 frames, twice over, first growing
upwards and then fading. `Hiro_SmokeFrame` changes a palette for it.

## The rest

- **Hands:** the events 1..3 and 1800 choose the shape of one hand, 4..6 and 1801 that of the other.
- **Face:** 101..103 show one of three pictures of one eye, 104..106 of the other; only his first costume has them. The blink is
  Comet's and Shorty's (`../shared/blink.c`): 303 and 304 are winks, and 302 stops the blinks that start by chance.
- **Head:** 1802 and 1803, with and without the thing on it.
- **Pad:** 901..903 are the events that shake the pad of a player in a match.
- **Nodes:** numbered as in Capoeira's models (`../shared/node_map.c`).

## Worth knowing

- **The thing from his head should drift along z, and never does.** `Hiro_FlightDraw` asks for the events 1600 and 1601, but
  1820 and 1821 are the ones that start it. They were probably renumbered in one place only.
- **Two of the prop's events cannot come from a clip.** 1812 (the hand's thing at its full size again) and 1823 (the one on his
  head is back) are in `Hiro_PropEvent`, but `Hiro_Event` does not pass them on, and nothing else in this overlay sends them.
- **The smoke stays "on" for the rest of the match** once it has started, since only the routine that draws it ends it.

What it looks like was read from the code only.
