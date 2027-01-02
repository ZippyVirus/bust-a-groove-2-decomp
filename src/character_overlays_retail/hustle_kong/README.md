# Hustle Kong (character 17)

All of Hustle Kong's overlay: 35 routines (11,548 bytes), its data block and its variables. All 35 give retail's exact
bytes with the retail compiler (CC1PSX 2.95.2), for both sides, and so does the data block.

| File | What is in it |
|---|---|
| `hustle_kong.h` | variables and routines, each with its offset in the overlay, and the numbers the shared files ask for |
| `overlay.c` | the routines, in retail's order; 30 of them come from `../shared/` |
| `data.c` | the module number and the data block |
| `commands.inc` | the button commands, by name and as buttons |

On the disc: `BUST2.BIN` row 115 child 1 (P1, loaded at `801CC510`) and row 116 child 0 (P2, `801D3B64`). The second
costume's files hold the same bytes.

## The attack: a card

Hiro has the same attack, so it is in `../shared/card.c`. Nine small routines are its states, and a table calls the one
whose turn it is:

1. **Hold.** The card is in the hand, at half its size, until 20 frames before the attack is judged.
2. **Throw.** It flies to a place in front of the camera, on the opponent's side. An angle grows by more in each frame: after
   the 20 frames it is `0x71B7E`, a little less than the quarter turn `0x80000`. How much of the way is done is the sine of
   it (98% at the end); the height is a smaller sine wave, twice as fast.
3. **Judge.** Hit, miss or countered.
4. **Hit.** The card lies flat on the screen over the opponent for half the attack's time. Its corners' ribbons fly apart.
5. **Fall.** It drops out of the picture, and the ribbons go out.
6. **Counter.** The card circles the dancer who countered, once in 64 frames, and is thrown back from there.
7. **Miss.** It lies flat for a moment, without the ribbons flying apart.

"Idle" and "done" are the other two. There are two slots, so a second attack can start while the first still ends; they share
one card.

**The ribbons.** Each corner of the card remembers its last seven places on the screen. Between neighbouring corners the game
draws bands from one place to the next, in rainbow colours that get darker with age.

**Front and back.** The game takes two edges of the card on the screen and looks at the sign of their cross product. One sign
means the picture is seen, the other the white back.

His own numbers: the sound of a hit (`0x2103`), the texture (number 2 of his records, two pictures side by side), and the
node of his hand.

## The rest

- **Hands:** the events 1..3 choose one of three shapes for one hand, 4..6 for the other.
- **Face:** 101..103 show one of three shapes of the eyes: open, half shut, shut. A blink starts by chance, 1 in 256 for each
  frame; it is Columbo's, and so is what calls it (`../shared/blink_plain.c`, `post_pose.c`).
- **Pad:** 901..903 are the events that shake the pad of a player in a match.

## Worth knowing

- **The ribbons must be equally long.** `RibbonsSpread` counts by the first one and walks back through all four. They always
  grow together, so this holds in the game; with other lengths it would write in front of a ribbon.
- **The time of a fall and of a miss runs twice as fast:** both add the frame step twice.
- **The card faces along its way.** The step it has just made, as a direction, is one row of its rotation.

What it looks like was read from the code only.
