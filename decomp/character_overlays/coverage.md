# Character overlays

Each character has code overlays of its own, loaded at `0x801CC510` (P1) and `0x801D3B64` (P2), per costume, plus the
ending-host builds. `src/character_overlays_retail/` holds 270 functions (129,680 bytes of 274,400 bytes of
distinct overlay code). The same C is compiled once per copy (`-DOVL_BASE`).

- **Whole characters**, a folder each, with data and variables: Strike (`strike/`, 28 routines), Columbo (`columbo/`,
  19), Shorty (`shorty/`, 32), Capoeira (`capoeira/`, 27), Chichi and Sally (`chichi_sally/`, 36), Comet (`comet/`, 49)
  and Sushi Boy (`sushi_boy/`, 49). Routines that several of them have are written once, in `shared/`. `HOW_TO_ADD.md` says how the next one is done and how the bytes are counted.
- **Single routines** of the others, in `setup/` and `routines/`: 30, mostly Setup and what reaches into the main program.

```sh
python tools/overlay_copies_diff.py                      # behaviour: 607 units, one per routine and copy
python tools/overlay_score.py character_overlays         # byte comparison with CC1PSX GCC 2.95.2
```

- **Behaviour:** all 607 units pass at 200 generated states each, against the untouched retail bytes of that copy (the
  units of single routines also passed at 1,000, in December).
  The states are synthetic. Not proven: Tsutomu's attack start with `frames / 4 == 0` (retail divides by zero).
- **Byte-exact:** all 270, scored at the copy the ledger names (`byte_match.csv`). `PROGRESS.md` has the source patterns
  that gave the matches.
- **Ledger:** `retail_ledger.csv`; its addresses are not unique, since every character loads at the same base.
  `annotations.json` names the copy of each. `side_ledger.csv` lists the whole characters for P1 and P2 apart.
- **Not in C:** the rest of each overlay. `roboz_gold/` and `bag2_sprites.c` are older work with its own evidence
  (`annotations.json`, the globals) and are not counted in this ledger.
