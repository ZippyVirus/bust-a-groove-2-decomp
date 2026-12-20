# Instructions for agents working in this repository

This is the vanilla decompilation of Bust a Groove 2 (USA, SLUS-01159). It holds only retail code:
readable C reconstructions, headers, splat configs and per-component evidence under `decomp/<component>/`.
No mod code, CE adaptations, hooks, BAG1 port code or game data belong here.

Most of the work arrives from the BAG2CE repository (`C:\Bust a Groove 2 CE`), whose rule is that every
verified retail baseline built for a CE feature is copied here (BAG2CE `AGENTS.md`, "Verify the vanilla
component"). When adding a component or functions:

1. Put C under `src/<component>_retail/` and evidence under `decomp/<component>/` (annotations, symbols,
   retail evidence, coverage). Merge into existing files when the component is already here; never keep two
   copies of a function.
2. Keep exact byte matches and behavioural evidence as separate claims, as in `README.md`. New functions
   aim for byte-exact under the retail compiler (CC1PSX GCC 2.95.2, `--compiler psyq`, README "Compiler"):
   C89 only. A function that stays inexact after a bounded attempt is marked `NONMATCHING` with its best
   score and reason, for a later backfill pass.
3. Build and check as `README.md` describes (`python tools/bag2_decomp.py build <component>`, the
   component's diff harness).
4. Regenerate the progress table: `python tools/progress.py --write README.md`.
5. Commit with a subject naming the component (at most 72 characters), single author, no co-author
   trailers, and push to `origin`.
