# USA retail song data

`Chart_Load` (`8009999C`) reads the resident pointer table `8004F280`.
The match preparation calls at `80096604` (1P), `80099D2C` (VS), `8009DA70`
(Practice) and `8001E360` (resident attract demo) take byte 0 of the loaded
stage object. The Fever Time call at `80099150` uses literal index 12.
Its chart is resident at `8004F274`; all other chart pointers land in the
DBI body loaded at `801DB1B8`. The USA executable's stage archive row table
is at `80056958`.

| Index | USA stage row | Chart offset from DBI body |
|---:|---:|---:|
| 0 | 234 | `A088` |
| 1 | 243 | `85BC` |
| 2 | 233 | `9190` |
| 3 | 244 | `6BCC` |
| 4 | 236 | `B628` |
| 5 | 242 | `8D38` |
| 6 | 238 | `74E4` |
| 7 | 237 | `9014` |
| 8 | 235 | `8EF8` |
| 9 | 231 | `7358` |
| 10 | 232 | `7454` |
| 11 | 241 | `AFFC` |

The four little-endian halfwords are first-beat tick, duration in frame
ticks, total beats, and intro beats. Section halfwords follow: low byte
is length in beats, high byte is command turn (0 none, 1 player 1, 2
player 2, 3 both). The reader stops the section list when bit 15 is set.
`Match_WaitBeatPassed` (`80098894`) separately ends play when the current
beat index exceeds the header total.

XA playback is separate. `Match_StartMusic` (`80098734`) takes the track
from the scene stage byte at `8008A308`, while Fever selects track 28.
`Xa_Play` (`80035760`) uses `track / 8` for the file slot and `track & 7`
for the channel. `Xa_Update` (`80035AA8`) uses the whole-second duration
table `80056B88`; `Xa_ApplyTrackVolume` (`80035BE0`) reads a track-level
byte from `80048E70` and applies `master * level / 127`. The match-end
handler `80098F04` waits for the audio driver to report idle.

Verified on USA by reading the executable's pointer data and the loaded
chart headers in the stage rows. PsyQ CC1PSX GCC 2.95.2 reproduced the
known functional Game Flow build. Differential replay of nine routines
(`game_flow_diff.py --cases 8 --fuzz 5`, 144 cases) passed against the
untouched retail overlay. The existing C is unchanged.
