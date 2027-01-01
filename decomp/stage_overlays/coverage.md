# Stage overlays

Each stage has one code overlay at `0x801DB1B8` (13 modules, 443,012 bytes of code). `src/stage_overlays_retail/shorty/`
holds 77 routines of Shorty's stage (BUST2.BIN entry 242 item 0): all 36,028 code bytes.
`comet/` holds the four billboard routines of Comet's stage (entry 233 item 0).
`tv_studio/` holds all 49 routines of the ending TV studio (entry 245 item 0): its three callbacks, setup, 13 commands, the
credits, the lights, the audience, the spotlight cone, a dead floor grid, and in `story_*.c` the effects of five winners'
story endings (Comet, Hiro, Kelly, Pander, Shorty). 130 routines in all.

```sh
python tools/shorty_stage_diff.py                       # behaviour: every routine on a live retail scene
python tools/comet_billboard_diff.py                    # the same for Comet's four, 150 states each
python tools/tv_studio_credits_diff.py                  # the credits: the whole roll, then random lines
python tools/tv_studio_stage_diff.py                    # the studio's 13 callbacks and commands, 150 states each
python tools/tv_studio_floor_diff.py                    # its two hand-written floor helpers, 150 states each
python tools/overlay_score.py stage_overlays            # byte comparison with CC1PSX GCC 2.95.2
python -m unittest shorty_stage_diff                    # (from tools/) the units plus four mutants that must fail
```

- **Behaviour:** Shorty's 77 pass (60 states each) and Comet's 4 (150 states each). The credits routine passes 284 states,
  241 of which draw letters, with a made-up font record. For the other two stages the retail executable installs and runs the stage first, so states are
  variations of a real scene, not captured play.
- **Byte match only:** the studio's 9 routines for lights, audience and cone, and `StudioFloor_Draw` / `_Init`, have no behaviour
  test of their own, nor have the 22 story routines; identical bytes need none.
- **Byte-exact:** 122 of 130 (`byte_match.csv`). `PROGRESS.md` lists the open eight and the source patterns.
- **Ledger:** `retail_ledger.csv`.
- **Not in C / not counted:** the rest of Comet's stage, the other
  stages' readable files (no retail proof), and `robo_z_gold/`, older work with its own evidence and README.
