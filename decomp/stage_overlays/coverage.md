# Stage overlays

Each stage has one code overlay at `0x801DB1B8` (13 modules, 443,012 bytes of code). `src/stage_overlays_retail/shorty/`
holds 77 routines of Shorty's stage (BUST2.BIN entry 242 item 0): 33,904 of its 36,028 code bytes.

```sh
python tools/shorty_stage_diff.py                       # behaviour: every routine on a live retail scene
python tools/overlay_score.py stage_overlays            # byte comparison with CC1PSX GCC 2.95.2
python -m unittest shorty_stage_diff                    # (from tools/) the units plus four mutants that must fail
```

- **Behaviour:** all 77 pass, 60 states each. The retail executable installs and runs the stage first, so states are
  variations of a real scene, not captured play.
- **Byte-exact:** 8 of 77 (`byte_match.csv`).
- **Ledger:** `retail_ledger.csv`.
- **Not in C / not counted:** the camera routine (BAG2CE's `shorty_camera_retail.c` has no proof unit), the other
  stages' readable files (no proof), and `robo_z_gold/`, older work with its own evidence and README.
