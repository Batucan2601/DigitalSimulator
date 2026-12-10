# CLAUDE.md

Guidance for Claude Code when working in this repository.
It describes the code base on `master` after PRs #38–#47 were merged (2026-12-11).

## Project

**Digikrom** — a cross-platform digital logic simulator (C++17, raylib + Dear ImGui docking).
Users drag gates from the *Tools* panel into the *Editor* canvas, wire pins together and watch
signals propagate. Circuits are saved as JSON (`*.dr`).

## Build & run

```sh
git submodule update --init --recursive     # raylib, imgui(docking), rlImGui, ImGuiFileDialog, nlohmann/json
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
./build/bin/Digikrom
```

- Project targets build with `-Wall -Wextra -Wpedantic -Werror` (see `cmake/CompilerWarnings.cmake`).
  **Any new warning breaks the build** — keep the code warning-free.
- MSVC uses `/W3` only (TODO: `/W4 /WX`).
- CI: `.github/workflows/cpp.yml` builds on Ubuntu 22.04, Windows and macOS. There are **no tests in
  the repo yet** (see `TODO.md`).
- Assets are resolved at runtime by `Paths::assetsDir()` (`core/Util/Paths.h`):
  `$DIGIKROM_ASSETS_DIR` → `<exe>/assets` → `<exe>/../share/digikrom/assets` →
  `<exe>/../Resources/assets` → source tree (dev fallback). Use `Paths::asset("gates/...")`, never an
  absolute/source path. The build copies `assets/` next to the binary.
- Packaging: `install()` rules (component `Digikrom`) + CPack in the top-level `CMakeLists.txt`;
  `cd build && cpack -G DEB|RPM|TGZ|NSIS|DragNDrop`. Only that component is packaged (raylib's own
  install rules are excluded). Release workflow: `.github/workflows/package.yml` (on `v*` tags).

## Layout

```
apps/Digikrom/main.cpp          entry point -> Application::Init / Run
modules/Core/                   static library "Core" (everything else)
  include/core/...              public headers, included as <core/...>
  src/...                       sources (globbed with CONFIGURE_DEPENDS)
external/                       git submodules (never edit)
assets/                         gate textures + fonts
```

## Architecture (read before changing behaviour)

- **Application** (`Application.cpp`): static facade. Owns `GUIManager` and the
  `CircuitController` singleton. Main loop: `circuit->evaluate()` → draw GUI → `Update()` GUI windows.
- **CircuitController** (`CircuitController.h/.cpp`): singleton (`getInstance()`). Owns the current
  `Circuit`, the `UndoManager` and the marquee `SelectionTool`. All *undoable* edits must go through
  it (`addComponent`, `removeComponent`, `addConnection`, `removeConnection`, `moveComponent`).
  `setCircuit()` swaps the active circuit and **unregisters the old circuit's gates/wires, clears the
  selection and the undo history**.
- **Commands** (`Commands.h`): command pattern for undo/redo (`Add/Remove Component`,
  `Add/Remove Connection`, `MoveComponent`). Ctrl+Z undo, Ctrl+Y / Ctrl+Shift+Z redo (Cmd on macOS).
  `Controls::MakeEvent` fills `InputEvent::shift/ctrl/alt` for every event.
  Commands keep `shared_ptr`s to the objects they touch and find them **by identity**, never by a
  stored index. `AddComponentCommand::redo` (re)registers the gate with `InputResolver`.
- **Circuit** (`LogicElements/LogicElements.h`): `gates` (vector of `shared_ptr<Component>`) +
  `connections` (vector of `shared_ptr<Connection>`). `evaluate()` ticks clocks once, then repeats
  "propagate connections → evaluate gates" until nothing changes (max 100 iterations; a
  combinational loop logs a warning, it must never throw). `rerouteConnection()` rebuilds a wire path.
- **Component** (`Component.h`): base for everything placed on the canvas. Holds `inputs`/`outputs`
  (`Signal` = name + pos + `vector<SignalVal>` bus), bounding box `bd`, an `evaluateFunction`.
  Subclasses: `LogicGate` (AND/OR/NOT/XOR/XNOR/XAND(=NAND)/NOR), `InputElement` (toggle 0/1),
  `Clock`, `Combinational` (MUX), `SubcircuitComponent`, `OutputElement` (probe/lamp: one input
  `In`, no outputs, drawn by `LogicElementsDraw`, not by a texture).
- **`ComponentType` is saved as its integer index** in `.dr` files: append new types at the end only.
- **LogicElementFactory**: the only place gates should be created. It wires the evaluation lambda
  and **registers the component with `InputResolver`**.
- **Input system** (`Component.h` / `Controls.cpp`): `Controls::Controls_update` turns raylib input
  into `InputEvent`s, queues them in `InputResolver`, and `InputResolver::resolve()` broadcasts every
  event to *every* registered `IInputHandler` (`weak_ptr` list). Each handler hit-tests itself.
  "Selection" is `InputResolver::getSelectedHandler()` (vector of `weak_ptr`).
  - A component that is in `circuit->gates` but not registered is visible but dead to input;
    a component registered but not in the circuit is a "ghost". Keep the two in sync.
  - `ActiveWire` is a singleton handler that exists only while a wire is being drawn.
