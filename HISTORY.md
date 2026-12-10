# Session History

Running log of work sessions. Newest entry on top. Each entry: what was done, what is still open.

---

## 2026-12-11 00:42 — Core review, bug fixes, Ctrl undo, asset path, PRs #38–#42
**Yapılanlar:**
- Reviewed all of `modules/Core`. Wrote `CLAUDE.md`, `HISTORY.md` and `TODO.md`.
- Fixed 24 bugs (crashes, out-of-bounds access, simulation, undo/redo, save/load, textures, logger,
  quit key) and cleaned up dead/duplicated code. 9 commits, each builds on its own.
  - Branch `fix/core-bugs` → PR #38. Details are in the entry below.
  - Main files: `LogicElements.*`, `Clock.*`, `Signal.h`, `Commands.h`, `CircuitController.*`,
    `JsonSerializer.*`, `SubCircuit.*`, `ComponentTextures.*`, `Logger.h`, `LogicGateInfo.cpp`,
    `LogicElementsDraw.cpp`, `Application.*`, `GUIMenuBar.*`, `InputElement.cpp`, `Controls.*`.
- Ctrl+Z undo; Ctrl+Y or Ctrl+Shift+Z redo; Cmd on macOS. Modifier flags are now filled in
  `InputEvent`. Files: `Controls.cpp`, `CircuitController.cpp`. Branch `feat/ctrl-undo-redo` → PR #39.
- Runtime asset lookup: new `core/Util/Paths.h/.cpp` replaces `PROJECT_ROOT_DIR`. Also install rules,
  CPack config and asset copy after build. Release workflow now builds Release.
  - Files: `CMakeLists.txt`, `apps/Digikrom/CMakeLists.txt`, `modules/Core/CMakeLists.txt`,
    `ComponentTextures.cpp`, `SaveLoad.*`, `package.yml`, `README.md`.
  - Branch `fix/runtime-asset-path` → PR #40.
- Untracked `imgui.ini`, `hello.dr` and `subcircuit.dr` and added them to `.gitignore`.
  Branch `chore/untrack-runtime-files` → PR #41.
- Docs: `CLAUDE.md`, `HISTORY.md`, `TODO.md`. Branch `docs/session-notes` → PR #42.

**Alınan kararlar:**
- Undo requires Ctrl, which is the standard shortcut. Plain `Z` was undoing by accident.
- `SampleCircuit()` stays because it is useful during development.
- NAND/NOR reuse the AND/OR textures because there is no artwork for them (`xand.png` is an XOR shape).
- The regression test harness was not added to the repo. It is postponed and recorded in `TODO.md`.
- #39 and #40 are stacked on `fix/core-bugs` because they touch the same files and would conflict.
- Packaging includes only the `Digikrom` install component, so raylib headers and libs stay out of the packages.

**Açık kalanlar / sonraki adımlar:**
- All five PRs are merged. #42 and #41 went in first, then #40 and #39 into `fix/core-bugs`,
  then #38 into `master` (`aa7d881`). No conflicts.
- #38's CI build included #39 and #40, and it passed on Ubuntu, Windows and macOS.
- Not tried by hand in the GUI: dragging, wiring, context menu, save/load dialogs, Ctrl+Z/Y.
- NSIS and DragNDrop packages are untested; the first `v*` tag will run them.
- Backlog: `TODO.md`. First item: add the tests to the repo and CI.

## 2026-12-11 — Initial review + bug-fix pass

**State at start:** `master` @ `19bf1ce` (clean). Builds warning-free on Linux (GCC, Debug).
No automated tests exist.

**Done**
- Read the whole `modules/Core` code base; documented the architecture in `CLAUDE.md`; created this file.
- Built a headless regression harness (outside the repo, links `libCore.a`, ASan + UBSan) and
  reproduced the bugs below before fixing them. 21 checks, all pass after the fixes; the app starts
  and runs without errors. Changes are **uncommitted** on `master` (33 files, +574 / −1199).

Bugs fixed (reproduced = shown failing in the harness first):
1. `Circuit::id` uninitialized → garbage component ids (visible in `hello.dr`: `1449297060`). *reproduced*
2. `Clock::evaluate` used a function-`static` timestamp shared by **all** clocks → with 2+ clocks only one ticks. *reproduced*
3. `Circuit::evaluate` stabilization check compared a gate with itself (always "stable") → an N-gate
   chain needed N frames to settle; and a non-settling circuit would `throw` → app abort. Rewritten:
   propagate → evaluate until stable, warn (once) on combinational loops. *reproduced*
