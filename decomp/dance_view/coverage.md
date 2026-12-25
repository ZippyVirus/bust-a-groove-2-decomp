# Dance View retail setup

Source: BAG2CE `0f3aa0a16`, `decomp/dance_view/readable/dance_view_retail.c`.
The split config pins USA BUST2.BIN row 6; the overlay body starts at
`0x8008F6C0` and the text spans `0x8008F988..0x8009216C` (end exclusive,
10,212 bytes). The four functions in the ledger account for 1,656 bytes of
retail text. The C also has the two free-camera blocks of the frame update
`DanceView_UpdateScene` (`8009067C..80090948` and `80091A5C..80091C00`, 1,136
bytes, not in the ledger because the function is not whole). Its menu, clip
requests and text remain outside this import.

```sh
python tools/bag2_decomp.py split dance_view_retail
python tools/dance_view_diff.py
```

The second command builds the reconstructed routines with PSn00bSDK GCC
12.3.0 and compares RAM below the stack and calls to stubbed executable
routines after each setup step. It passed 99/99 synthetic cases: IDs 0–11,
both sides, both costume flags and both song banks, plus three cases with
nonzero initial state. `DanceView_Init`'s alternate stage-host branch for
IDs above 11 is outside this matrix. No full overlay build or PsyQ byte
match is claimed.

The Init routine packs the selected character and costume into one byte
(costume 1 adds `0x20`, so character 5 becomes `0x25`), marks the other side
`0xFF`, then starts scene loading. Start builds the stage's ROUTE list in
8-byte clip records, sets the speed to 30 ticks per beat and starts the song.
The CE replacement, song-selection marker and patched tempo behavior are
excluded.

The free camera (2026-12-24) is tested in the same run: `DanceView_ClipAvailable`
2,560 inputs, `DanceView_AimCamera` 500, the pad block 2,000 and the pose block
1,000 random states, all equal in memory, calls and results. The blocks run from
the middle of the original function with its registers set by hand. Four wrong
versions of the C were each caught. Byte match with CC1PSX 2.95.2 -O2 -G0:
none exact; `DanceView_ClipAvailable` 27 of 32 words, `DanceView_AimCamera` 36
of 47 once retail's unused stack store is imitated (the committed C leaves it
out). Both then have the right length with other register choices.
