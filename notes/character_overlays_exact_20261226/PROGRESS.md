STATUS: DONE

# Byte-exact character overlays, first batch (PROGRESS)

Byte match: Character overlays 47/50 (2026-12-26; baseline 7/50 at base 3e9a275)

Branch `dev/character-overlays-exact-20261226`. Retail listing: Ghidra project `CharOvlExact` (task-owned, 19 untouched overlay
bodies from BUST2.BIN, port 64985, PID 13908), read through the Ghidra MCP server. Closed on
2026-12-26 and its project and two helper files removed.

The chat helper server named in the brief is not available in this session.

## Questions for the user

- May a retail assembler macro be written as inline assembly in the source? `Hiro_PropEvent` copies two 5-word poses with a fixed
  block through `$t0`-`$t3`, which no plain C gives. With that block in a scratch build, every other instruction matched. The brief
  forbids inline assembly to force a match, so the source keeps plain C and the function stays `NONMATCHING`.

## Result

40 more functions are byte-exact, all 19 event handlers among them: 47 of 50, 16.1 % of the overlay code bytes (was 0.5 %).
The patterns are in `decomp/character_overlays/PROGRESS.md`.

| Open function | State | What was tried |
| --- | --- | --- |
| `Comet_Setup` | 481/491 words, 10 rows | About 230 orders of stores, copies and links; the `$t8` / `$t9` swap stayed |
| `Shorty_DrawDrops` | 263/277 words, 14 rows | About 200 spellings of the angle choice, the loops and the locals; the `$s6` / `$s8` swap stayed |
| `Hiro_PropEvent` | 57 rows, 28 bytes longer | Struct assignment, `memcpy`, other struct layouts for the pose copy (see the question) |

Checks on the final sources:

- `tools/overlay_score.py character_overlays`: 47 of 50 exact, 0 not scored.
- `tools/overlay_copies_diff.py`: 199 of 199 units pass at 1,000 states each.
- `pytest tests tools`: 90 pass, 15 subtests pass.
- `tools/bag2_decomp.py build game_flow_retail`: reproduces the verified build. The character overlays have no program of their own
  to build; the scorer links each function at its retail address.
- No shared header was changed, so no other component needed a new score.

The 4 % budget could not be measured from inside this session.

Next step: a later pass on the first two open functions; the third waits for the answer above. Then the stage overlays (8 of 81).

## Baseline scores, smallest first

"Rows" counts the differing rows after the two listings are aligned.

| Function | Retail bytes | Built bytes | Matching words | Rows |
| --- | ---: | ---: | ---: | ---: |
| `Columbo_Setup` | 60 | 60 | 15/15 | 0 |
| `McLoad_Setup` | 68 | 68 | 17/17 | 0 |
| `ChichiSally_Setup` | 84 | 84 | 21/21 | 0 |
| `Tsutomu_GetActors` | 124 | 124 | 31/31 | 0 |
| `Pander_Setup` | 168 | 168 | 42/42 | 0 |
| `SushiBoy_SetRow` | 172 | 172 | 31/43 | 14 |
| `Strike_PaletteRowA` | 176 | 176 | 44/44 | 0 |
| `Strike_PaletteRowB` | 176 | 180 | 2/45 | 9 |
| `Shorty_Setup` | 212 | 184 | 6/53 | 33 |
| `Hiro_SmokeFrame` | 228 | 220 | 3/57 | 41 |
| `SushiBoy_Setup` | 260 | 268 | 2/67 | 45 |
| `Heat_StartFlame` | 264 | 268 | 1/67 | 29 |
| `Capoeira_PaletteEvent` | 304 | 264 | 5/76 | 29 |
| `Capoeira_PaletteCycle` | 308 | 292 | 21/77 | 51 |
| `Pander_RingStep` | 324 | 324 | 51/81 | 30 |
| `KittyN_Setup` | 412 | 408 | 11/103 | 132 |
| `MichaelDoi_Setup` | 412 | 408 | 11/103 | 132 |
| `Capoeira_Setup` | 420 | 416 | 10/105 | 132 |
| `RoboZGold_DrawSparks` | 420 | 400 | 0/105 | 52 |
| `BiO_Setup` | 500 | 492 | 3/125 | 136 |
| `Tsutomu_Setup` | 628 | 628 | 157/157 | 0 |
| `Hiro_Setup` | 696 | 688 | 3/174 | 192 |
| `McLoad_Event` | 696 | 408 | 2/174 | 121 |
| `SushiBoy_DrawTrail` | 792 | 792 | 58/198 | 83 |
| `Tsutomu_AttackCamera_Start` | 804 | 824 | 15/206 | 177 |
| `HustleKong_Event` | 848 | 724 | 5/212 | 150 |
| `Columbo_Event` | 860 | 444 | 3/215 | 159 |
| `Heat_DrawHandGlow` | 884 | 864 | 4/221 | 78 |
| `Tsutomu_AttackCamera_Reframe` | 888 | 880 | 9/222 | 173 |
| `Pander_DrawGlow` | 912 | 780 | 17/228 | 186 |
| `Hiro_PropEvent` | 936 | 960 | 9/240 | 115 |
| `ChichiSally_DrawLight` | 944 | 856 | 12/236 | 160 |
| `Pander_DrawRing` | 1020 | 984 | 11/255 | 188 |
| `Shorty_DrawDrops` | 1108 | 948 | 5/277 | 177 |
| `Heat_Setup` | 1132 | 1032 | 6/283 | 168 |
| `MichaelDoi_Event` | 1152 | 788 | 23/288 | 264 |
| `SushiBoy_Event` | 1160 | 764 | 2/290 | 228 |
| `Tsutomu_Event` | 1352 | 1144 | 4/338 | 264 |
| `Hiro_SmokeAnimate` | 1552 | 1452 | 4/388 | 262 |
| `Hiro_Event` | 1748 | 1064 | 9/437 | 382 |
| `Kelly_Setup` | 1748 | 1528 | 4/437 | 478 |
| `KittyN_Event` | 1804 | 852 | 1/451 | 449 |
| `Strike_Setup` | 1908 | 1676 | 2/477 | 260 |
| `Comet_Setup` | 1964 | 1804 | 3/491 | 702 |
| `Shorty_Event` | 2232 | 1136 | 2/558 | 534 |
| `Heat_Event` | 2296 | 1400 | 2/574 | 541 |
| `Strike_Event` | 2464 | 2300 | 13/616 | 573 |
| `EndingHost_Event` | 2620 | 2400 | 27/655 | 544 |
| `Comet_Event` | 2676 | 1856 | 51/669 | 496 |
| `Kelly_Event` | 2700 | 1912 | 57/675 | 653 |
