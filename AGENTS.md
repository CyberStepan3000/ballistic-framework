# Ballistic Framework — instructions for coding agents

## Project intent

Personal educational and scientific C++ framework for numerical analysis and civilian orbital mechanics. Build a reusable library and a console application incrementally. Mathematical correctness, understandable implementations and reproducible experiments take precedence over premature optimization or abstraction.

## Read the relevant specifications

- [ARCHITECTURE.md](ARCHITECTURE.md): modules, public contracts and decisions.
- [ROADMAP.md](ROADMAP.md): scope, order and acceptance criteria for milestones.
- [MATHEMATICS.md](MATHEMATICS.md): formulas, conventions, numerical requirements and documentation policy.

For each task, inspect relevant existing code and these specifications as needed. Do not implement future milestones unless explicitly requested. If a specification conflicts with existing code or the source material, report the conflict instead of silently changing either. The owner approves changes to public contracts, dependencies and mathematical assumptions.

## Development rules

- Use C++20 and CMake target-based configuration. Start with static libraries and a CLI executable. No network API, DLL, GUI or Python bindings in the first milestone.
- Follow [Google C++ Style](https://google.github.io/styleguide/cppguide.html): `.h` and `.cc`, two-space indentation, type and ordinary function names `PascalCase`, variables and struct fields `snake_case`, private class fields `snake_case_`, constants and enum values `kPascalCase`. Accessors may use `snake_case`. Use `BasedOnStyle: Google` and 80 columns in `.clang-format`.
- English identifiers, public API comments and diagnostics. Write mathematical documentation in Russian; use LaTeX formulas and link to the corresponding implementation and tests.
- Prefer RAII, value semantics, composition and const correctness. Use polymorphism for numerical solver families where it enables interchangeability; do not make every function a class. No unnecessary singletons, global mutable state, raw owning pointers, or speculative abstractions.
- Keep `numerics` independent of astrodynamics, I/O, CLI and research. No console output, file I/O, global configuration or timing inside numerical algorithms. No use of Eigen until it is needed and approved. Do not add dependencies or fetch packages automatically without permission.
- Internal units: metres, seconds, radians, m/s, m³/s²; `double` for scalar real values. Validate finite inputs and numerical intermediates where relevant. Never silently mix units, frames or epochs.
- Expected numerical failure (nonconvergence, invalid bracket, zero derivative, invalid solver input) is a result status, not an exception. Value-object factories may throw `std::invalid_argument` for invalid construction; user-facing builders return diagnostics. Catch exceptions at the CLI boundary. This is an explicit pragmatic deviation from Google's exception policy.
- Never report convergence without checking the documented stopping rule. Distinguish residual from actual solution error. Record function/derivative evaluation counts consistently. Iteration history is opt-in; benchmarks disable history and I/O.
- Add automated tests for new algorithms, edge cases and failure paths. Initially use dependency-free CTest executables; do not rely solely on `assert` (disabled in Release). Add GoogleTest only by explicit decision.

## Workflow

1. Inspect the working tree and relevant specs. Respect existing user changes. For substantial tasks state the planned files, contracts, and tests first.
2. Implement only the requested milestone in small coherent changes. Avoid unrelated refactors and empty placeholders for future modules.
3. Build with the available compiler and run CTest. Test Debug and Release when practical. If tools are unavailable, report exactly what could not be run; never claim unexecuted tests passed.
4. Update API comments, Russian mathematical pages, and roadmap status only for completed work. Preserve traceability to algorithm sources.
5. Summarize changed files, mathematical assumptions, commands executed, test results, remaining issues and any deviations. Follow the Git workflow below. Changes to remote configuration and dependency installation require owner approval.

## Git Workflow

The project follows a simplified Git Flow branching strategy.

- `main`: stable, tested releases only.
- `develop`: integration branch for ongoing development.
- `feature/*`: new functionality.
- `fix/*`: bug fixes.
- `refactor/*`: internal architecture improvements.
- `docs/*`: documentation changes.
- `ci/*`: build and CI/CD configuration.

### Agent restrictions

- Always check the current Git branch before modifying files.
- Do not modify files directly on `main` or `develop` without explicit permission.
- Implement each task in its designated working branch.
- Do not create, delete, or switch branches without user approval.
- Do not commit, push, merge, rebase, or force-push without explicit user approval.
- Do not discard existing user changes.
- Run relevant tests before proposing a commit.
- Report modified files, test results, and unresolved issues after completing a task.

The owner authorizes the following workflow for feature milestones requested
from ROADMAP.md:

1. Start each milestone on its designated feature branch from local `develop`.
2. After the relevant checks pass, make a local Conventional Commit and push
   the feature branch to `origin`.
3. Switch to local `develop` and integrate the pushed branch with
   `git merge --ff-only`. If fast-forward is unavailable, report the divergence
   for review.
4. Stop for the milestone review. Start the next requested milestone in its
   designated feature branch from the updated local `develop`.

Pushing other branches, creating release tags, and publishing releases require
separate authorization.

### Commit conventions

Use Conventional Commits:

- `feat(numerics): implement bisection method`
- `fix(astrodynamics): correct anomaly conversion`
- `test(numerics): add convergence tests`
- `docs: describe Newton method`
- `refactor(core): simplify solver interface`
- `build: configure CMake targets`
- `ci: configure GitHub Actions`

Keep commits focused on a single logical change.

## Typical build commands

The CLI gets its version from the root CMake project. For a release candidate,
configure fresh Debug and Release build directories, run the full CTest suite
in each, and check the built CLI with `--version`. Running it without arguments
opens the interactive menu.

From the repository root after CMake configuration is implemented:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Use `-DCMAKE_BUILD_TYPE=Release` for single-config Release builds (prefer a separate build directory). `--config Release` selects Release for multi-config generators. Adapt to the installed Windows toolchain rather than assuming Ninja, MSVC or MinGW is available.
