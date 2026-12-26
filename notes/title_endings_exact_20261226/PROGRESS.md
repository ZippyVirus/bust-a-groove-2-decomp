# Byte-exact Title and Options, then Endings (PROGRESS)

Byte match: Title 30/30, Endings 3/3 (baseline 14/30 and 0/3, 2026-12-26, `main` 63b6f80)

- Endings: `overlay_diff.py endings` 3 of 3 pass. The first exact functions confirm that this overlay was built with
  CC1PSX GCC 2.95.2 `-O2 -G0`, like the others.
- Behaviour at 30/30: `overlay_diff.py title` 11 of 11 pass (2,000 states each), `ranking_diff.py` 19 of 19 pass.
- Retail listing: read through the Ghidra MCP server from a task-owned project (`TitleExact`, port 49633, PID 40700)
  that holds the untouched overlay bytes of BUST2.BIN entries 2, 3 and 5. It is open while this task runs.

## Functions left

None in Title or Endings. Optional: `SelectCursors_Setup` (Character Select), 59/244.

Next step: the pattern notes in `decomp/title/PROGRESS.md` and `decomp/endings/PROGRESS.md`, then `SelectCursors_Setup`.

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