- **Wiring flow**: click a pin → `CircuitController::addConnection` creates a *half-built*
  `Connection` (targetGate == nullptr) and selects it → clicks add wire corners via `ActiveWire` →
  clicking a compatible pin completes it (`is_connected = true`). Right-click cancels.
  Drag-to-connect also works: releasing over a pin calls `Component::completeActiveWire`, and
  `ActiveWire` finishes on that release. `SelectionTool` must not touch an active wire.
  Pin hit test: `Component::findPinAt` picks the nearest pin. Wires start and end on pin positions.
  Components see an event before `ActiveWire`, because handlers are called in registration order.
- **Dragging** re-routes only the moved gate's wires (`UpdateConnection` in `Component.cpp`) and only
  if it moved. `Circuit::removeConnection` resets the driven input to Z.
- **Mouse events**: `Controls` emits `LeftClick` on press, `Down` only after an 80 ms hold, then
  `Release`.
- **GUI** (`GUI/`): `GUIManager` owns windows derived from `GUI::BaseWindow`
  (`Draw`/`Update`). `GUIManager::Show(GUIWindowType)` indexes `windows` **by enum order**, so the
  push order in `GUIManager::Init` must match `GUIWindowType`.
  The Editor renders raylib into a `RenderTexture` shown as an ImGui image; mouse coordinates are
  converted in `Controls::ConvertMouseCoord`.
- **Serialization** (`JsonSerializer.cpp`): `gates` (logic gates, clocks + `tickRate`, muxes) /
  `inputs` / `connections` arrays; connections reference gate ids from the file. Components are
  recreated through `LogicElementFactory::createComponent` (which registers them). Pin lists from
  the file replace the defaults; pin positions are recomputed, not read. `jsonparser_loadCircuit`
  has **no side effects** on the controller — callers decide (`SaveLoad::loadCircuit` →
  `setLoadedCircuit`, `loadSubCircuit` → wraps it in a `SubcircuitComponent`). Subcircuits are not
  saved yet (warning). A connection with fewer than 2 `wires` points is re-routed on load.
- **Textures** (`LogicElements/ComponentTextures.cpp`): global `logicElementTextures` map and the
  `componentInfoList` that feeds the Tools panel. Unloaded in `Application::Close()`. There is no
  NAND (`XAND`) / NOR artwork: they reuse the AND / OR shapes (`xand.png` is actually an XOR shape).
  The `OUTPUT` Tools icon is generated at startup (`makeOutputIcon`).
- **Drawing** (`LogicElementsDraw.cpp`): pins and wires are coloured by value: 0 black, 1 green,
  X purple; pins with no value are blue. The hovered pin's frame is drawn after the wires.
- **Quitting**: `q` (ignored while an ImGui text field is active), window close, or File/Exit →
  `Application::RequestClose()`. Do not use raylib's `SetExitKey` (it fires while typing).

## Conventions

- C++17, `.clang-format` in repo root (Allman braces, 4-space indent). Match surrounding style.
- Use `ClassLogger` (`m_logger.info/warning/error`) instead of `std::cout`. Log levels are ordered
  `DEBUG < INFO < WARNING < ERROR`.
- `SubcircuitComponent` and other components must not call `shared_from_this()` in constructors.
- Mark overrides with `override`. Prefer `shared_ptr`/`weak_ptr` ownership as already used.
- Never edit anything under `external/`.
- `imgui.ini` and `*.dr` are git-ignored (runtime files). Example circuits meant for the repo would
  need an explicit `!` exception in `.gitignore`.
- Commit messages: short imperative English subject (see `git log`).

## Current status (2026-12-11)

- No open PRs. #38–#47 are merged into `master` (`21458d3`). CI is green on Ubuntu, Windows and
  macOS. Only `master` exists locally.
- The new wiring (#47) has been tested headlessly only, not with a real mouse yet.
- No tests in the repo yet (`TODO.md`). Verify changes by building with `-Werror`; for logic changes
  a headless program linking `libCore.a` works (no window needed).

## Pitfalls

- `cpp.yml` runs only on PRs to `master`, so stacked PRs get no CI until they are retargeted.
- `gh pr edit` fails on this repo (Projects classic deprecation error). Use
  `gh api -X PATCH repos/Batucan2601/DigitalSimulator/pulls/<n> -F body=@file` instead.
- Before splitting work into commits, check that each commit builds, e.g. in a `git worktree`.
- When grepping build output, use `error:`. A CMake reconfigure prints `-Werror=...` lines that
  match a plain `error`.
- There is no GUI automation (xdotool etc.) on the dev machine. To check visuals, write a program that:
  - calls `Application::Init(600, 600, …)` (the camera is centred from this size) and then
    `SetWindowSize(...)`, because the editor texture resizes only on `IsWindowResized`;
  - copies the repo's `imgui.ini` next to it;
  - loads the circuit with `setLoadedCircuit`;
  - repeats the `Run()` loop body (including the `appSettings` screen-size update) and calls
    `TakeScreenshot`.
  `Update()` resets hover state from the real mouse every frame.
- Headless input tests: right-clicking a gate opens the context menu, which crashes without a GUI.
  Right-click on empty space instead.
- To set an input's value in code, set `m_type` to `INPUT_0`/`INPUT_1` **and** `m_texture`.

## Session workflow

- `HISTORY.md` is the running log of work sessions. **At the end of each session, append an entry**
  (date, what changed, open issues / next steps) and update this file if architecture or
  conventions changed.
- `TODO.md` is the backlog of agreed-but-not-started work. Move items out when they are done.
