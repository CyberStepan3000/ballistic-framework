#include <charconv>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>

#include "ballistic/astrodynamics/kepler/kepler_solver.h"

namespace {
namespace kepler = ballistic::astrodynamics::kepler;
namespace rf = ballistic::numerics::root_finding;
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

KeplerMethod ParseMethod(std::string_view name) {
  if (name == "bisection") return KeplerMethod::kBisection;
  if (name == "golden-section") return KeplerMethod::kGoldenSection;
  if (name == "fixed-point") return KeplerMethod::kFixedPoint;
  if (name == "newton") return KeplerMethod::kNewton;
  throw std::invalid_argument("Unknown method: " + std::string(name));
}

template <typename T>
T ParseNumber(std::string_view arg, std::string_view value) {
  T number{};
  const char* end = value.data() + value.size();
  const auto parsed = std::from_chars(value.data(), end, number);
  if (parsed.ec != std::errc{} || parsed.ptr != end) {
    throw std::invalid_argument("Invalid number for " + std::string(arg));
  }
  return number;
}

std::string_view StatusName(rf::SolverStatus status) {
  switch (status) {
    case rf::SolverStatus::kConverged:
      return "converged";
    case rf::SolverStatus::kMaxIterations:
      return "max_iterations";
    case rf::SolverStatus::kInvalidInput:
      return "invalid_input";
    case rf::SolverStatus::kInvalidBracket:
      return "invalid_bracket";
    case rf::SolverStatus::kZeroDerivative:
      return "zero_derivative";
    case rf::SolverStatus::kNumericalError:
      return "numerical_error";
    case rf::SolverStatus::kStagnation:
      return "stagnation";
  }
  return "unknown";
}

void PrintHistory(const rf::RootResult& result) {
  std::cout << "iteration E_rad abs_residual_rad step_rad left_rad right_rad\n";
  for (const auto& sample : result.history) {
    std::cout << sample.iteration << ' ' << sample.x << ' '
              << sample.absolute_residual;
    if (sample.step)
      std::cout << ' ' << *sample.step;
    else
      std::cout << " -";
    if (sample.bracket)
      std::cout << ' ' << sample.bracket->left << ' ' << sample.bracket->right;
    else
      std::cout << " - -";
    std::cout << '\n';
  }
}

int Run(int argc, char* argv[]) {
  const std::string_view command = argc > 1 ? argv[1] : "";
  if (argc == 1 || (argc == 2 && command == "--version")) {
    std::cout << "Ballistic Framework " << BALLISTIC_VERSION << '\n';
    return 0;
  }
  if ((argc == 2 && command == "--help") ||
      (argc == 3 && command == "kepler" &&
       std::string_view(argv[2]) == "--help")) {
    std::cout << kHelp;
    return 0;
  }
  if (command != "kepler")
    throw std::invalid_argument("Expected the kepler command.");

  std::optional<double> e, m;
  std::optional<KeplerMethod> method;
  std::string_view method_name;
  rf::RootOptions options;
  std::set<std::string_view> seen;
  for (int i = 2; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (!seen.insert(arg).second)
      throw std::invalid_argument("Duplicate option: " + std::string(arg));
    if (arg == "--history") {
      options.record_history = true;
      continue;
    }
    if (i + 1 >= argc)
      throw std::invalid_argument("Expected a value after " + std::string(arg));
    const std::string_view value(argv[++i]);
    if (arg == "--e")
      e = ParseNumber<double>(arg, value);
    else if (arg == "--M-rad")
      m = ParseNumber<double>(arg, value);
    else if (arg == "--method") {
      method_name = value;
      method = ParseMethod(value);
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
  std::cout << std::setprecision(std::numeric_limits<double>::max_digits10)
            << "method=" << method_name
            << " status=" << StatusName(result.status) << '\n';
  if (result.root) std::cout << "E_rad=" << *result.root << '\n';
  if (result.absolute_residual)
    std::cout << "abs_residual_rad=" << *result.absolute_residual << '\n';
  std::cout << "iterations=" << stats.iterations
            << " f_evaluations=" << stats.function_evaluations
            << " df_evaluations=" << stats.first_derivative_evaluations
            << " d2f_evaluations=" << stats.second_derivative_evaluations
            << " phi_evaluations=" << stats.iteration_function_evaluations
            << '\n';
  if (options.record_history) PrintHistory(result);
  return result.status == rf::SolverStatus::kConverged ? 0 : 1;
}
}  // namespace

int main(int argc, char* argv[]) {
  try {
    return Run(argc, argv);
  } catch (const std::exception& error) {
    std::cerr << error.what() << "\nRun ballistic_cli --help for usage.\n";
    return 2;
  }
}
