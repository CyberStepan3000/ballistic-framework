#include <cmath>
#include <iostream>
#include <numbers>
#include <set>
#include <stdexcept>

#include "ballistic/astrodynamics/conversions/anomaly_converter.h"
#include "command.h"
#include "kepler_options.h"
#include "parse_number.h"

namespace ballistic::cli {

CommandResult RunAnomaly(const Arguments& args) {
  using astrodynamics::AnomalyConverter;
  using astrodynamics::kepler::KeplerMethod;
  if (args == Arguments{"--help"}) {
    std::cout << "Usage: ballistic_cli anomaly --from mean|eccentric|true|time "
                 "--to mean|eccentric|true|time --value NUMBER\n"
                 "  Angular pairs: --e VALUE (radians in/out)\n"
                 "  Time <-> mean: --n-rad-s RATE [--M0-rad ANGLE] (seconds "
                 "and unwrapped radians)\n"
                 "  True -> time: --e VALUE (--period-s T | --n-rad-s RATE) "
                 "[--tau-s SECONDS]. Unwrapped true angle selects the turn.\n"
                 "  Mean -> eccentric/true: [--method "
                 "bisection|golden-section|fixed-point|newton]\n";
    return {};
  }
  std::optional<double> e, value, rate, reference, period, tau;
  std::optional<KeplerMethod> method;
  std::string_view from, to;
  std::set<std::string_view> seen;
  for (std::size_t i = 0; i < args.size(); ++i) {
    std::string_view flag = args[i];
    if (!seen.insert(flag).second)
      throw std::invalid_argument("Duplicate option: " + args[i]);
    if (++i == args.size())
      throw std::invalid_argument("Missing value after " + std::string(flag));
    const auto& input = args[i];
    if (flag == "--from")
      from = input;
    else if (flag == "--to")
      to = input;
    else if (flag == "--method")
      method = ParseKeplerMethod(input);
    else if (flag == "--e")
      e = ParseNumber<double>(flag, input);
    else if (flag == "--value")
      value = ParseNumber<double>(flag, input);
    else if (flag == "--n-rad-s")
      rate = ParseNumber<double>(flag, input);
    else if (flag == "--period-s")
      period = ParseNumber<double>(flag, input);
    else if (flag == "--tau-s")
      tau = ParseNumber<double>(flag, input);
    else if (flag == "--M0-rad")
      reference = ParseNumber<double>(flag, input);
    else
      throw std::invalid_argument("Unknown option: " + std::string(flag));
  }
  if (!value || !std::isfinite(*value))
    throw std::invalid_argument(
        "Specify a finite --value in radians or seconds.");
  std::optional<double> converted;
  const bool passage = from == "true" && to == "time";
  if (!passage && (tau || period))
    throw std::invalid_argument(
        "--tau-s and --period-s apply to true -> time.");
  if (passage) {
    if (!e || !(*e >= 0 && *e < 1) || rate.has_value() == period.has_value() ||
        method || reference || !std::isfinite(tau.value_or(0)))
      throw std::invalid_argument(
          "True -> time requires --e in [0,1), one of --n-rad-s or --period-s "
          "and optional finite --tau-s.");
    const double scale = period ? *period : *rate;
    if (!std::isfinite(scale) || scale <= 0)
      throw std::invalid_argument(
          "Period or mean motion must be positive and finite.");
    converted = AnomalyConverter::PassageTimeFromTrue(
        *e, *value, period ? 2 * std::numbers::pi / *period : *rate,
        tau.value_or(0));
  } else if (from == "time" || to == "time") {
    if (!(from == "time" && to == "mean") && !(from == "mean" && to == "time"))
      throw std::invalid_argument("Time conversions require mean anomaly.");
    if (e || method || !rate || !std::isfinite(*rate) || *rate <= 0 ||
        !std::isfinite(reference.value_or(0)))
      throw std::invalid_argument(
          "Time conversions take positive finite --n-rad-s and optional finite "
          "--M0-rad.");
    converted = from == "time" ? AnomalyConverter::MeanFromElapsedTime(
                                     *value, *rate, reference.value_or(0))
                               : AnomalyConverter::ElapsedTimeFromMean(
                                     *value, *rate, reference.value_or(0));
  } else {
    if (!e || !(*e >= 0 && *e < 1) || rate || reference ||
        (method && from != "mean"))
      throw std::invalid_argument(
          "Angular conversions take --e in [0, 1); --method applies to mean "
          "input.");
    if (from == "mean" && (to == "eccentric" || to == "true")) {
      auto solve = method.value_or(KeplerMethod::kNewton);
      auto result = to == "true"
                        ? AnomalyConverter::MeanToTrue(*e, *value, solve)
                        : AnomalyConverter::MeanToEccentric(*e, *value, solve);
      if (!result.angle_rad) {
        std::cerr << "status=kepler_failure kepler_status="
                  << KeplerStatusName(result.kepler_result.status) << '\n';
        return {.exit_code = 1};
      }
      converted = result.angle_rad;
    } else if (from == "eccentric" && to == "mean")
      converted = AnomalyConverter::EccentricToMean(*e, *value);
    else if (from == "eccentric" && to == "true")
      converted = AnomalyConverter::EccentricToTrue(*e, *value);
    else if (from == "true" && to == "eccentric")
      converted = AnomalyConverter::TrueToEccentric(*e, *value);
    else if (from == "true" && to == "mean")
      converted = AnomalyConverter::TrueToMean(*e, *value);
    else
      throw std::invalid_argument(
          "Choose two different anomalies: mean, eccentric, true.");
  }
  if (!converted) {
    std::cerr
        << "status=numerical_error Conversion exceeds the numeric range.\n";
    return {.exit_code = 1};
  }
  const std::string unit = passage        ? "passage_time_s"
                           : to == "time" ? "elapsed_s"
                                          : std::string(to) + "_rad";
  return {.fields = {{"status", "success"}, {unit, Number(*converted)}}};
}
}  // namespace ballistic::cli
