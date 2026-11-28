#include "menu.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <numbers>
#include <optional>
#include <stdexcept>

#include "command.h"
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

std::optional<double> AngleUnit() {
  const auto unit = Choose("Angle unit rad/deg [rad]", {"rad", "deg"}, "rad");
  if (!unit) return std::nullopt;
  return *unit == "deg" ? std::numbers::pi / 180 : 1.0;
}

std::optional<double> LengthUnit() {
  const auto unit = Choose("Length unit m/km [m]", {"m", "km"}, "m");
  if (!unit) return std::nullopt;
  return *unit == "km" ? 1000.0 : 1.0;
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
  return AskNumber(args, "--mu-m3-s2",
                   "Central body GM in m^3/s^2, positive [Earth]",
                   Range::kPositive, 1, true);
}

bool KeplerInputs(Arguments& args) {
  auto factor = AngleUnit();
  if (!factor || !Eccentricity(args) ||
      !AskNumber(args, "--M-rad",
                 "Mean anomaly, 0 to one turn in selected unit",
                 Range::kMeanOneTurn, *factor) ||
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
      "Input pair a,e / p,e / rp,ra / T,e / a,p / a,b / rp,e / ra,e [a,e]",
      pairs, "a,e");
  if (!pair) return false;
  auto factor = LengthUnit();
  if (!factor) return false;
  const auto comma = pair->find(',');
  for (const auto& field : {pair->substr(0, comma), pair->substr(comma + 1)}) {
    if (field == "e") {
      if (!Eccentricity(args)) return false;
    } else if (field == "T") {
      if (!AskNumber(args, "--period-s", "Period in seconds, positive",
                     Range::kPositive))
        return false;
    } else if (!AskNumber(args, "--" + field + "-m",
                          field + " in selected length unit, positive",
                          Range::kPositive, *factor))
      return false;
  }
  return CentralBody(args) && AskNumber(args, "--radius-m",
                                        "Reference radius in selected length "
                                        "unit, positive [body default]",
                                        Range::kPositive, *factor, true);
}

bool MotionInputs(Arguments& args) {
  auto length = LengthUnit();
  if (!length ||
      !AskNumber(args, "--a-m",
                 "Semimajor axis in selected length unit, positive",
                 Range::kPositive, *length) ||
      !Eccentricity(args) ||
      !AskNumber(args, "--elapsed-s", "Elapsed time from reference in seconds"))
    return false;
  auto angle = AngleUnit();
  return angle &&
         AskNumber(args, "--M0-rad",
                   "Reference mean anomaly in selected angle unit [0]",
                   Range::kAny, *angle, true) &&
         CentralBody(args) && Method(args);
}

bool AnomalyInputs(Arguments& args) {
  auto from = Choose("Convert from mean/eccentric/true/time",
                     {"mean", "eccentric", "true", "time"});
  if (!from) return false;
  Arguments targets{"mean", "eccentric", "true"};
  if (*from == "mean") targets.push_back("time");
  if (*from == "time") targets = {"mean"};
  std::erase(targets, *from);
  std::string prompt = "Convert to";
  for (const auto& target : targets) prompt += " " + target;
  auto to = Choose(prompt, targets);
  if (!to) return false;
  args.insert(args.end(), {"--from", *from, "--to", *to});
  auto angle = AngleUnit();
  if (!angle) return false;
  if (!AskNumber(args, "--value",
                 *from == "time" ? "Elapsed seconds"
                                 : "Anomaly in selected angle unit",
                 Range::kAny, *from == "time" ? 1 : *angle))
    return false;
  if (*from == "time" || *to == "time")
    return AskNumber(args, "--n-rad-s", "Mean motion in rad/s, positive",
                     Range::kPositive) &&
           AskNumber(args, "--M0-rad",
                     "Reference mean anomaly in selected angle unit [0]",
                     Range::kAny, *angle, true);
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
  std::cout << "Ballistic Framework " << BALLISTIC_VERSION
            << "\nNumerical methods and two-body orbital mechanics.\n"
               "Type :back to cancel a prompt. Results use metres, seconds and "
               "radians.\n";
  while (std::cin) {
    std::cout << "\n1 Kepler equation\n2 Orbit geometry\n3 Anomaly conversion\n"
                 "4 Orbit motion\n5 Help/About\n0 Exit\n";
    auto choice = Choose("Operation", {"0", "1", "2", "3", "4", "5"});
    if (!choice || *choice == "0") break;
    if (*choice == "5") {
      std::cout << "Kepler solves M = E - e*sin(E). Geometry derives orbit "
                   "properties.\n"
                   "Anomaly conversion changes phase or time. Orbit motion "
                   "gives radius and speed at a time.\n"
                   "Use --help for scripted commands. Press Enter to accept a "
                   "bracketed default.\n";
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
