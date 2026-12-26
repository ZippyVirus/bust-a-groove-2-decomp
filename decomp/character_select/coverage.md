# Character Select: retail functions in C

The retail USA overlay is `BUST2.BIN` entry 5 at `8008F6C0`; its code is `8008F76C..800960BC` (26,960 bytes, 58
functions, sizes as splat finds them in the retail bytes). All 58 are in `src/character_select_retail/`
(`retail_ledger.csv`). The C is compiled alone and checked against the retail routine; there is no overlay build.

`python tools/overlay_diff.py character_select` runs each routine beside the untouched retail bytes on generated
states and compares RAM outside the stack, the result, saved registers and the ordered calls to stubbed routines
(every `jal` of the retail routine). This is synthetic behaviour evidence, not captured game states and not a byte
match. Byte-match scores (`python tools/overlay_score.py character_select`, CC1PSX 2.95.2 -O2 -G0) are in
`byte_match.csv`: 57 of 58 are byte-exact, only `SelectCursors_Setup` is not and carries a `NONMATCHING` comment.

The states keep indices inside their tables (18 characters, 12 stages, two players). Behaviour outside those ranges
is not covered. Calls into the executable (CD, sound, libgpu) are stubs, so their effects are not checked.

The C started from BAG2CE's readable Character Select sources, which describe the CE build; every CE addition and
CE table move was taken back until the retail comparison agreed.
