# Retail backfill from BAG2CE

Source: BAG2CE `main` at `0f3aa0a16bb06c635e016ebadad6476ca2d8de91`.
Destination starts at vanilla `e80e713`. Retail USA only. A source file,
annotation or CE runtime test alone is not evidence that the retail C behaves
like the original. Byte matching under PsyQ is tracked separately.

## Inventory

| Component | Source and metadata in BAG2CE | Transfer boundary and checks |
| --- | --- | --- |
| Game Flow | `src/game_flow_retail/`, `decomp/game_flow/{annotations.json,retail_symbols.csv,retail_ledger.csv,retail_evidence.json,coverage.md}`, `decomp/splat/game_flow_retail.yaml` | Already in vanilla, with captured and synthetic differential evidence. The three C/body files match; the only type-header difference is a comment. Review annotation deltas and merge only new retail evidence or names. |
| Dance View | `decomp/dance_view/readable/dance_view_retail.c`, `decomp/dance_view/annotations.json`, `tools/test_dance_view.py` | Two retail setup routines. Existing differential compares CE to retail under stubs; the standalone retail C needs a direct differential. No full overlay build. Exclude `decomp/dance_view/dance_view.c` and the select song-choice label. |
| Character Select | `decomp/character_select/readable/character_select/`, adjacent headers and symbol/coverage files, `decomp/splat/character_select_retail.yaml` | Mixed CE and retail sources. The retail split exists; do not use the CE `select` build or count its coverage as retail. Review at function granularity. |
| Main Executable | `decomp/main_executable/readable/`, `decomp/main_executable/annotations.json` and symbols | Mixed, with readable retail subsets. Match each subset to its own verification report and omit CE replacements and merged code. |
| Options / Title | `decomp/options/readable/`, `decomp/options/{annotations.json,symbols.csv}` | Mixed: retail options and title routines alongside CE pages and menu extensions. Need retail-only extraction and check provenance. |
| Endings | `decomp/endings/readable/`, `decomp/endings/{README.md,annotations.json}` | Retail subtitle, music, picture and host research with CE adaptations documented alongside. Verify coverage by routine; the picture CE regression is not a direct test of the retail C. |
| Stage overlays | `decomp/stage_overlays/readable/`, `decomp/stage_overlays/annotations.json` | Retail camera candidates beside wider stage analysis; full-overlay coverage not established. |
| Character overlays | `decomp/character_overlays/readable/`, `decomp/character_overlays/annotations.json` | Retail Heat and Kitty-N Jammer candidates; distinguish these from character-port/CE overlays. |

## Checkpoint

No component committed yet. The existing Game Flow build and replay are the
shared regression check; partial imports carry their own evidence and do not
claim a linked overlay or a byte-exact match.
