# Character overlays: Setup and the routines that reach into them

Each character has code overlays of its own, loaded at `0x801CC510` (P1) and `0x801D3B64` (P2), per costume, plus the
ending-host builds. `src/character_overlays_retail/setup/` and `routines/` hold 50 distinct functions (47,616 bytes of
271,136 bytes of distinct overlay code). The same C is compiled once per copy (`-DOVL_BASE`).

```sh
python tools/overlay_copies_diff.py                      # behaviour: 199 units, one per routine and copy
python tools/overlay_score.py character_overlays         # byte comparison with CC1PSX GCC 2.95.2
```

- **Behaviour:** all 199 units pass at 1,000 generated states each, against the untouched retail bytes of that copy.
  The states are synthetic. Not proven: Tsutomu's attack start with `frames / 4 == 0` (retail divides by zero).
- **Byte-exact:** 47 of 50, scored at the copy the ledger names (`byte_match.csv`). `PROGRESS.md` has the three open
  functions and the source patterns that gave the matches.
- **Ledger:** `retail_ledger.csv`; its addresses are not unique, since every character loads at the same base.
  `annotations.json` names the copy of each.
- **Not in C:** the rest of each overlay. `roboz_gold/` and `bag2_sprites.c` are older work with its own evidence
  (`annotations.json`, the globals) and are not counted in this ledger.
