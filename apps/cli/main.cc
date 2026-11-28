#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>

#include "command.h"
#include "menu.h"
#include "orbit_geometry_command.h"
#include "orbit_motion_command.h"
#include "report.h"

namespace ballistic::cli {
CommandResult Calculate(std::string_view command, const Arguments& args) {
  if (command == "kepler") return RunKepler(args);
  if (command == "orbit-geometry") return RunOrbitGeometry(args);
  if (command == "orbit-motion") return RunOrbitMotion(args);
  if (command == "anomaly") return RunAnomaly(args);
  throw std::invalid_argument(
      "Expected kepler, orbit-geometry, anomaly or orbit-motion.");
}

namespace {
int Run(int argc, char* argv[]) {
  if (argc == 1) return RunMenu();
  std::string_view command = argv[1];
  if (argc == 2 && command == "--version") {
    std::cout << "Ballistic Framework " << BALLISTIC_VERSION << '\n';
    return 0;
  }
  if (argc == 2 && command == "--help") {
    std::cout << "Ballistic Framework " << BALLISTIC_VERSION
              << "\n"
                 "Run without arguments for the interactive menu.\n"
                 "Commands: kepler (solve for eccentric anomaly from mean "
                 "anomaly), orbit-geometry, anomaly, orbit-motion.\n"
                 "Run COMMAND --help for inputs. All calculations accept "
                 "[--format txt|csv|tsv|dat] [--output PATH].\n"
                 "With kepler --history, explicit export selects the separate "
                 "iteration table.\n";
    return 0;
  }

  Arguments args;
  std::optional<Format> format;
  std::optional<std::string> path;
  for (int i = 2; i < argc; ++i) {
    const std::string_view flag = argv[i];
    if (flag == "--format" || flag == "--output") {
      if (++i == argc)
        throw std::invalid_argument("Missing value after " + std::string(flag));
      if (flag == "--format") {
        if (format) throw std::invalid_argument("Duplicate --format.");
        format = ParseFormat(argv[i]);
      } else {
        if (path || !*argv[i])
          throw std::invalid_argument("Specify one nonempty --output path.");
        path = argv[i];
      }
    } else {
      args.emplace_back(flag);
      if (flag != "--history" && flag != "--help" && i + 1 < argc)
        args.emplace_back(argv[++i]);
    }
  }
  const CommandResult result = Calculate(command, args);
  if (result.fields.empty()) return result.exit_code;
  const auto selected = format.value_or(Format::kTxt);
  const bool history_only = result.history && (path || format);
  if (path)
    SaveReport(*path, result, selected, history_only, true);
  else {
    WriteReport(std::cout, result, selected, history_only);
    if (result.history && !history_only)
      WriteReport(std::cout, result, selected, true);
  }
  return result.exit_code;
}
}  // namespace
}  // namespace ballistic::cli

int main(int argc, char* argv[]) {
  try {
    return ballistic::cli::Run(argc, argv);
  } catch (const std::exception& error) {
    std::cerr << error.what() << "\nRun ballistic_cli --help for usage.\n";
    return 2;
  }
}
