#include "menu.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <iostream>
#include <numbers>
#include <optional>
#include <stdexcept>

#include "command.h"
#include "earth_defaults.h"
#include "parse_number.h"
#include "report.h"

namespace ballistic::cli {
namespace {

std::optional<std::string> Prompt(std::string_view label) {
  std::cout << label << " > " << std::flush;
  std::string line;
  if (!std::getline(std::cin, line)) return std::nullopt;
  const auto first = line.find_first_not_of(" \t\r");
  if (first == std::string::npos)
    line.clear();
  else
    line = line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
  if (line == ":back") return std::nullopt;
  return line;
}

std::optional<std::string> Choose(std::string_view label,
                                  const Arguments& choices,
                                  std::string_view fallback = {}) {
  while (auto input = Prompt(label)) {
    if (input->empty()) *input = fallback;
    if (std::ranges::find(choices, *input) != choices.end()) return input;
    std::cout << "Choose one of the listed options.\n";
  }
  return std::nullopt;
}

enum class Range { kAny, kPositive, kEccentricity, kMeanOneTurn };

bool AskNumber(Arguments& args, std::string flag, std::string_view label,
               Range range = Range::kAny, double factor = 1,
               bool optional = false) {
  while (auto input = Prompt(label)) {
    if (optional && input->empty()) return true;
    // Each prompt accepts one number, so a comma can be a decimal separator.
    std::ranges::replace(*input, ',', '.');
    try {
      const double value = ParseNumber<double>(flag, *input) * factor;
      if (std::isfinite(value) && (range != Range::kPositive || value > 0) &&
          (range != Range::kEccentricity || (value >= 0 && value < 1)) &&
          (range != Range::kMeanOneTurn ||
           (value >= 0 && value <= 2 * std::numbers::pi))) {
        args.insert(args.end(), {flag, Number(value)});
        return true;
      }
    } catch (const std::invalid_argument&) {
      // Retry this field.
    }
    std::cout << "Enter a finite number in the indicated range.\n";
  }
  return false;
}

bool Eccentricity(Arguments& args) {
  return AskNumber(args, "--e", "Eccentricity [0, 1)", Range::kEccentricity);
}

struct InputUnit {
  std::string_view symbol;
  double to_si;
};

std::optional<InputUnit> AngleUnit() {
  const auto unit = Choose("Angle unit rad/deg [rad]", {"rad", "deg"}, "rad");
  if (!unit) return std::nullopt;
  return *unit == "deg" ? InputUnit{"deg", std::numbers::pi / 180}
                        : InputUnit{"rad", 1};
}

std::optional<InputUnit> LengthUnit() {
  const auto unit = Choose("Enter lengths in m or km [m]", {"m", "km"}, "m");
  if (!unit) return std::nullopt;
  return *unit == "km" ? InputUnit{"km", 1000} : InputUnit{"m", 1};
}

bool Method(Arguments& args) {
  const auto method = Choose(
      "Method newton/bisection/golden-section/fixed-point [newton]",
      {"newton", "bisection", "golden-section", "fixed-point"}, "newton");
  if (!method) return false;
  args.insert(args.end(), {"--method", *method});
  return true;
}

bool CentralBody(Arguments& args) {
  return AskNumber(
      args, "--mu-m3-s2",
      std::format("GM (mu) in m^3/s^2 [Enter for Earth: {:.9e}]", kEarthMuM3S2),
      Range::kPositive, 1, true);
}

bool KeplerInputs(Arguments& args) {
  auto angle = AngleUnit();
  if (!angle || !Eccentricity(args) ||
      !AskNumber(args, "--M-rad",
                 std::format("Mean anomaly M in {} (0 to {})", angle->symbol,
                             angle->symbol == "deg" ? "360" : "2*pi"),
                 Range::kMeanOneTurn, angle->to_si) ||
      !Method(args) ||
      !AskNumber(args, "--x-tol", "Step tolerance in rad, positive [1e-10]",
                 Range::kPositive, 1, true) ||
      !AskNumber(args, "--f-tol", "Residual tolerance in rad, positive [1e-10]",
                 Range::kPositive, 1, true))
    return false;
  auto history = Choose("Record iteration history y/n [n]", {"y", "n"}, "n");
  if (!history) return false;
  if (*history == "y") args.emplace_back("--history");
  return true;
}

bool GeometryInputs(Arguments& args) {
  const Arguments pairs = {"a,e", "p,e", "rp,ra", "T,e",
                           "a,p", "a,b", "rp,e",  "ra,e"};
  std::cout
      << "a = semimajor axis, p = semilatus rectum, b = semiminor axis,\n"
         "rp/ra = periapsis/apoapsis radii, T = period, e = eccentricity.\n";
  auto pair = Choose(
      "Choose the parameter names first (values follow): a,e / p,e / rp,ra / "
      "T,e / a,p / a,b / rp,e / ra,e [a,e]",
      pairs, "a,e");
  if (!pair) return false;
  auto length = LengthUnit();
  if (!length) return false;
  const auto comma = pair->find(',');
  for (const auto& field : {pair->substr(0, comma), pair->substr(comma + 1)}) {
    if (field == "e") {
      if (!Eccentricity(args)) return false;
    } else if (field == "T") {
      if (!AskNumber(args, "--period-s", "Period in seconds, positive",
                     Range::kPositive))
        return false;
    } else if (!AskNumber(
                   args, "--" + field + "-m",
                   std::format("{} ({}, positive)", field, length->symbol),
                   Range::kPositive, length->to_si))
      return false;
  }
  if (!CentralBody(args)) return false;
  const std::string radius_default =
      std::ranges::find(args, "--mu-m3-s2") == args.end()
          ? std::format("Enter for Earth: {} {}", kEarthRadiusM / length->to_si,
                        length->symbol)
          : "Enter to skip altitudes";
  return AskNumber(args, "--radius-m",
                   std::format("Reference radius ({}, positive) [{}]",
                               length->symbol, radius_default),
                   Range::kPositive, length->to_si, true);
}

bool MotionInputs(Arguments& args) {
  auto length = LengthUnit();
  if (!length ||
      !AskNumber(args, "--a-m",
                 std::format("Semimajor axis a ({}, positive)", length->symbol),
                 Range::kPositive, length->to_si) ||
      !Eccentricity(args) ||
      !AskNumber(args, "--elapsed-s", "Elapsed time from reference in seconds"))
    return false;
  auto angle = AngleUnit();
  return angle &&
         AskNumber(
             args, "--M0-rad",
             std::format("Reference mean anomaly M0 ({}) [0]", angle->symbol),
             Range::kAny, angle->to_si, true) &&
         CentralBody(args) && Method(args);
}

bool AnomalyInputs(Arguments& args) {
  auto from = Choose("Convert from mean/eccentric/true/time",
                     {"mean", "eccentric", "true", "time"});
  if (!from) return false;
  Arguments targets{"mean", "eccentric", "true"};
  if (*from == "mean" || *from == "true") targets.push_back("time");
  if (*from == "time") targets = {"mean"};
  std::erase(targets, *from);
  std::string prompt = "Convert to";
  for (const auto& target : targets) prompt += " " + target;
  auto to = Choose(prompt, targets);
  if (!to) return false;
  args.insert(args.end(), {"--from", *from, "--to", *to});
  auto angle = AngleUnit();
  if (!angle) return false;
  const bool passage = *from == "true" && *to == "time";
  if (passage)
    std::cout << "Measure the angle from periapsis. Add one full turn for each "
                 "later passage.\n";
  if (!AskNumber(args, "--value",
                 *from == "time"
                     ? "Elapsed seconds"
                     : std::format("Input anomaly ({})", angle->symbol),
                 Range::kAny, *from == "time" ? 1 : angle->to_si))
    return false;
  if (passage) {
    if (!Eccentricity(args)) return false;
    auto scale = Choose("Use orbital period or mean motion (period/n) [period]",
                        {"period", "n"}, "period");
    if (!scale) return false;
    const bool period = *scale == "period";
    return AskNumber(args, period ? "--period-s" : "--n-rad-s",
                     period ? "Orbital period in seconds, positive"
                            : "Mean motion in rad/s, positive",
                     Range::kPositive) &&
           AskNumber(args, "--tau-s", "Time at periapsis in seconds [0]",
                     Range::kAny, 1, true);
  }
  if (*from == "time" || *to == "time")
    return AskNumber(args, "--n-rad-s", "Mean motion in rad/s, positive",
                     Range::kPositive) &&
           AskNumber(
               args, "--M0-rad",
               std::format("Reference mean anomaly M0 ({}) [0]", angle->symbol),
               Range::kAny, angle->to_si, true);
  return Eccentricity(args) && (*from != "mean" || Method(args));
}

void Save(const CommandResult& result, bool history) {
  auto format = Choose("File format txt/csv/tsv/dat [txt]",
                       {"txt", "csv", "tsv", "dat"}, "txt");
  if (!format) return;
  while (auto path = Prompt("File path")) {
    if (path->empty()) {
      std::cout << "Enter a file path.\n";
      continue;
    }
    try {
      bool overwrite = std::filesystem::exists(*path);
      if (overwrite) {
        auto yes = Choose("File exists. Overwrite y/n [n]", {"y", "n"}, "n");
        if (!yes || *yes != "y") return;
      }
      SaveReport(*path, result, ParseFormat(*format), history, overwrite);
      std::cout << "Saved " << *path << '\n';
      return;
    } catch (const std::exception& error) {
      std::cerr << "Could not save: " << error.what() << '\n';
    }
  }
}

bool ResultActions(const CommandResult& result) {
  std::cout << "\nResults (SI: m, s, rad)\n";
  WriteReport(std::cout, result, Format::kTxt);
  while (std::cin) {
    Arguments choices{"s", "m", "q"};
    std::string prompt = "s Save result | m Menu | q Exit";
    if (result.history) {
      choices.push_back("h");
      prompt += " | h Save iteration history";
    }
    auto action = Choose(prompt + " [m]", choices, "m");
    if (!action || *action == "m") return true;
    if (*action == "q") return false;
    Save(result, *action == "h");
  }
  return false;
}
}  // namespace

int RunMenu() {
  constexpr std::string_view title = "Ballistic Framework " BALLISTIC_VERSION;
  constexpr std::string_view description =
      "Numerical methods and two-body orbital mechanics.";
  constexpr auto width = std::max(title.size(), description.size());
  const std::string border = "+" + std::string(width + 2, '-') + "+\n";
  std::cout
      << border
      << std::format("| {:<{}} |\n| {:<{}} |\n", title, width, description,
                     width)
      << border
      << "Press Enter for the default in brackets. Type :back to cancel.\n";
  while (std::cin) {
    std::cout << "\n1 Kepler equation\n2 Orbit geometry\n3 Anomaly conversion\n"
                 "4 Orbit motion\n5 Help/About\n0 Exit\n";
    auto choice = Choose("Operation", {"0", "1", "2", "3", "4", "5", "--help"});
    if (!choice || *choice == "0") break;
    if (*choice == "5" || *choice == "--help") {
      std::cout
          << "Kepler solves M = E - e*sin(E). Geometry derives orbit "
             "properties.\n"
             "Anomaly conversion changes phase or time. Orbit motion "
             "gives radius and speed at a time.\n"
             "At the shell, run ballistic_cli --help for scripted commands.\n";
      continue;
    }
    Arguments args;
    std::string_view command;
    bool ready;
    if (*choice == "1") {
      command = "kepler";
      ready = KeplerInputs(args);
    } else if (*choice == "2") {
      command = "orbit-geometry";
      ready = GeometryInputs(args);
    } else if (*choice == "3") {
      command = "anomaly";
      ready = AnomalyInputs(args);
    } else {
      command = "orbit-motion";
      ready = MotionInputs(args);
    }
    if (!ready) continue;
    try {
      const auto result = Calculate(command, args);
      if (!result.fields.empty() && !ResultActions(result)) break;
    } catch (const std::exception& error) {
      std::cerr << error.what() << '\n';
    }
  }
  return 0;
}
}  // namespace ballistic::cli
