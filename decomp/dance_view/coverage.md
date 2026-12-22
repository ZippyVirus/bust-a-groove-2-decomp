# Dance View retail setup

Source: BAG2CE `0f3aa0a16`, `decomp/dance_view/readable/dance_view_retail.c`.
The split config pins USA BUST2.BIN row 6; the overlay body starts at
`0x8008F6C0` and the text spans `0x8008F988..0x8009216C` (end exclusive,
10,212 bytes). The two functions in the ledger account for 1,340 bytes of
retail text. The frame update and other helpers remain outside this import.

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
