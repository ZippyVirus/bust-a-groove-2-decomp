# Byte-exact main program, first batch

effort:high. Worker session: no Concepts section. Decide and note the decision; never end a turn on a question.

## Goal

Rewrite retail functions of the main program that are already in C so that the original compiler (PsyQ CC1PSX GCC 2.95.2,
`-O2 -G0`, with maspsx) produces retail's exact bytes. On `main` (15bd51a) 22 of 197 main program functions are exact.
Take the smallest functions first.

Budget: about 5 % of the seat's weekly limit, no more. Commit after every handful and stop at a clean checkpoint when it is used.
The character overlays (7 of 50) and stage overlays (8 of 81) are later batches: do not start them.

## Start here

- Worktree `C:\bust-a-groove-2-decomp\.worktrees\main-program-exact-20261226`, branch `dev/main-program-exact-20261226`. Work only
  here; leave the other worktrees and the main checkout alone. The retail input files are not in git: README.md says where the build
  expects them; read them from the main checkouts, never change them. Proof tools need
  `$env:BAG2_PROJECT = 'C:\Bust a Groove 2 CE'`.
- Read README.md, then the PROGRESS.md files in `decomp/character_select`, `decomp/game_flow`, `decomp/title` and `decomp/endings`
  (the source patterns that made code match), then the coverage file in `decomp/main_executable`.
- Tools: `tools/bag2_decomp.py report`, `tools/match_search.py`, `tools/match_diff.py`, `tools/ranking_diff.py`,
  `tools/overlay_diff.py`; `tools/psyq_match.py` in `C:\Bust a Groove 2 CE`.
- A decompilation of retail USA code only: no CE code, BAG1 code or game data in git. C89 that both CC1PSX 2.95.2 and the modern
  compiler accept.

## How to work

1. Record the exact count and the function scores in PROGRESS.md before changing anything. Library code linked in from PsyQ may
   have been built with another compiler or flags: if such a function never matches, note that and move on.
2. Match by rewriting types, temporaries, statement order and loop form. A function still not exact after a bounded attempt keeps its
   best version and a `NONMATCHING` comment with score and reason. No inline assembly to force a match.
3. Behaviour stays proven: the component's differential test passes after every batch. A changed shared header also needs the tests
   and scores of the other components that include it; none of their exact functions may be lost.
4. Write each new source pattern into `decomp/main_executable/PROGRESS.md` (create it if missing), for a reader learning how
   compilers turn C into machine code.
5. MIPS only through Ghidra MCP (no objdump or capstone), with an explicit `instance` on every call. The shared Studio on 8080 carries
   CE edits, so it is not a retail reference: use a task-owned project with the untouched retail executable, record its port and PID,
   and close it when done. If the connection fails, reconnect before any fallback. No emulator needed.
6. The `gemini-chat` MCP server has plenty of unused capacity, so use it often: `work` (no cap, `root` = this worktree,
   `apply: true`, thinking high) for offline-checkable pieces such as candidate rewrites of several functions scored by the match
   tool; `ask` for a second opinion or a review of your diff. Read its diff and rerun the check yourself. Its requests run one at a
   time and other jobs share the queue, so keep working while a call waits.
7. Send long output to a file and read only a short summary of it.

## Finish

Refresh the coverage files and the README progress table (`python tools/progress.py --write README.md`), run the build, the
differential tests and `tests/`, commit, and push the branch to `origin` only, never `public`. No co-author trailers, and no name of an
AI tool in commits, notes or comments. Do not merge. Update `notes/main_program_exact_20261226/PROGRESS.md` after each milestone with
`Byte match: Main program <exact>/197`, what was tried and failed, and the next step. End with `STATUS: DONE` or
`STATUS: BLOCKED: <question>` as its first line.

Launched with: `powershell -File ~/.config/opencode/gpan-launch.ps1 -Dir <this worktree> -Brief
notes/main_program_exact_20261226/HANDOFF.md -Model claude-opus-5-6 -Effort high`
