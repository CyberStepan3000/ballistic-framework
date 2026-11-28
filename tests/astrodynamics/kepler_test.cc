#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>

#include "ballistic/astrodynamics/kepler/kepler_equation.h"
#include "ballistic/astrodynamics/kepler/kepler_solver.h"

namespace {
using namespace ballistic::astrodynamics::kepler;
namespace rf = ballistic::numerics::root_finding;
constexpr double kTwoPi = 2 * std::numbers::pi;

void Check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

void CheckReference(KeplerMethod method, double e, double m, double reference) {
  const rf::RootOptions options{
      .x_tolerance = 1e-12, .f_tolerance = 1e-12, .record_history = true};
  auto result = KeplerSolver::Solve(e, m, method, options);
  const auto eq = KeplerEquation::Create(e, m).value();
  Check(result.status == rf::SolverStatus::kConverged && result.root &&
            std::abs(*result.root - reference) <= options.x_tolerance &&
            result.absolute_residual == std::abs(eq.Residual(*result.root)) &&
            *result.absolute_residual <= options.f_tolerance,
        "Solution differs from independent reference.");
  const auto& start = result.history.at(0);
  const auto& stats = result.statistics;
  if (method == KeplerMethod::kBisection ||
      method == KeplerMethod::kGoldenSection) {
    const auto interval = eq.InitialInterval();
    Check(start.bracket && start.bracket->left == interval.left &&
              start.bracket->right == interval.right &&
              eq.Residual(interval.left) <= 0 &&
              eq.Residual(interval.right) >= 0 &&
              stats.first_derivative_evaluations == 0 &&
              stats.iteration_function_evaluations == 0,
          "Wrong interval or callbacks.");
  } else {
    Check(start.x == m && !start.bracket &&
              stats.first_derivative_evaluations ==
                  (method == KeplerMethod::kNewton ? stats.iterations : 0) &&
              stats.iteration_function_evaluations ==
                  (method == KeplerMethod::kFixedPoint ? stats.iterations : 0),
          "Wrong point guess or callbacks.");
  }
}

void CheckDifficultCases(KeplerMethod method) {
  // Independent roots: 78-digit decimal arithmetic, sine series and interval
  // halving on the exact binary64 input values.
  const rf::RootOptions tight{.x_tolerance = 1e-14, .f_tolerance = 1e-22};
  for (const auto [e, m, root] :
       {std::array{0.999999, 1e-8, 0.0034072645977199290},
        std::array{0.999999999999, 1e-18, 8.846362663028022e-7}}) {
    const auto r = KeplerSolver::Solve(e, m, method, tight);
    if (method == KeplerMethod::kFixedPoint) {
      Check(r.status == rf::SolverStatus::kMaxIterations && r.root &&
                r.statistics.iterations == tight.max_iterations,
            "Slow contraction should exhaust the iteration limit.");
    } else {
      Check(r.status == rf::SolverStatus::kConverged && r.root &&
                std::abs(*r.root - root) <= tight.x_tolerance &&
                r.absolute_residual.value() <= tight.f_tolerance,
            "Inaccurate near-parabolic result.");
    }
  }
}

void CheckInvalid() {
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  for (auto [e, m] :
       {std::array{-0.1, 1.0}, std::array{1.0, 1.0}, std::array{nan, 1.0},
        std::array{inf, 1.0}, std::array{0.5, -0.1},
        std::array{0.5, std::nextafter(kTwoPi, inf)}, std::array{0.5, nan},
        std::array{0.5, inf}}) {
    const auto r = KeplerSolver::Solve(e, m, KeplerMethod::kNewton);
    Check(!KeplerEquation::Create(e, m) &&
              r.status == rf::SolverStatus::kInvalidInput && !r.root &&
              r.statistics.function_evaluations == 0,
          "Accepted invalid orbit inputs.");
  }
  Check(KeplerSolver::Solve(0, 0, KeplerMethod::kNewton, {.x_tolerance = 0})
                .status == rf::SolverStatus::kInvalidInput,
        "Invalid options accepted for exact root.");
}
}  // namespace

int main() {
  try {
    CheckInvalid();
    for (auto method : {KeplerMethod::kBisection, KeplerMethod::kGoldenSection,
                        KeplerMethod::kFixedPoint, KeplerMethod::kNewton}) {
      for (double m : {0.0, std::numbers::pi, kTwoPi}) {
        const auto r = KeplerSolver::Solve(0.99, m, method);
        Check(r.status == rf::SolverStatus::kConverged && r.root == m &&
                  r.absolute_residual == 0,
              "Special angular case failed.");
      }
      CheckReference(method, 0, 0.123, 0.123);
      CheckReference(method, 0.75, 0.8928, 1.6409549213641931);
      CheckReference(method, 0.2, 5.5, 5.3378628457766433);
      CheckDifficultCases(method);
      const auto limited =
          KeplerSolver::Solve(0.75, 0.8928, method, {.max_iterations = 1});
      Check(limited.status == rf::SolverStatus::kMaxIterations &&
                limited.root && limited.statistics.iterations == 1,
            "Lost nonconvergence status.");
    }
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
