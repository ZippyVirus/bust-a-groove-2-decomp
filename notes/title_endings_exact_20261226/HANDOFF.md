# Byte-exact Title and Options, then Endings

effort:high. Worker session: no Concepts section. Decide and note the decision; never end a turn on a question.

## Goal

Rewrite the retail Title and Options functions already in C, then the three Endings functions, so that the original compiler
(PsyQ CC1PSX GCC 2.95.2, `-O2 -G0`, with maspsx) produces retail's exact bytes. On `main` (63b6f80) 14 of 30 Title and Options
functions and 0 of 3 Endings functions are exact. All of them already behave like retail.

Budget: about 5 % of the seat's weekly limit. Order: Title and Options smallest first, then Endings, then, only if budget is left,
`SelectCursors_Setup` (the last Character Select function). Commit after every handful. Stop at a clean checkpoint when the budget
is used.

## Start here

- Worktree `C:\bust-a-groove-2-decomp\.worktrees\title-endings-exact-20261226`, branch `dev/title-endings-exact-20261226`. Work only
  here; leave the other worktrees and the main checkout alone. The retail input files are not in git: README.md says where the build
  expects them; read them from the main checkouts, never change them. Proof tools need
  `$env:BAG2_PROJECT = 'C:\Bust a Groove 2 CE'`.
- Read README.md, then `decomp/character_select/PROGRESS.md` (the patterns that took it from 5 to 57 of 58), then
  `decomp/game_flow/PROGRESS.md` ("How it works"), then `decomp/title/coverage.md` and `decomp/endings/coverage.md`.
- Tools: `tools/bag2_decomp.py report`, `tools/match_search.py`, `tools/match_diff.py`, `tools/ranking_diff.py`,
  `tools/overlay_diff.py`; `tools/psyq_match.py` in `C:\Bust a Groove 2 CE`.
- A decompilation of retail USA code only: no CE code, BAG1 code or game data in git. C89 that both CC1PSX 2.95.2 and the modern
  compiler accept.

## How to work

1. Record the exact count and every function's score in PROGRESS.md before changing anything.
2. Match by rewriting types, temporaries, statement order and loop form. A function still not exact after a bounded attempt keeps its
   best version and a `NONMATCHING` comment with score and reason. No inline assembly to force a match.
3. Behaviour stays proven: the component's differential test passes after every batch. A changed shared header also needs the tests
   and scores of the other components that include it.
4. The first exact Endings function confirms the compiler for that overlay: record it.
5. Write each new source pattern that made code match into the component's PROGRESS.md, for a reader learning how compilers turn C
   into machine code.
6. MIPS only through Ghidra MCP (no objdump or capstone), with an explicit `instance` on every call. The shared Studio on 8080 carries
   CE edits, so it is not a retail reference: use a task-owned project with the untouched overlay bytes, record its port and PID, and
   close it when done. If the connection fails, reconnect before any fallback. No emulator needed.
7. The `gemini-chat` MCP server: `work` (max 6, `root` = this worktree, `apply: true`) for offline-checkable pieces such as candidate
   rewrites scored by the match tool; `ask` (max 10) for a second opinion or a review of your diff. Read its diff and rerun the check.

## Finish

Refresh the coverage files and the README progress table (`python tools/progress.py --write README.md`), run the build, the
differential tests and `tests/`, commit, and push the branch to `origin` only, never `public`. No co-author trailers, and no name of an
AI tool in commits, notes or comments. Do not merge. Update `notes/title_endings_exact_20261226/PROGRESS.md` after each milestone with
`Byte match: Title <exact>/30, Endings <exact>/3`, the functions left with their scores, and the next step. End with `STATUS: DONE` or
`STATUS: BLOCKED: <question>` as its first line.
