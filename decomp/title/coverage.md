# Title and Options

BUST2.BIN row 2, loaded at `0x8008F6C0` (12-byte DBI header, 57,577 bytes of body). Its code is
`0x8008F92C..0x8009BB78` (49,740 bytes). The high score table and name entry are the 19 routines from
`0x8008FF38` to `0x800924A8`; `src/title_retail/ranking.c` holds all of them in C. The title screen and the options are in
C too (below). The logos and the opening movie are still assembly.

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

`src/title_retail/title_screen.c` holds the whole screen, seven routines:

| Address | Name | Work |
| --- | --- | --- |
| `800987F8` | `Title_Init` | main states 6 and 8: pictures, song, cleared variables |
| `80098A5C` | `Title_Update` | main states 7 and 9, one frame: runs the current step, draws the blue background, x 0 to 512 |
| `80098BF8` | `Title_FadeInUpdate` | step 0, the fade in: side borders under a full-screen subtracting quad |
| `80098EA8` | `Title_LogoDropUpdate` | step 1, the arrival: borders, logo halves, the five rows, their drop and wobble |
| `8009996C` | `Title_MenuUpdate` | step 2, the menu: cursor, idle time, fade out, hand-over to the chosen mode |
| `8009ACB4` | `Title_DrawMirroredQuad` | the right border: the left one's picture, flipped |
| `8009AE4C` | `Title_DrawLogoWobble` | a stretched picture with one side held in place |

### From the menu into a mode

The choice is made in one frame and carried out later. Cross or Start sets `g_TitleLeaving`, `g_TitleChosen` and
`g_ActiveSide` (the pad that pressed), plays the decide sound and fades the song out over 30 frames. The next mode is set
only when the screen is black, the song has stopped and the sound's slot is free again:

| Row | Set-up call | `g_NextState` | `g_GameType` | Overlay |
| --- | --- | --- | --- | --- |
| 0, 1 player | `Campaign_InitNewRun` | 12 | 1 | 2, Character Select |
| 1, 2 players | `Title_InitOtherModes` | 16 | 2 | 2 |
| 2, practice | `Title_InitOtherModes` | 12 | 3 | 2 |
| 3, dance view | `Title_InitOtherModes` | 12 | 4 | 2 |
| 4, options | none | main state 0x14 | unchanged | the same overlay |
| nobody pressed anything | none | 10, the demo | unchanged | 0 |

Main state 0x21 then loads the overlay and goes on with `g_NextState`. Row 1 needs two pads and row 3 a saved dance view
(`g_SaveFlags.dance_view`); the cursor steps over a locked row, which is drawn at half brightness. The idle time is 22
seconds in state 7, and 4 more once its song has ended. In state 9, after the opening movie played to its end, it is 14.

## Options

Three files: `options.c` (popup opening, cursor, panel flash, input, sound page), `options_draw.c` (drawing helpers and
the volume sliders) and `options_menu.c` (set-up, frame routine, main list, memory card menu, popups), 30 routines.

- The screen is driven by three function tables: `g_OptionsPages` (`8009C564`) by submenu, `g_MemoryCardSteps`
  (`8009C578`) by `g_FlowStep`, `g_OptionsPopupSteps` (`8009C588`) by popup state. Save, load and the auto save set-up are
  resident routines of the main executable.
- `g_Options.row` has 20 entries: rows 0 to 2 belong to the submenus, row `popup + 1` to an open popup.
- Popup state 5 (`800959CC`) draws two words and a cursor but has no choice. No options routine sets it.
- Leaving with changed settings goes through the auto save (main state 0x20) when it is on.

## Evidence

```sh
python tools/overlay_score.py title --sources title_screen.c options.c options_draw.c options_menu.c
python tools/overlay_diff.py title --states 2000        # tools/title_units/
```

- **Byte-exact:** all 37 routines of the four files.
- **Behaviour:** all 37 give the same memory, calls and results as the retail bytes on 2,000 generated states each. The
  states are synthetic and called routines are replaced by stand-ins. Deliberate mistakes in the C are noticed, among
  them each exit of the menu that was tried.

## Not in C

- The logos before the title: `8008F92C`, `8008F9B0`, `8008FA48`, `8008FEF8` (1,548 bytes).
- The opening movie and its player: `800924A8`, `800924F0`, `80097E80`, `800981B8` to `800987F8` (2,612 bytes).
- `8009B084` to `8009BB78` (2,804 bytes): PsyQ's LIBPRESS, the movie decompression library (Likely, from its error texts).
  It is library code and will be named, not rewritten.