4. Bus ops (`signal_and/or/xor/xnor`) read past the end when widths differ (bus size is editable) — heap overflow. *reproduced*
5. Undo+redo of "add component" left the gate unregistered (visible but dead to input). *reproduced*
6. Undo of "remove component" did not re-register its wires.
7. `AddConnectionCommand::undo` erased by a stored index → wrong wire / out of range after other removals.
8. `Circuit::removeConnection(Connection*)` matched any wire between the same two gates and skipped elements while erasing. *reproduced*
9. `MoveComponentCommand`: null deref / index −1 on undo; redo didn't reroute wires; move was applied twice.
10. Load: connection to an unknown id → `connections.back()` on the wrong/empty vector → SEGV. *reproduced*
11. Load: malformed JSON threw an uncaught exception → crash. *reproduced*
12. Load: `jsonparser_loadCircuit` silently replaced the active circuit → "Load Subcircuit" replaced the whole design. *reproduced*
13. Load: gates registered twice (factory + loader) → every event handled twice; inputs bypassed the
    factory (no eval function, saved 0/1 state lost); writing pins past the end of the pin vector.
14. Save: clocks and muxes were silently dropped (and their wires saved with dangling ids). Now saved
    (clock `tickRate` too); subcircuits log a "not supported" warning.
15. `Signal::pos` uninitialized → NaN written as `null` → the saved file could not be loaded again. *reproduced*
16. Loading a circuit left the old circuit's components registered ("ghost" gates reacting to clicks),
    the marquee selection tool pointed at the old circuit, undo history pointed at the old circuit. *reproduced*
17. `SubcircuitComponent` called `shared_from_this()` in its constructor → `bad_weak_ptr` on every subcircuit load.
18. Properties panel: `std::string` written at index 127 (out of bounds); erase while iterating pins;
    connection panel indexed with −1 before checking.
19. Wire drawing indexed `val[0]` of a 0-width bus; `throw "string"`.
20. Textures: XAND outlined texture never loaded (invisible gate), filled XOR/XAND swapped, NOR used
    the XOR image, "NOR Gate" in the Tools panel created an **input** (type `INPUT_1`). Textures are
    now unloaded on exit.
21. Logger level enum ordered `DEBUG, ERROR, WARNING, INFO` → with the default INFO level every
    warning and error was suppressed.
22. Exit key `q` (raylib `SetExitKey`) closed the app while typing a `q` into any ImGui text field;
    File/Exit called `exit(1)` without cleanup; `Application::Close()` (ImGui shutdown) was never called.
23. Context-menu "Delete" bypassed undo and left wire handlers registered → now same path as the Delete key.
24. `Component::OnEnter` indexed an empty selection; MUX could index past its inputs; gates with all
    pins removed indexed `inputs[0]` / `outputs[0]`.

Bad practices cleaned up:
- `InputElement::OnLeftClick` was a ~120-line copy of `Component::OnLeftClick` that bypassed undo
  and toggled the value when clicking the pin; it now toggles and delegates to the base.
- Removed dead code: unreachable legacy wiring code in `Controls.cpp` (+ unused globals/functions),
  `LogicGate::CheckMouseOnInOut` (never called, printed to stdout), big commented-out handlers,
  `Circuit::getConnectionPtr` (non-owning `shared_ptr`), duplicate per-frame `Move` event, debug `std::cout`s.
- Texture loading deduplicated; `GUIMenu` no longer shadows `title`; missing `break`, `override`,
  include guard (`SubCircuit.h`), `<array>`/`<ctime>` includes, `inline` declared-but-not-defined `from_json`.

Decisions and follow-up work in the same session:
- Undo/redo now requires Ctrl: Ctrl+Z, and Ctrl+Y or Ctrl+Shift+Z (Cmd on macOS). Modifier flags
  are filled for every input event.
- Assets are resolved at runtime (`Paths::assetsDir()`) instead of the build machine's source path.
  Added `install()` rules and a CPack config, so the release workflow can actually package (verified
  locally with TGZ/DEB). File dialogs no longer open in the source tree.
- `imgui.ini`, `hello.dr` and `subcircuit.dr` are untracked and ignored.
- `SampleCircuit()` stays (useful in development).
- Adding the regression harness to the repo is postponed and recorded in `TODO.md`, together with
  the rest of the review backlog.
- Everything was split into branches with logical commits (each commit builds on its own) and
  opened as PRs:
  - #38 `fix/core-bugs` → `master`: 9 commits, all bug fixes and cleanup above.
  - #39 `feat/ctrl-undo-redo` → `fix/core-bugs` (stacked): Ctrl+Z / Ctrl+Y.
  - #40 `fix/runtime-asset-path` → `fix/core-bugs` (stacked): runtime asset path, install + CPack.
  - #41 `chore/untrack-runtime-files` → `master`.
  - `docs/session-notes` → `master`: `CLAUDE.md`, `HISTORY.md`, `TODO.md`.

**Open / next steps**
- Merge #38 first, then #39 and #40. GitHub retargets stacked PRs to `master` when the base branch is
  deleted after the merge.
- The changes have not been tried by hand in the GUI yet: dragging, wiring, context menu,
  save/load dialogs, Ctrl+Z/Y.
- NSIS and DragNDrop packages are untested; the next `v*` tag runs them in CI.
- Backlog: see `TODO.md`.
