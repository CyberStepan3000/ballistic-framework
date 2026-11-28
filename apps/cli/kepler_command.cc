#include <iostream>
#include <set>
#include <stdexcept>

#include "command.h"
#include "kepler_options.h"
#include "parse_number.h"

namespace ballistic::cli {
namespace {
namespace kepler = astrodynamics::kepler;
namespace rf = numerics::root_finding;
using kepler::KeplerMethod;
constexpr std::string_view kHelp =
    "Usage: ballistic_cli kepler --e VALUE --M-rad VALUE --method NAME\n"
    "       [--x-tol RAD] [--f-tol RAD] [--max-iterations N] [--history]\n"
    "Solve M = E - e*sin(E) for E in radians.\n"
    "  --e             Eccentricity, 0 <= e < 1\n"
    "  --M-rad         Mean anomaly in radians, 0 <= M <= 2*pi\n"
    "  --method        bisection | golden-section | fixed-point | newton\n"
    "  --x-tol         Step or bracket half-width tolerance (default 1e-10 "
    "rad)\n"
    "  --f-tol         Residual tolerance (default 1e-10 rad)\n"
    "  --max-iterations  Positive update limit (default 1000)\n"
    "  --history       Print one row per recorded iteration\n"
    "Example: ballistic_cli kepler --e 0.75 --M-rad 0.8928 --method newton\n";

}  // namespace

CommandResult RunKepler(const Arguments& args) {
  if (args == Arguments{"--help"}) {
    std::cout << kHelp;
    return {};
  }
  std::optional<double> e, m;
  std::optional<KeplerMethod> method;
  std::string_view method_name;
  rf::RootOptions options;
  std::set<std::string_view> seen;
  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string_view arg(args[i]);
    if (!seen.insert(arg).second)
      throw std::invalid_argument("Duplicate option: " + std::string(arg));
    if (arg == "--history") {
      options.record_history = true;
      continue;
    }
    if (i + 1 >= args.size())
      throw std::invalid_argument("Expected a value after " + std::string(arg));
    const std::string_view value(args[++i]);
    if (arg == "--e")
      e = ParseNumber<double>(arg, value);
    else if (arg == "--M-rad")
      m = ParseNumber<double>(arg, value);
    else if (arg == "--method") {
      method_name = value;
      method = ballistic::cli::ParseKeplerMethod(value);
    } else if (arg == "--x-tol")
      options.x_tolerance = ParseNumber<double>(arg, value);
    else if (arg == "--f-tol")
      options.f_tolerance = ParseNumber<double>(arg, value);
    else if (arg == "--max-iterations")
      options.max_iterations = ParseNumber<std::size_t>(arg, value);
    else
      throw std::invalid_argument("Unknown option: " + std::string(arg));
  }
  if (!e || !m || !method)
    throw std::invalid_argument("Specify --e, --M-rad and --method.");
  if (!rf::IsValidRootOptions(options))
    throw std::invalid_argument(
        "Tolerances must be finite and positive; max-iterations must be "
        "positive.");
  const auto result = kepler::KeplerSolver::Solve(*e, *m, *method, options);
  if (result.status == rf::SolverStatus::kInvalidInput)
    throw std::invalid_argument(
        "Expected finite eccentricity in [0, 1) and mean anomaly in [0, 2*pi] "
        "rad.");

  const auto& stats = result.statistics;
  CommandResult report;
  report.exit_code = result.status == rf::SolverStatus::kConverged ? 0 : 1;
  if (report.exit_code != 0)
    std::cerr << "Kepler solver status=" << KeplerStatusName(result.status)
              << '\n';
  report.fields = {{"method", std::string(method_name)},
                   {"status", std::string(KeplerStatusName(result.status))}};
  if (result.root) report.fields.emplace_back("E_rad", Number(*result.root));
  if (result.absolute_residual)
    report.fields.emplace_back("abs_residual_rad",
                               Number(*result.absolute_residual));
  report.fields.emplace_back("iterations", std::to_string(stats.iterations));
  report.fields.emplace_back("f_evaluations",
                             std::to_string(stats.function_evaluations));
  report.fields.emplace_back(
      "df_evaluations", std::to_string(stats.first_derivative_evaluations));
  report.fields.emplace_back(
      "d2f_evaluations", std::to_string(stats.second_derivative_evaluations));
  report.fields.emplace_back(
      "phi_evaluations", std::to_string(stats.iteration_function_evaluations));
  if (options.record_history) {
    auto& history = report.history.emplace();
    history.columns = {"iteration", "E_rad",    "abs_residual_rad",
                       "step_rad",  "left_rad", "right_rad"};
    for (const auto& s : result.history) {
      history.rows.push_back({std::to_string(s.iteration), Number(s.x),
                              Number(s.absolute_residual),
                              s.step ? Number(*s.step) : "",
                              s.bracket ? Number(s.bracket->left) : "",
                              s.bracket ? Number(s.bracket->right) : ""});
    }
  }
  return report;
}
}  // namespace ballistic::cli
