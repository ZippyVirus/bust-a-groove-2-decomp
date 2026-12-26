# Endings: the post-clear sequence

BUST2.BIN row 3, loaded at `0x8008F6C0`; its code is `0x8008F858..0x800956AC` (24,148 bytes).

| Address | Routine | What it does |
| --- | --- | --- |
| `80091980` | `Ending_RunOutro` | runs the current outro step through the table at `80099AA8` |
| `80092450` | `Ending_Init` | loads the winner and the host on the TV-studio stage and picks the scripts |
| `80095258` | `Ending_ExitToTitle` | stops sound and goes to name entry or the title |

```sh
python tools/overlay_diff.py endings        # behaviour: 2,000 generated states per routine (tools/endings_units/)
python tools/overlay_score.py endings       # byte comparison with CC1PSX GCC 2.95.2
```

All three are byte-exact (`byte_match.csv`); the source patterns are in `PROGRESS.md`. The states are synthetic.

**Not in C:** `Ending_Update` (`800927F8`), `Ending_DirectorCommand` (`8009218C`), `EndingBank_Load` (`80091F50`), the
outro steps and the draw passes. BAG2CE has them only as summaries or fragments for documentation, not as whole
compilable functions.
