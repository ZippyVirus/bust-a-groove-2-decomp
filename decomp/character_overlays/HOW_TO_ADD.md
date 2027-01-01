# Adding a whole character

Every character is one folder, `src/character_overlays_retail/<name>/`. Strike is the model. `roboz_gold/` still has an
older form and moves when its turn comes; `routines/` and `setup/` hold single routines of characters not done yet.

## The files

- `../character.h`: types, macros and externs that characters share. An extern has its address in the comment behind it.
- `<name>.h`: the character's types, variables and routines. Each line ends in `/* ovl+0x... */`, the offset in the
  overlay. The tools add the base: `801CC510` for P1, `801D3B64` for P2.
- `overlay.c`: every routine, in retail's order. `data.c`: constants and data block. `commands.inc`: the button commands,
  as named lists of buttons, never as a dump. `README.md`: what the character does, in plain words.

Both sides are this one source, built twice. A value that differs between them depends on `OVL_BASE` (`data.c`).

## The steps

1. Write the files. Move the character's pieces out of `routines/` and `setup/`, delete those files and their entries in
   `tools/character_overlays_units/`. No routine may be defined twice.
2. Write `tools/character_overlays_units/<name>.py` with `units(...)` from `_characters.py`: the offsets, the memory to
   start from, the arguments. Calls between his own routines are real; the main program's are stubs that answer from a
   digest of what they were given, so a wrong argument shows.
3. Add the character to `CHARACTERS` in `tools/test_character_overlays.py`, with one wrong detail for every routine.
   Each must make its unit fail. If one does not, the unit is too weak: improve the unit, not the detail.
4. Run `tools/overlay_copies_diff.py`, `tools/overlay_score.py character_overlays`, then
   `tools/overlay_ledger.py character_overlays`, `tools/progress.py --write README.md` and the tests.

A value that C does not define (an unset pad copied from the stack) goes into the unit's `undefined` list with the reason.

## The ledgers, and what is counted

- `side_ledger.csv` is written by the scorer: every routine for P1 and for P2, with size, state (`exact`, `NONMATCHING`,
  `missing`) and words that match. It is not used for any total.
- `retail_ledger.csv` has each distinct routine **once**, at its P1 address. The progress table adds up this file, so the
  P2 copy and the second costume never count twice.
- The total in the progress table, 274,400 bytes, is one copy of each character's code (P1, costume 1) and of the shared
  ending host. Until 2027-01-01 it was 271,136, the sum of the functions an early inventory had found; 3,264 bytes of
  code in 17 overlays were not in it.

## An inexact routine

Try the patterns in `PROGRESS.md` here and in `decomp/main_executable/PROGRESS.md`. When the score stops improving, leave
the best version and write the reason; `overlay_ledger.py` puts the `NONMATCHING` comment and the score above it.
