# Endings: the post-clear sequence

BUST2.BIN row 3, loaded at `0x8008F6C0`; its code is `0x8008F858..0x800956AC` (24,148 bytes).

| Address | Routine | What it does |
| --- | --- | --- |
| `80091980` | `Ending_RunOutro` | runs the current outro step through the table at `80099AA8` |
| `8009218C` | `Ending_DirectorCommand` | 26 commands of the director script: sound banks, staff roll on, fades, hide a dancer, start of the end |
| `80092450` | `Ending_Init` | loads the winner and the host on the TV-studio stage and picks the scripts |
| `80094328` | `Ending_PlanCreditShots` | chooses every camera shot of the staff roll before it starts |
| `80094808` | `Ending_PickShot` | the next shot of a pool that may follow the last one |
| `800948D4` | `Ending_ShufflePool` | shuffles a pool |
| `80095258` | `Ending_ExitToTitle` | stops sound and goes to name entry or the title |

```sh
python tools/overlay_diff.py endings        # behaviour: 2,000 generated states per routine (tools/endings_units/)
python tools/overlay_score.py endings       # byte comparison with CC1PSX GCC 2.95.2
```

All seven are byte-exact (`byte_match.csv`); the source patterns are in `PROGRESS.md`. The states are synthetic.

**Not in C:** `Ending_Update` (`800927F8`, with the player of the camera plan at `80093968..80093AE4`), `EndingBank_Prepare` (`80091E24`), `EndingBank_Load` (`80091F50`), the
outro steps and the draw passes. BAG2CE has them only as summaries or fragments for documentation, not as whole
compilable functions.
