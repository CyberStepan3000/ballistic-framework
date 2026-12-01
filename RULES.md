# Ballistic Framework working rules

Use the [repository guide](AGENTS.md) to locate the source, specification and
checks for the task at hand.

## Task scope and decisions

1. Before editing, run `git status --short --branch` and inspect the relevant
   diff. Identify the user's existing changes and the branch designated for the
   task. Apply the permissions in [Git version control](#git-version-control).
2. Read the affected public headers, implementation and tests. For a milestone,
   use its acceptance criteria in [ROADMAP.md](ROADMAP.md). For substantial
   work, identify the files, public contracts and checks you expect to touch
   before making changes.
3. If a specification, source reference and implementation disagree, describe
   the discrepancy and its effect. Correct a stale description when the task
   authorizes a documentation update, and report what changed. Changes to public
   contracts, dependencies and mathematical assumptions require owner approval
   before implementation.
4. Work in small changes that deliver the requested behavior. Future milestones
   require a request of their own. Avoid unrelated refactoring and placeholder
   modules.

## Development

### Modules and C++ style

- Use C++20 and target-based CMake. The initial scope is static libraries and a
  CLI. A network API, DLL, GUI and Python bindings are outside that milestone.
  Consult [ARCHITECTURE.md](ARCHITECTURE.md) for boundaries and
  [CMakeLists.txt](CMakeLists.txt) for the actual dependency direction.
- Keep `ballistic_numerics` independent of astrodynamics, research, the CLI
  and I/O. Put console interaction and file handling in the application.
  Keep timing and global configuration out of numerical algorithms.
- Prefer RAII, value semantics, composition and const correctness. Use
  polymorphism where callers interchange solver implementations. Avoid raw
  owning pointers, global mutable state, unnecessary singletons and classes
  that merely wrap a function.
- Follow the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html)
  with the project's naming and exception conventions. Use `.h` and `.cc`,
  two spaces and the Google base style with an 80-column limit in
  [.clang-format](.clang-format). Use `PascalCase` for types and ordinary
  functions, `snake_case` for variables and struct fields, `snake_case_` for
  private class fields, and `kPascalCase` for constants and enumerators.
  Accessors may use `snake_case`.
- Use English for identifiers, public API comments and diagnostics. Reuse
  existing types and targets where their contracts fit. Obtain owner approval
  before adding, installing or automatically fetching dependencies. This also
  applies to Eigen and test frameworks.

### Numerical contracts

- Use `double` for real scalars. Internal units are metres, seconds, radians,
  metres per second and cubic metres per second squared for the gravitational
  parameter. Make units, reference frames and epochs explicit at interfaces.
  Check finite inputs and intermediate results where the contract requires it.
- Return a result status for expected solver failures such as invalid input,
  an invalid bracket, a zero derivative or exhausted iterations. A result may
  contain a finite trial point on failure. Callers must inspect the status.
- Preserve each construction contract. For example, `CelestialBody::Create`
  returns an empty `std::optional` for invalid parameters and `OrbitBuilder`
  returns a status with a diagnostic. A value-object factory may throw
  `std::invalid_argument` when its contract specifies it. This is the project's
  exception to the Google style policy. Catch exceptions at the CLI boundary.
- Report convergence only when the method's documented stopping rule holds.
  Label the residual explicitly. If a reference solution is available, report
  the error against it. Label theoretical error bounds as such. Count actual
  function, derivative and iteration-function calls, including initial and
  failing calls. Make history opt-in. When benchmarking, disable history and
  keep I/O outside the measurement.

## Building

Use an installed C++20 compiler and standard library supported by the project.
The minimum CMake version and targets are defined in
[CMakeLists.txt](CMakeLists.txt). Platform-specific prerequisites are in
[README.md](README.md). Select a generator that matches the available
toolchain. Use a separate build directory when changing compiler or generator.

The following commands run from the repository root with Ninja and GNU C++.
For a single-configuration generator, select the build type at configuration
time and keep Debug and Release in separate directories.

~~~sh
cmake -S . -B build-debug -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure

cmake -S . -B build-release -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-release
ctest --test-dir build-release --output-on-failure
~~~

With a multi-configuration generator such as Visual Studio, configure the
generator once per build directory. Select the same configuration for build
and test, for example `cmake --build build-msvc --config Debug` followed by
`ctest --test-dir build-msvc -C Debug --output-on-failure`. Use `Release` in
both commands for the Release configuration. The README includes the Visual
Studio configure command.

## Testing

- **Code and build changes.** Build the affected targets and run CTest. A
  filtered run is useful during development, for example
  `ctest --test-dir build-debug -R "^numerics[.]" --output-on-failure`.
  Run the full suite for changes to shared contracts or build configuration.
  Exercise both Debug and Release when practical.
- **New algorithms and fixes.** Cover the ordinary case, boundary inputs and
  relevant failure statuses. Use an independent reference, analytic solution
  or invariant for accuracy checks. For solver changes, check the documented
  stopping condition, evaluation counts and history behavior where affected.
  A regression test should exercise the public entry point that failed.
