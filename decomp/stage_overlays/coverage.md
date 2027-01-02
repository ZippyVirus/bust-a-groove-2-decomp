# Stage overlays

Each stage has one code overlay at `0x801DB1B8` (13 modules, 443,012 bytes of code). `src/stage_overlays_retail/shorty/`
holds 77 routines of Shorty's stage (BUST2.BIN entry 242 item 0): all 36,028 code bytes.
`bio/` holds all 62 routines of Bi-O's stage (entry 231 item 0): all 29,400 code bytes.
`capoeira/` holds all 55 routines of Capoeira's stage (entry 232 item 0): all 29,632 code bytes.
`comet/` holds all 78 routines of Comet's stage (entry 233 item 0): all 35,336 code bytes.
`kelly/` holds all 110 routines of Kelly's stage, the city street (entry 236 item 0): all 46,488 code bytes.
`tsutomu/` holds all 75 routines of Tsutomu's stage (entry 244 item 0): all 27,512 code bytes.
`tv_studio/` holds all 49 routines of the ending TV studio (entry 245 item 0): its three callbacks, setup, 13 commands, the
credits, the lights, the audience, the spotlight cone, a dead floor grid, and in `story_*.c` the effects of five winners'
story endings (Comet, Hiro, Kelly, Pander, Shorty).
`hiro/` holds the three routines of the strobe of Hiro's stage (entry 235 item 0): 936 code bytes; the rest of that stage is
still open. 509 routines in all.

```sh
python tools/shorty_stage_diff.py                       # behaviour: every routine on a live retail scene
python tools/comet_billboard_diff.py                    # the same for Comet's four billboards, 150 states each
python tools/tv_studio_credits_diff.py                  # the credits: the whole roll, then random lines
python tools/tv_studio_stage_diff.py                    # the studio's 13 callbacks and commands, 150 states each
python tools/stage_floor_diff.py                        # the hand-written floor helpers of Bi-O, Comet, Kelly and the studio, 150 states each
python tools/stage_near_miss_diff.py                    # the other near misses: Bi-O's seven, Kelly's five, Tsutomu's six, and Bi-O's light preset (now exact), 12 to 300 states each
python tools/overlay_score.py stage_overlays            # byte comparison with CC1PSX GCC 2.95.2
python -m unittest shorty_stage_diff                    # (from tools/) the units plus four mutants that must fail
```

- **Behaviour:** Shorty's 77 pass (60 states each), Comet's four billboards (150 states each), the floor helpers of Bi-O,
  Comet, Kelly and the studio (150 each), and the other near misses of Bi-O (seven), Kelly (five) and Tsutomu (six) with Bi-O's light preset on 12 to 300 states; `--mutants` plants
  one fault in each and all nineteen are caught. The credits routine passes 284 states,
  241 of which draw letters, with a made-up font record. For the other stages the retail executable installs and runs the stage first, so states are
  variations of a real scene, not captured play.
- **Byte match only:** the studio's 9 routines for lights, audience and cone, and `StudioFloor_Draw` / `_Init`, have no behaviour
  test of their own, nor have the 22 story routines, Capoeira's 55, Comet's other 72, Tsutomu's other 69, Bi-O's other 52, Kelly's other 103 and Hiro's three; identical bytes need none.
- **Byte-exact:** 479 of 509 (`byte_match.csv`). `PROGRESS.md` lists the open 30 and the source patterns.
- **Ledger:** `retail_ledger.csv`.
- **Not in C / not counted:** the other
  stages' readable files (no retail proof), and `robo_z_gold/`, older work with its own evidence and README.
