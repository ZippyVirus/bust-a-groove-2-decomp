# Byte-exact Character Select, first batch

effort:high. Model: claude-opus-5-6 (G-Pan). Worker session: no Concepts section. Decide and note the decision; never end a turn on a
question.

## Goal

Rewrite the retail Character Select functions in this repository so that the original compiler (PsyQ CC1PSX GCC 2.95.2, `-O2 -G0`,
with maspsx) produces retail's exact bytes. On `main` 5 of 58 functions are exact (0.9 % of bytes); all 58 already behave like retail.

**This is a batch, not the whole component.** Budget: about 4 % of the seat's weekly limit. Work smallest function first, commit
after every handful, and stop at a clean checkpoint when the budget is used or the small and medium functions are done. A later
handoff takes the rest.

## Start here

- Worktree `C:\bust-a-groove-2-decomp\.worktrees\character-select-exact-20261225`, branch `gpan/character-select-exact-20261225`, from
  `main` 69669ce. Leave the other worktree (`retail-backfill-20261221`) alone. The retail input files are not in git: see README.md for
  where the build expects them; use the main checkout's copies read only.
- Read README.md, then `decomp/game_flow/PROGRESS.md` ("How it works" and the patterns: Game Flow went to 91 of 102 with them), then
  `decomp/character_select/coverage.md`. Tools: `tools/bag2_decomp.py report`, `tools/match_search.py`; `tools/psyq_match.py` in the CE
  repository `C:\Bust a Groove 2 CE`.
- Rule: a decompilation of retail USA code only. No CE code, no BAG1 code, no game data in git. C89 that both CC1PSX 2.95.2 and the
  modern compiler accept.

## How to work

1. Run the report and record the exact count and the score of every function in PROGRESS.md before changing anything.
2. Match by rewriting types, temporaries, statement order and loop form. A function still not exact after a bounded attempt keeps its
   best version, a `NONMATCHING` comment with score and reason, and its place on the list. No inline assembly to force a match.
3. Behaviour must stay proven: `python tools/overlay_diff.py character_select` passes after every batch.
4. Write each new source pattern that made code match into `decomp/character_select/PROGRESS.md`, for a reader learning how compilers
   turn C into machine code.
5. Ghidra: none needed. If you must read MIPS, only through Ghidra MCP with an explicit `instance`; reconnect before any fallback.
   No emulator needed.
6. `gemini-chat` MCP server, if available: `work` (max 6, `root` = this worktree, `apply: true`) for an offline-checkable piece such as a
   candidate rewrite scored by the match tool, `ask` (max 10). Read its diff and rerun the check yourself.

## Finish

Refresh the coverage file and the README progress table (`python tools/progress.py --write README.md`), run the build and the
differential test, commit, and push the branch to `origin` only, never `public`. No co-author trailers. Do not merge. Keep
`notes/character_select_exact_20261225/PROGRESS.md` up to date after each milestone, with `Byte match: <exact>/58`, the list of
functions left with their scores, and the next step. End with `STATUS: DONE` (batch finished) or `STATUS: BLOCKED: <question>` at its top.

Launch: `powershell -File ~/.config/opencode/gpan-launch.ps1 -Dir C:\bust-a-groove-2-decomp\.worktrees\character-select-exact-20261225
-Brief notes/character_select_exact_20261225/HANDOFF.md -Model claude-opus-5-6 -Effort high`
