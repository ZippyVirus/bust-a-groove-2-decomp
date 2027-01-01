# Title and Options: ranking and name entry

BUST2.BIN row 2, loaded at `0x8008F6C0` (12-byte DBI header, 57,577 bytes of body). Its code is
`0x8008F92C..0x8009BB78` (49,740 bytes). The high score table and name entry are the 19 routines from
`0x8008FF38` to `0x800924A8`; `src/title_retail/ranking.c` holds all of them in C. The options helpers and the title
screen's frame and arrival are in C too (below). The logos before the table and the other menus are still assembly.

```sh
python tools/bag2_decomp.py split title_retail
python tools/bag2_decomp.py report title_retail     # byte comparison with CC1PSX GCC 2.95.2
python tools/ranking_diff.py                        # behaviour: 200 random states per routine
```

- **Byte-exact:** all 19 (`byte_match.csv`). The source patterns behind the matches are in `PROGRESS.md`.
- **Behaviour:** `ranking_diff.py` runs the C and the untouched overlay side by side under Unicorn. All RAM below
  the stack, the calls to resident routines and the results are equal for all 19 routines. The states are synthetic.

## Data

| Address | Name | Content |
| --- | --- | --- |
| `8009BD34` | `g_RankingSprites` | six 48-byte texture records |
| `8009BE84` | `NameEntry_Symbols` | the five characters after Z |
| `8009BE8C` | `g_RankingFaces` | 18 x 6 bytes by character id: u, v, sprite record, palette row |

A record in the save block (`+0x38`, six of 12 bytes) is six name bytes, the character id, the command mode and the
score. The id is not checked before it indexes `g_RankingFaces`.

## Textures (archive row 10)

Child 0 is a sound bank. Children 1 to 6 are 4-bit TIMs, in the order of `g_RankingSprites`:

| Record | Pixels in VRAM (words x rows) | Palettes | Use |
| --- | --- | --- | --- |
| 0, 1 | (512,0) and (576,0), 64 x 240 | (672,255), (688,255) | background halves |
| 2 | (640,208), 61 x 38 | 16 from (592,240) | faces, command mode 0 |
| 3 | (640,0), 64 x 170 | 11 from (576,245) | heading, places, letters, digits, faces of ids 0 and 2 |
| 4 | (640,170), 61 x 38 | 16 from (608,240) | the texels of record 2 again, command mode 1 |
| 5 | none | 16 from (624,240) | command mode 2, with the texels of record 2 |

A face is drawn as 34 x 19 texels: a 26 x 17 picture inside a frame in palette colour 3. Neighbouring faces share a
frame edge, so they are 30 texels apart. Only the frame colour differs between the three command modes.

## Title screen

`src/title_retail/title_screen.c` holds three routines, all byte-exact:

| Address | Name | Work |
| --- | --- | --- |
| `80098A5C` | `Title_Update` | one frame: runs the current step and draws the blue background, x 0 to 512 |
| `80098BF8` | `Title_FadeInUpdate` | the fade in: side borders under a full-screen subtracting quad |
| `80098EA8` | `Title_LogoDropUpdate` | the arrival: borders, logo halves, the five rows, their drop and wobble |

```sh
python tools/overlay_score.py title --sources title_screen.c options.c
```

The evidence is the byte comparison; no separate behaviour test was run. The menu that follows the arrival
(`8009996C`) is not here yet.

## Options menu and sound page

`src/title_retail/options.c` holds 11 routines: the popup, cursor, panel flash and input helpers
(`800951E8..80097938`) and the sound page `Sound_OptionsPage` (`8009387C`).

```sh
python tools/overlay_diff.py title                     # 2,000 generated states per routine: tools/title_units/
python tools/overlay_score.py title --sources options.c
```

All 11 are byte-exact. The states are synthetic. Not in C: `Options_Init`, `Options_Update` and the other
pages, which BAG2CE only has as CE rewrites or raw decompiler output.
