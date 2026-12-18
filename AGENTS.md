- Prefer the platform-specific scripts in `run/` over ad-hoc compile commands.
- Build and run:
  ```bash
  # Build and run
  sh run/build-linux.sh
  sh run/run-linux.sh
  ```
- A new worktree has no submodules: the scripts bring `art/broky` (fonts,
  icons). raylib comes from pkg-config (or a built `3rd/raylib`). Do not edit
  `3rd/` (raylib, stb_truetype) nor `art/broky` from here.
- Library code (examples in `docs/conventions.md`):
  - act in the `if` of the control that returned true (immediate mode): no
    index or enum of the pressed item to act on later. An enum of actions is
    fine when several places call the same actions (`EGUI_WindowDo`: the
    window bar's menu and the window manager); they are still called in the
    `if`;
  - lay out with the grid (`src/_grid.h`), not hand-computed rectangles;
  - an overlay draws all its contents from the frame it opens;
  - indent the code between a Begin and its End.
  - reuse before adding: extend the code that already does it, do the
    literal request with the smallest change, and ask before adding state,
    a new rule or a second mechanism (no bloat).
- Every behavior change comes with a test that runs the real GUI
  (`sh run/test-linux.sh`, see `docs/testing.md`). Tests run headless (no
  window on the desktop, no focus, no sound) and fast, on the tests' clock:
  count frames, never a fixed wait (`WaitTime`, sleep).
- Never push to `main`. Every change goes through a pull request that the user
  reviews by hand; no pull request over 200 changed lines of code. Only the
  library code (`src/`) counts: tests (`tests/`), examples (`examples/`) and
  documentation (`docs/`, Markdown) do not; a pull request
  that only deletes whole files is the other accepted exception.
- Pull requests are always merged with a merge commit, never squashed or
  rebased, so every branch commit stays in `main` (the pure `git mv` commits
  below depend on it).
- Every pull request targets `main`: never stack a pull request on another
  branch. Start each branch from an up-to-date `main`; if it needs unmerged
  work, wait for that pull request to be merged.
- The user sees what you work on: the branch you are working on is the one
  checked out in the user's checkout, not only in a worktree or clone of
  yours. Work and commit there (a scratch copy only to read another
  version, removed after). When you move to another branch, check it out
  there too, and leave checked out the branch you worked on last; tell the
  user which branch is checked out. Exception: a Kairos Commander ship works
  in its own worktree and branch (the user sees it in the cockpit).
- Kairos Commander's "Integrate" means here: push your branch and open or
  update its pull request to `main` (the rules above). There is no `dev`;
  never push to `main`.
- Never lose file history: move files with pure `git mv` commits (100%
  similarity, check with `git show -M --summary`) and edit them in later
  commits. Never rewrite existing code into a new file.
- Do not remove helpers because they are unused yet (for example in
  `src/rayext/rayext.h`), and do not rename, namespace or reformat code unless the
  task asks for it.
- Follow the backlog in `docs/tasks/` in order; do not implement later tasks
  early.
- Keep notes for other agents in `docs/`, not in private agent memory.
- `process-feedback` (or "procesa feedback"): the user collected requests with
  the F2 inspector (`docs/inspector.md`). Read every `tmp/docs/collected-*.md`
  with `Status: pending`, oldest first. For each, find the element from its
  Target (grep the label in `examples/` and `src/`, use the window and the
  shape), make the change it asks under the rules above (branch, test, pull
  request; small related requests may share one pull request), then set its
  `Status:` to `done (#PR)`, or `not done (reason)` and ask the user when it
  is unclear.
- Working with the user (their preferences, kept here so every agent and
  every worktree has them):
  - reply in Spanish, questions too; everything in the repository stays in
    English;
  - customizing looks (themes, colors, the demo's look, small visual fixes):
    every change in the one open pull request of that topic, no new branch;
    apply exactly what was asked and check it with screenshots of the real
    demo first, tests afterwards if needed;
  - visual options go into the real demo (`examples/smoke.c`) on the branch,
    never only in scratch builds: the user runs that one;
  - screenshots go in `tmp/shots/`, linked with relative paths (a `/tmp`
    link does not open in the editor).
