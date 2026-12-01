# Ballistic Framework

Ballistic Framework is an educational C++20 library and command-line application
for numerical analysis and civilian orbital mechanics. The project prioritizes
mathematical correctness, readable implementations and reproducible experiments.

## Repository layout

~~~text
.
├── include/ballistic/       Public C++ headers
│   ├── numerics/            Scalar root-finding contracts and solvers
│   └── astrodynamics/       Orbital elements, Kepler solvers, conversions and motion
├── src/                     Implementations of the two library modules
├── apps/cli/                Commands, interactive menu and report output
├── tests/
│   ├── numerics/            Solver and options tests
│   ├── astrodynamics/       Orbital mechanics tests
│   └── cli/                 End-to-end CLI checks run by CTest
└── docs/
    ├── index.html           Standalone user reference with Russian mathematical notes
    └── .nojekyll            GitHub Pages marker for static files
~~~

## Project files

| File | When to use it |
| --- | --- |
| [README.md](README.md) | To build the project as a user or find a CLI example. |
| [ARCHITECTURE.md](ARCHITECTURE.md) | To check which module owns a change and which public contracts it affects. |
| [MATHEMATICS.md](MATHEMATICS.md) | To check model assumptions, units and stopping rules, or find a derivation. |
| [ROADMAP.md](ROADMAP.md) | To identify the requested milestone, its scope and its acceptance criteria. |
| [CHANGELOG.md](CHANGELOG.md) | To find user-visible changes by release. |
| [AGENTS.md](AGENTS.md) · [RULES.md](RULES.md) | This file maps the repository. The rulebook defines the working procedures. |
| [CMakeLists.txt](CMakeLists.txt) | To verify the project version, build targets, dependencies and registered tests. |
| [.clang-format](.clang-format) · [.gitignore](.gitignore) · [.vscode/settings.json](.vscode/settings.json) | To check formatting, ignored files and editor settings, respectively. |
| [LICENSE](LICENSE) | To check the MIT license terms. |

## Working rules

| When | Rule to apply |
| --- | --- |
| Starting a task | Check scope, existing changes and any conflict between the code and its specification. [Task scope and decisions](RULES.md#task-scope-and-decisions) |
| Editing C++ or a numerical method | Preserve module boundaries, units and failure contracts. [Development](RULES.md#development) |
| Configuring a build | Match the generator to the installed compiler and select the intended configuration. [Building](RULES.md#building) |
| Validating a change or release candidate | Choose checks for the affected behavior and run the full suite in both configurations for a release candidate. [Testing](RULES.md#testing) |
| Writing or reviewing documentation | Check claims against the implementation, reproduce examples and verify links. [Writing and checking documentation](RULES.md#writing-and-checking-documentation) |
| Finishing a task | Review the diff and report actual check results and open issues. [Final review](RULES.md#final-review) |

## Git workflow

Before editing files or performing a Git operation, check the branch and the
owner's authorization. The standing authorization for requested feature
milestones is described in [Git version control](RULES.md#git-version-control).
