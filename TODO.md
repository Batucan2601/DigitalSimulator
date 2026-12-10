# TODO

Agreed work that has not started yet. When an item is done, delete it here and mention it in
`HISTORY.md`. Newest decisions on top within each section.

## Next up

- [ ] **Add the Core regression tests to the repo and CI** (decided 2026-12-11, postponed).
  - A headless harness was used in the 2026-12-11 session. It links `libCore.a`, needs no window or
    GL context (textures just stay empty), and runs under ASan + UBSan. It was not committed, so
    rebuild it as `tests/` with a CTest target (`enable_testing()` + `add_test`). Optional: a
    `DIGIKROM_SANITIZE` CMake option.
  - Checks it covered, which are worth keeping:
    - unique sequential component ids
    - two clocks tick independently
    - a ring oscillator (NOT → itself) does not throw
    - a NOT chain settles in one `evaluate()`
    - bus width mismatch stays in bounds
    - `removeConnection(ptr)` removes only that wire
    - undo of AddConnection after other removals
    - undo/redo of AddComponent keeps the input registration
    - undo of RemoveComponent re-registers its wires
    - Ctrl is required for undo, Ctrl+Shift+Z redoes
    - load with an unknown gate id, load of malformed JSON, and that load has no side effect on the controller
    - save/load round-trip keeps clocks (tick rate), input state and single registration
    - `setCircuit` unregisters the old circuit
    - the sample `.dr` files load
  - Note: `CircuitController::OnInputEvent` is protected, so tests call it through `IInputHandler*`.
  - Add a `ctest` step to `.github/workflows/cpp.yml`.

## Backlog (from the 2026-12-11 review, not yet decided)

- [ ] NAND (`XAND`) and NOR artwork. They currently reuse the AND / OR shapes, and
      `assets/gates/*/xand.png` is actually an XOR shape (rename or replace it).
- [ ] Tools panel "Input/Output" section is always empty (it looks for `ComponentType::INPUT`, which
      is not in `componentInfoList`).
- [ ] `LogicElementFactory::createDecoder` is broken (it pushes outputs into `inputs`) and unused.
- [ ] Saving subcircuits (currently skipped with a warning).
- [ ] Undo for properties-panel edits (pin rename / add / remove, bus size, component name).
- [ ] Multi-selection drag (marquee selects, but only single components can be dragged).
- [ ] Observer pattern (`Component::addObserver`) is never used; either wire it up or remove it.
- [ ] Architecture: global/static state (InputResolver, drag state in `Component.cpp` shared by all
      components); every input event is broadcast to every handler.
- [ ] `GUIManager::Show(GUIWindowType)` depends on the push order of `windows` matching the enum.
- [ ] MSVC is only built at `/W3`; enable `/W4 /WX` once clean.
- [ ] Logging: every gate creation logs at INFO with ANSI colour codes to stdout. Consider DEBUG
      level, and plain output when stdout is not a terminal.

## Keep as is (decided)

- `Application::SampleCircuit()` stays for now; it is useful during development (2026-12-11).
