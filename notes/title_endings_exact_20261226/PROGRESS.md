STATUS: DONE

# Byte-exact Title and Options, then Endings (PROGRESS)

Byte match: Title 30/30, Endings 3/3 (baseline 14/30 and 0/3, 2026-12-26, `main` 63b6f80)

Not merged. Branch `dev/title-endings-exact-20261226`, pushed to `origin`.

## Result

- Title and Options: all 11 options routines and the 5 open ranking and name-entry routines now give the retail bytes.
- Endings: `Ending_ExitToTitle`, `Ending_RunOutro` and `Ending_Init` do too. That confirms the compiler of this overlay:
  CC1PSX GCC 2.95.2 `-O2 -G0`, like the others.
- No inline assembly. No `NONMATCHING` comment is left in the two components.
- How it works: the source patterns, for a reader learning how a compiler turns C into machine code, are in
  `decomp/title/PROGRESS.md` and `decomp/endings/PROGRESS.md`.

## Checks on the final sources

| Check | Result |
| --- | --- |
| `overlay_score.py title --sources options.c` | 11 of 11 exact |
| `bag2_decomp.py report title_retail` | 19 of 19 exact |
| `overlay_score.py endings` | 3 of 3 exact |
| `overlay_diff.py title --states 2000` | 11 of 11 pass |
| `ranking_diff.py` | 19 of 19 equal (200 states each) |
| `overlay_diff.py endings --states 2000` | 3 of 3 pass |
| `overlay_score.py character_select`, `overlay_diff.py character_select` | 57 of 58 exact as before, 58 of 58 pass |
| `bag2_decomp.py build game_flow_retail` | reproduces the verified build |
| `pytest tests tools` | 90 passed |

The states are synthetic. Character Select was checked because `include/bag2_select_externals.h` lost its unused `RAM` macro.

## Function left

`SelectCursors_Setup` (Character Select, optional in the brief): still 59/244 words, 28 differing rows, source unchanged.
About 250 more variants (symbol names, inlined helpers, `volatile` and unsigned reads) reached 27 rows at best; recorded in
`decomp/character_select/PROGRESS.md`.

## Notes for the merge

- `8005E7B4` is `g_GameState` in Title and `g_GlobalState` elsewhere. The name changes the registers of
  `NameEntry_Update`, so do not unify it without scoring that function again.
- Names for the Endings variables whose purpose is unknown carry their address (`g_EndingFlag90`, `g_EndingScript78`).
- Ghidra: task-owned project `TitleExact` (port 49633, PID 40700), closed. Its project, the dump script, the scratch files
  and this worktree's `BAG2_build` are deleted.

Next step: review and merge into `main`. After that the byte-exact work left is `SelectCursors_Setup` and the functions
that are not in C yet (`decomp/title/coverage.md`, `decomp/endings/coverage.md`).

## Questions for the user

None.

## Baseline scores, smallest first

| Function | Retail bytes | Built bytes | Matching words | Exact |
| --- | ---: | ---: | ---: | --- |
| `Options_TransitionStart` | 32 | 36 | 0/9 | no |
| `NameEntry_LetterAt` | 48 | 48 | 12/12 | yes |
| `Options_TransitionAtPeak` | 68 | 68 | 3/17 | no |
| `Ranking_SlideIn` | 72 | 72 | 18/18 | yes |
| `Ranking_Close` | 76 | 76 | 19/19 | yes |
| `Ending_RunOutro` | 80 | 92 | 1/23 | no |
| `NameEntry_IndexOf` | 92 | 92 | 23/23 | yes |
| `Ranking_SlideBounce` | 92 | 92 | 23/23 | yes |
| `Ranking_LoadAssets` | 132 | 132 | 28/33 | no |
| `Ending_ExitToTitle` | 140 | 132 | 5/35 | no |
| `Options_PopupInputUp` | 152 | 132 | 4/38 | no |
| `Options_PopupInputDown` | 168 | 156 | 4/42 | no |
| `Ranking_Init` | 236 | 236 | 59/59 | yes |
| `Options_PopupAnimateOpen` | 244 | 300 | 1/75 | no |
| `NameEntry_Init` | 252 | 252 | 63/63 | yes |
| `NameEntry_Step` | 260 | 260 | 65/65 | yes |
| `Options_TransitionUpdate` | 280 | 312 | 17/78 | no |
| `NameEntry_InsertRecord` | 320 | 320 | 80/80 | yes |
| `Ranking_Update` | 376 | 376 | 94/94 | yes |
| `Options_InputDown` | 424 | 448 | 1/112 | no |
| `Options_InputUp` | 424 | 432 | 4/108 | no |
| `NameEntry_Update` | 448 | 448 | 108/112 | no |
| `NameEntry_PickEnd` | 604 | 604 | 151/151 | yes |
| `Ranking_SlideStep` | 616 | 616 | 154/154 | yes |
| `Ranking_DrawText` | 652 | 652 | 152/163 | no |
| `Ranking_DrawNumber` | 700 | 700 | 171/175 | no |
| `Ending_Init` | 828 | 856 | 5/214 | no |
| `Options_DrawCursor` | 964 | 464 | 1/241 | no |
| `Ranking_DrawHeading` | 1036 | 1036 | 259/259 | yes |
| `NameEntry_PickLetter` | 1320 | 1320 | 330/330 | yes |
| `Options_DrawPopupFrame` | 1732 | 992 | 2/433 | no |
| `Ranking_DrawTable` | 2252 | 2292 | 266/573 | no |
| `Sound_OptionsPage` | 4600 | 1796 | 18/1150 | no |