- **Test implementation.** Keep library tests in their module's directory
  under [tests](tests). Use dependency-free executables registered with CTest.
  Check failures explicitly and return a failing exit code in Release as well
  as Debug. Plain `assert` alone is insufficient. CLI tests may use CMake
  scripts to run the executable and inspect its output and exit status.
  Introducing GoogleTest requires an explicit owner decision.
- **Documentation changes.** Check the paths, anchors and claims affected by
  the edit. Reproduce newly documented commands or numerical examples when
  applicable. For a prose-only change, document the checks that establish the
  text is correct. See [Writing and checking documentation](#writing-and-checking-documentation).
- **Release candidates.** Configure fresh Debug and Release build directories.
  Build and run the complete CTest suite in each. Run each built CLI with
  `--version` and compare the output with the root CMake project version. With
  the Ninja example on Windows, use `.\build-debug\ballistic_cli.exe --version`
  and `.\build-release\ballistic_cli.exe --version`. Running the program with
  no arguments opens the interactive menu.

## Git version control

### Branches and permissions

Use `main` for stable, tested releases and `develop` for integration. Choose
the working branch by purpose. Use `feature/*` for functionality, `fix/*` for
bug fixes, `refactor/*` for internal changes, `docs/*` for documentation and
`ci/*` for build or CI/CD configuration.

Before modifying files, verify the current branch and working tree. Direct
edits on `main` or `develop` require explicit owner permission. Creating,
switching or deleting branches, committing, pushing, merging, rebasing and
force-pushing require explicit authorization. The owner has granted the
specific sequence below in advance. A request to edit documentation on a
working branch authorizes local edits. Pushing that branch, including a Pages
branch, requires authorization for the push.

### Requested roadmap feature milestones

When the owner requests a feature milestone from [ROADMAP.md](ROADMAP.md),
the following sequence is already authorized for its designated feature branch.

1. Start from local `develop`. Create or switch to the designated `feature/*`
   branch, preserving existing user changes.
2. Implement the milestone and run its acceptance checks. After they pass,
   make a local Conventional Commit and push that feature branch to `origin`.
3. Switch to local `develop` and integrate the pushed feature branch with
   `git merge --ff-only <feature-branch>`. If fast-forward is unavailable,
   report the divergence for review.
4. Stop for milestone review. Start the next requested milestone on its
   designated branch from the updated local `develop`.

Pushing `develop` or any other branch outside that sequence, creating release
tags, publishing releases and changing remote configuration require separate
owner authorization.

### Preparing a commit

Run the checks relevant to the change before proposing a commit. Review the
diff and stage only the intended changes, including only the relevant hunks
when a file also contains the owner's edits. Check `git diff --cached` before
committing to avoid including the owner's staged work. Preserve both staged
and unstaged changes. Keep each commit focused on one logical change.

Use Conventional Commits, for example `feat(numerics): implement bisection`,
`fix(astrodynamics): correct anomaly conversion` or `docs: describe the build`.
Use `test` for tests, `refactor` for internal restructuring, `build` for build
configuration and `ci` for continuous integration.

## Writing and checking documentation

| When the change affects | Update or check |
| --- | --- |
| Public types, inputs, outputs or failure behavior | English comments in [public headers](include/ballistic) and the affected contracts in [ARCHITECTURE.md](ARCHITECTURE.md). |
| A model, algorithm or numerical convention | [MATHEMATICS.md](MATHEMATICS.md) for shared conventions and the corresponding Russian section of the [HTML reference](docs/index.html) for the derivation. |
| Build instructions or CLI behavior | Reproduce the command in [README.md](README.md). Check the [HTML reference](docs/index.html) when its documented version is affected. |
| Milestone or release status | Mark [ROADMAP.md](ROADMAP.md) criteria complete only after verification. Record user-visible release changes in [CHANGELOG.md](CHANGELOG.md). |
| Repository structure or working procedures | Keep the map and rule links in [AGENTS.md](AGENTS.md) accurate. Maintain detailed procedures here. |

Write mathematical explanations in Russian. Use LaTeX in Markdown and MathML or accessible HTML in the standalone reference. For a method, state
its domain, units, assumptions and applicable convergence or error criteria.
Identify the algorithm source and link the implementation and tests. When
adapting a slide or publication, describe any difference from the source.
Identify rounded reference values and the tolerances used to check examples.

Check current behavior against the headers, implementation, build definitions
and tests. Label planned functionality as planned. Resolve relative links from
the file that contains them and check heading fragments, including incoming
links after a heading is renamed. For a runnable example, verify the arguments,
units and output against the documented version.

## Final review

Read the final diff alongside the request. Confirm that the intended files
are present, links and examples still work and the applicable checks ran.
Use `git status --short --branch` to identify pre-existing edits and new files.
Report the changed files, any change to mathematical assumptions, the commands
actually run and their outcomes. If a check failed or a tool was unavailable,
identify the affected configuration, deviations and anything still unverified.
