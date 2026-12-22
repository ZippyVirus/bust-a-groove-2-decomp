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
