# Retail backfill from BAG2CE

Source: BAG2CE `main` at `0f3aa0a16bb06c635e016ebadad6476ca2d8de91`.
Destination starts at vanilla `e80e713`. Retail USA only. A source file,
annotation or CE runtime test alone is not evidence that the retail C behaves
like the original. Byte matching under PsyQ is tracked separately.

## Inventory

| Component | Source and metadata in BAG2CE | Transfer boundary and checks |
| --- | --- | --- |
| Game Flow | `src/game_flow_retail/`, `decomp/game_flow/{annotations.json,retail_symbols.csv,retail_ledger.csv,retail_evidence.json,coverage.md}`, `decomp/splat/game_flow_retail.yaml` | Already transferred. The source and evidence match apart from comment/reference differences; the annotation identities are unchanged. The GCC 12.3.0 build reproduces `build.sha256`. The replay cannot run without the local capture set. |
| Dance View | `decomp/dance_view/readable/dance_view_retail.c`, `decomp/dance_view/annotations.json`, `tools/test_dance_view.py` | Transferred in `6e85381`. The split and direct GCC 12.3.0 retail differential pass (99/99 cases). Scope is Init/Start, not an overlay build or byte match. |
| Character Select | `decomp/character_select/readable/character_select/`, adjacent headers and symbol/coverage files, `decomp/splat/character_select_retail.yaml` | Mixed CE and retail sources. Existing retail split is assembly-only, and CE coverage does not prove the readable retail C; isolate the separately verified compiler-probe routines next. |
| Main Executable | `decomp/main_executable/readable/`, `decomp/main_executable/annotations.json` and symbols | Transferred seven pad-judgement routines from `pad_input.c`; 6/6 tests pass against retail with GCC 12.3.0. Other subsets still need their own evidence review. |
| Options / Title | `decomp/options/readable/`, `decomp/options/{annotations.json,symbols.csv}` | Mixed: retail options and title routines alongside CE pages and menu extensions. Need retail-only extraction and check provenance. |
| Endings | `decomp/endings/readable/`, `decomp/endings/{README.md,annotations.json}` | Retail subtitle, music, picture and host research with CE adaptations documented alongside. Verify coverage by routine; the picture CE regression is not a direct test of the retail C. |
| Stage overlays | `decomp/stage_overlays/readable/`, `decomp/stage_overlays/annotations.json` | Retail camera candidates beside wider stage analysis; full-overlay coverage not established. |
| Character overlays | `decomp/character_overlays/readable/`, `decomp/character_overlays/annotations.json` | Retail Heat and Kitty-N Jammer candidates; distinguish these from character-port/CE overlays. |

## Checkpoint

Vanilla `origin/main` advanced independently to `499e1d0`, adding the Robo-Z
Gold retail overlay. Preserve its existing source and annotations when
integrating the remaining character routines. Character Select, Options,
Endings, stage and character overlays, and main-executable subsets beyond
pad judgement still need routine-by-routine provenance review.

STATUS: BLOCKED: Game Flow replay needs a local retail capture set before fast-forwarding main.

## Review before merging (2026-12-21)

Removed `HeavyPreliminaries` from `tools/test_pad_judge_decomp.py`: it tested a CE combat rule, and this repository holds
retail code only. The six differential tests against retail remain. With real captures (`GAME_FLOW_CAPTURES`):
pad judgement 6/6, `dance_view_diff.py` 99/99, `game_flow_diff.py` 102 pass. These show equal behaviour under
GCC 12.3; none of the nine routines is claimed byte-exact.
