# Byte-exact stage overlays, first batch

effort:high. Worker session: no Concepts section. Decide and note the decision; never end a turn on a question.

## Goal

Rewrite retail functions of the stage overlays that are already in C so that the original compiler (PsyQ CC1PSX GCC
2.95.2, `-O2 -G0`, with maspsx) produces retail's exact bytes. On `main` 8 of 81 stage overlay functions are exact.
Take the smallest functions first.

Budget: about 5 % of the seat's weekly limit, no more. Commit after every handful and stop at a clean checkpoint when it is used.
The three open character overlay functions and the open main program functions are not part of this batch.

## Start here

- Worktree `C:\bust-a-groove-2-decomp\.worktrees\stage-overlays-exact-20261227`, branch `dev/stage-overlays-exact-20261227`. Work only
  here; leave the other worktrees and the main checkout alone. The retail input files are not in git: README.md says where the build
  expects them; read them from the main checkouts, never change them. Proof tools need
  `$env:BAG2_PROJECT = 'C:\Bust a Groove 2 CE'`.
- Read README.md, then the PROGRESS.md files in `decomp/character_select`, `decomp/game_flow`, `decomp/title` and `decomp/endings`
  (the source patterns that made code match), `decomp/main_executable/PROGRESS.md` (93 functions matched on 2026-12-26: nested
  functions, struct access, `-fwrapv`), then `decomp/character_overlays/PROGRESS.md` (40 overlay functions matched on 2026-12-26: read its patterns first) and the coverage file in `decomp/stage_overlays`.
- Tools: `tools/bag2_decomp.py report`, `tools/match_search.py`, `tools/match_diff.py`, `tools/ranking_diff.py`,
  `tools/overlay_diff.py`, `tools/overlay_score.py`; `tools/psyq_match.py` in `C:\Bust a Groove 2 CE`.
- A decompilation of retail USA code only: no CE code, BAG1 code or game data in git. C89 that both CC1PSX 2.95.2 and the modern
  compiler accept.

## How to work

1. Record the exact count and the function scores in PROGRESS.md before changing anything. Library code linked in from PsyQ may
   have been built with another compiler or flags: if such a function never matches, note that and move on.
2. Match by rewriting types, temporaries, statement order and loop form. A function still not exact after a bounded attempt keeps its
   best version and a `NONMATCHING` comment with score and reason. No inline assembly, also not for
   a retail assembler macro (decided 2026-12-26 for `Hiro_PropEvent`): keep plain C and `NONMATCHING`.
3. Behaviour stays proven: the component's differential test passes after every batch. A changed shared header also needs the tests
   and scores of the other components that include it; none of their exact functions may be lost.
4. Write each new source pattern into `decomp/stage_overlays/PROGRESS.md` (create it if missing), for a reader learning how
   compilers turn C into machine code.
5. MIPS only through Ghidra MCP (no objdump or capstone), with an explicit `instance` on every call. The shared Studio on 8080 carries
   CE edits, so it is not a retail reference: use a task-owned project with the untouched retail overlay bodies, record its port and PID,
   and close it when done. If the connection fails, reconnect before any fallback. No emulator needed.
6. The `gemini-chat` MCP server was missing from the previous session. If it is there, use it often: `work` (no cap, `root` = this worktree,
   `apply: true`, thinking high) for offline-checkable pieces such as candidate rewrites of several functions scored by the match
   tool; `ask` for a second opinion or a review of your diff. Read its diff and rerun the check yourself. Its requests run one at a
   time and other jobs share the queue, so keep working while a call waits.
7. Send long output to a file and read only a short summary of it.

## Finish

Refresh the coverage files and the README progress table (`python tools/progress.py --write README.md`), run the build, the
differential tests and `tests/`, commit, and push the branch to `origin` only, never `public`. No co-author trailers, and no name of an
AI tool in commits, notes or comments. Do not merge. Update `notes/stage_overlays_exact_20261227/PROGRESS.md` after each milestone with
`Byte match: Stage overlays <exact>/81`, what was tried and failed, and the next step. End with `STATUS: DONE` or
`STATUS: BLOCKED: <question>` as its first line.

Launched with: `powershell -File ~/.config/opencode/gpan-launch.ps1 -Dir <this worktree> -Brief
notes/stage_overlays_exact_20261227/HANDOFF.md -Model claude-opus-5-6 -Effort high`
