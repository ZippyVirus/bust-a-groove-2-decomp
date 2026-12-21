# Robo-Z Gold (BAG2 id 11): retail overlay reconstruction

`overlay.c` is every routine of Robo-Z Gold's character overlay as readable C (53 routines), with its read-only data
(three vectors; GCC makes its own jump tables), its data block (one global per field: the attack's state-routine table,
the flash and smoke cells, the command lists in `commands.inc`) and its bss (one global per field), one source for both
sides. The turned sprite routine is the same instructions as Shorty's and comes from `../bag2_sprites.c`. Retail
reconstruction of USA BAG2 (BUST2.BIN rows 103 / 104, costume 2 byte-identical), checked routine by routine against
the untouched retail bytes by BAG2CE's `tools/test_bag2_character_overlays.py` (row Robo-Z Gold). The harness and the captures
stay in the BAG2CE repository for now.

## What Robo-Z Gold's overlay does, in plain words

**His attack: the ball.** Each request runs on one of two channels, an eleven-state machine whose routines sit in a
table in the data block. Black energy gathers at his hand (particles that brighten as they fly in) while four electric
bolts close in round the opponent. Three eighths in, the ball (a prop model) appears at his hand; it is thrown up,
then steers onto the opponent, trailing turned sprites, and lands. On the judged frame:

- a **hit** bursts the ball: debris flies and falls, and a flash grows through sixteen cells;
- a **miss** ends the channel half a request later;
- a **counter** swaps the pairs: the ball keeps landing for 16 frames, then is thrown again at a quarter speed.

On screen the "ball" is his giant golden fist, and the bolts are a red reticle with brackets that change colour round
the opponent (states 3 to 6). A hit ends in a burst of flame with the opponent down.

**What starts it.** His attack clip (physical clip 74, logical clip 0x6E) carries the events: frame 1 sends event 0x10,
which reaches `AttackEvent` through `Actor_SendAttackEvent` (800306B4, its one caller is `Anim_StepClip` 8002AF60),
and plays his shout 0x1B0B; frame 10 sends hand event 5; frame 29 plays the servo sound 0x1B01. The overlay itself
plays 0x1B09 (charge), 0x1B07 (throw) and 0x1B08 (burst).

**His motions.** His clips send hand codes the overlay turns into motions: a part of his model (node 12; which part
is Unknown) shrinks away in 16 frames (its scale words follow sin(angle) as the angle goes from a quarter turn to a
half turn: 0x1000, 0x0FEC, 0x0FB1 ... down to 0; in Dance View it is hidden from the start), he spins his head two
turns, takes off on a rocket (sparks, then smoke, then the head node flies off and comes back), and on stage 11, on
its side, sinks into the floor shaking, among rising rings of light.

**Event.** Arm A (node 15) and arm B (node 18) swap hand shapes; code 0x834 shakes the camera for 24 frames; 0x835 /
0x836 set and clear a flag on nodes 19, 21, 23 and 39.

## Evidence

| Claim | Evidence | Level |
|---|---|---|
| 53 routines tile the code +0xC0..+0x4C54 (the census's +0x36CC was a case of SmokeAdd's switch; +0xAA4, reached only from the state table, was a gap) | Ghidra (task-owned project; both switches attached) | Confirmed (static) |
| Sprite is Shorty's instructions; GetActors / SwapActors / AttackEvent Tsutomu's | masked word comparison | Confirmed |
| P1 and P2 are one source; costume 2 = costume 1 | suite `test_layout_and_sides` (seven per-side words: his texture record set, the ball's prop model) | Confirmed |
| Every routine behaves as retail | 53 routines x 100 seeds x both sides, calls, return values and RAM equal | Behavioural equivalence on the cases tried |
| Tests are sensitive | mutation check, see `notes/bag2_character_decomp_20261205/PROGRESS.md` | Evidence |
| What the attack looks like | retail disc, cold boot, Gold (P1) against Comet: states 1,2,3,4,5,6,9,10,0 over a 113-frame request; screenshots in the BAG2CE note `rzg_gold_attack_20261221` | Confirmed (one hit; miss and counter not observed) |
| What his other motions look like on screen | read from the code only | Likely (not observed) |
| Exact bytes | BAG2CE `python tools/psyq_match.py --bag2-character roboz_gold` (PsyQ CC1PSX 2.95.2 -O2 -G0, as the original; the SDK is not in the repository): 13 of 53 routines compile to the retail words (GetActors, SwapActors, AttackReset, StateIdle, StateEnd, StateMiss, ChargeAdd, BurstStart, Steer, MotionDraw, Shrink, PrePose, PostPose) | Exact match for those; the rest behavioural only |

Retail details kept: ChargeAdd and DebrisAdd search for a free particle without a bound; the flash's frame is one
16.16 word (any fraction moves it to the next cell); StateHit turns an offset eight times and never uses it; BallDraw
leaves the scale vector's pad unset (the suite's Object_BuildMatrices stub reads x, y, z only).
