#include <cmath>
#include <optional>

#include "ballistic/numerics/root_finding/fixed_point_solver.h"
#include "ballistic/numerics/root_finding/newton_family_solver.h"

namespace ballistic::numerics::root_finding {
namespace {

enum class PointMethod { kFixedPoint, kNewton };

RootResult SolveFromPoint(PointMethod method, const RootProblem& problem,
                          const RootInitialGuess& guess,
                          const RootOptions& options) {
  RootResult result;
  const auto* start = std::get_if<PointGuess>(&guess);
  const bool newton = method == PointMethod::kNewton;
  const auto& update_function =
      newton ? problem.first_derivative : problem.iteration_function;
  if (!start || !std::isfinite(start->x0) || !IsValidRootOptions(options) ||
      !problem.function || !update_function) {
    return result;
  }

  auto& stats = result.statistics;
  double x = start->x0;
  ++stats.function_evaluations;
  double value = problem.function(x);
  std::optional<double> step;
  while (true) {
    result.root = x;
    if (!std::isfinite(value)) {
      result.status = SolverStatus::kNumericalError;
      result.absolute_residual.reset();
      return result;
    }
    const double residual = std::abs(value);
    result.absolute_residual = residual;
    if (options.record_history) {
      result.history.push_back(
          {stats.iterations, x, residual, step, std::nullopt});
    }
    if (value == 0 || (step && *step <= options.x_tolerance &&
                       residual <= options.f_tolerance)) {
      result.status = SolverStatus::kConverged;
      return result;
    }
    if (step == 0.0) {
      result.status = SolverStatus::kStagnation;
      return result;
    }
    if (stats.iterations == options.max_iterations) {
      result.status = SolverStatus::kMaxIterations;
      return result;
    }

    double next;
    if (newton) {
      ++stats.first_derivative_evaluations;
      const double derivative = update_function(x);
      if (!std::isfinite(derivative)) {
        result.status = SolverStatus::kNumericalError;
        return result;
      }
      if (derivative == 0) {
        result.status = SolverStatus::kZeroDerivative;
        return result;
      }
      next = x - value / derivative;
    } else {
      ++stats.iteration_function_evaluations;
      next = update_function(x);
    }
    if (!std::isfinite(next)) {
      result.status = SolverStatus::kNumericalError;
      return result;
    }
    ++stats.iterations;
    // Two finite iterates can be farther apart than the largest double.
    // Such a step exceeds every valid tolerance; its magnitude is unavailable.
    const double distance = std::abs(next - x);
    step = std::isfinite(distance) ? std::optional<double>(distance)
                                   : std::nullopt;
    if (next != x) {
      ++stats.function_evaluations;
      value = problem.function(next);
    }
    x = next;
  }
}

}  // namespace

RootResult FixedPointSolver::Solve(const RootProblem& problem,
                                   const RootInitialGuess& guess,
                                   const RootOptions& options) const {
  return SolveFromPoint(PointMethod::kFixedPoint, problem, guess, options);
}

RootResult NewtonFamilySolver::Solve(const RootProblem& problem,
                                     const RootInitialGuess& guess,
                                     const RootOptions& options) const {
  if (method_ != NewtonMethod::kNewton) return {};
  return SolveFromPoint(PointMethod::kNewton, problem, guess, options);
}

}  // namespace ballistic::numerics::root_finding
