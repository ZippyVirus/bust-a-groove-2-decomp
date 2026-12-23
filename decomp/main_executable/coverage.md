# Main executable: retail pad judgement

This is the seven-routine pad-judgement cluster (`0x80011700` through
`PadJudge_ResetSides` at `0x80012084`), not a full `SLUS_011.59` build.
The C comes from BAG2CE `0f3aa0a16`,
`decomp/main_executable/readable/pad_input.c`. It uses the existing retail
Game Flow layouts for `SideAnim` and `MatchSide`. The alternate CE-building
implementation and remapping/timing-display hooks are excluded.

`python tools/test_pad_judge_decomp.py` compiles the C with PSn00bSDK GCC
12.3.0 and runs the original and reconstructed routines on the same seeded
states, comparing return values and memory below the stack (6/6 tests passed).
This is synthetic
behavioral evidence; there is no PsyQ byte-match claim.

Each side keeps a 148-entry ring of 8-byte pad samples. The matcher scans
backward through the samples and compares newly pressed buttons to the
command's step masks. For example, the Normal entry mask `0xF06A` admits the
direction bits; the final mask `0x006A` selects the eligible final buttons.

## Mesh packet builder

`src/main_executable_retail/mesh_packets.c` is `Mesh_BuildPackets`
(`0x8001FF34` through `0x80021D5C`), which writes a model mesh's GPU packets
when the model is loaded. `python tools/test_mesh_packets_decomp.py` runs it
against the retail routine on 1,000 random meshes and compares the returned
cursor and all memory below the stack. Behavioral evidence only: it is
NONMATCHING under CC1PSX 2.95.2 -O2 (140 of 1,831 words).

| type | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| packet bytes | 20 | 24 | 32 | 40 | 40 | 52 | 28 | 36 | 64 | 88 | 32 | 40 | 60 | 76 | 52 | 64 |

| type | 16 | 17 | 18 | 19 | 20 | 21 | 22 | 23 | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| packet bytes | 20 | 24 | 28 | 32 | 36 | 44 | 28 | 32 | 28 | 36 | 40 | 52 | 68 | 88 | 36 | 44 |
