#include "ballistic/numerics/root_finding/bracketing_solver.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {

using namespace ballistic::numerics::root_finding;

void Check(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

RootResult Run(const RootSolver& solver, ScalarFunction function,
               IntervalGuess interval, RootOptions options = {}) {
  return solver.Solve(RootProblem{.function = function}, interval, options);
}

void CheckKnownRoot(const RootSolver& solver, BracketingMethod method,
                    IntervalGuess interval, double reference) {
  auto f = [](double x) { return x * x - 2; };
  std::vector<double> calls;
  auto counted = [&](double x) {
    calls.push_back(x);
    return f(x);
  };
  RootOptions options;
  const auto plain = Run(solver, counted, interval, options);
  const auto plain_calls = calls;
  calls.clear();
  options.record_history = true;
  const auto result = Run(solver, counted, interval, options);
  const auto& stats = result.statistics;
  Check(result.status == SolverStatus::kConverged && result.root &&
            std::abs(*result.root - reference) <= options.x_tolerance &&
            result.absolute_residual == std::abs(f(*result.root)) &&
            *result.absolute_residual <= options.f_tolerance,
        "Expected a certified approximation to the known root.");
  Check(plain.history.empty() && plain.status == result.status &&
            plain.root == result.root &&
            plain.absolute_residual == result.absolute_residual &&
            plain.statistics.iterations == stats.iterations &&
            plain.statistics.function_evaluations == plain_calls.size() &&
            plain_calls == calls && stats.function_evaluations == calls.size(),
        "Recording history changed the search or callback accounting.");
  Check(stats.first_derivative_evaluations == 0 &&
            stats.second_derivative_evaluations == 0 &&
            stats.iteration_function_evaluations == 0,
        "A bracketing method used an extra callback.");
  Check(result.history.size() == stats.iterations + 1 &&
            result.history.back().x == *result.root,
        "Missing initial or final history sample.");
  auto previous = interval;
  const double factor = method == BracketingMethod::kBisection
                            ? 0.5
                            : 1.0 / (std::numbers::phi * std::numbers::phi);
  for (std::size_t i = 0; i < result.history.size(); ++i) {
    const auto& sample = result.history[i];
    auto bracket = sample.bracket.value();
    Check(
        sample.iteration == i &&
            sample.absolute_residual == std::abs(f(sample.x)) &&
            sample.x == std::midpoint(bracket.left, bracket.right) &&
            bracket.left >= previous.left && bracket.right <= previous.right &&
            std::signbit(f(bracket.left)) != std::signbit(f(bracket.right)),
        "History violates the sign, nesting, midpoint or residual invariant.");
    const double width = bracket.right - bracket.left;
    if (i == 0) {
      Check(bracket.left == interval.left && bracket.right == interval.right,
            "Wrong initial bracket.");
    } else {
      // Endpoints in this test have magnitude <= 2.
      Check(width < previous.right - previous.left &&
                width <= factor * (previous.right - previous.left) +
                             4 * std::numeric_limits<double>::epsilon(),
            "Incorrect bracket contraction.");
    }
    previous = bracket;
  }
  Check((previous.right - previous.left) / 2 <= options.x_tolerance,
        "Final bracket did not meet the width criterion.");
  std::cout << solver.Name() << " [" << interval.left << ", " << interval.right
            << "]: iterations=" << stats.iterations
            << ", function evaluations=" << stats.function_evaluations << '\n';
}

void CheckInputs(const RootSolver& solver) {
  std::size_t calls = 0;
  RootProblem problem{.function = [&](double x) {
    ++calls;
    return x;
  }};
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const IntervalGuess valid{-1, 1};
  for (auto guess :
       {RootInitialGuess{PointGuess{0}}, RootInitialGuess{TwoPointGuess{-1, 1}},
        RootInitialGuess{IntervalGuess{nan, 1}},
        RootInitialGuess{IntervalGuess{-1, inf}}}) {
    Check(
        solver.Solve(problem, guess, {}).status == SolverStatus::kInvalidInput,
        "Expected invalid initial guess.");
  }
  Check(solver.Solve({}, valid, {}).status == SolverStatus::kInvalidInput &&
            solver.Solve(problem, valid, {.f_tolerance = nan}).status ==
                SolverStatus::kInvalidInput &&
            solver.Solve(problem, valid, {.x_tolerance = 0}).status ==
                SolverStatus::kInvalidInput &&
            solver.Solve(problem, valid, {.max_iterations = 0}).status ==
                SolverStatus::kInvalidInput,
        "Accepted invalid problem/options.");
  const auto reversed = solver.Solve(problem, IntervalGuess{1, -1}, {});
  Check(reversed.status == SolverStatus::kInvalidBracket && !reversed.root &&
            calls == 0,
        "Invalid inputs should fail before evaluating f.");
  const auto same_sign = solver.Solve(problem, IntervalGuess{1, 2}, {});
  Check(same_sign.status == SolverStatus::kInvalidBracket &&
            same_sign.statistics.function_evaluations == 2 &&
            same_sign.statistics.iterations == 0 && calls == 2,
        "Expected invalid bracket for same-sign endpoints.");
}

void CheckEndpoints(const RootSolver& solver) {
  RootOptions options{.record_history = true};
  for (double root : {-1.0, 1.0, 0.0}) {
    const auto r =
        Run(solver, [root](double x) { return x - root; }, {-1, 1}, options);
    const std::size_t expected = root == -1 ? 1 : (root == 1 ? 2 : 3);
    Check(r.status == SolverStatus::kConverged && r.root == root &&
              r.absolute_residual == 0 && r.statistics.iterations == 0 &&
              r.statistics.function_evaluations == expected &&
              r.history.size() == 1 && r.history.front().iteration == 0 &&
              r.history.front().x == root,
          "Incorrect exact initial root.");
  }
  for (double residual : {0.0, 1e-20}) {
    const auto r =
        Run(solver, [residual](double) { return residual; }, {1, 1}, options);
    const auto expected = residual == 0 ? SolverStatus::kConverged
                                        : SolverStatus::kInvalidBracket;
    Check(r.status == expected && r.statistics.function_evaluations == 1 &&
              r.statistics.iterations == 0,
          "Incorrect singleton bracket.");
  }
}

void CheckStopping(const RootSolver& solver) {
  RootOptions options{.max_iterations = 1, .record_history = true};
  for (double scale : {1e-20, 1e10}) {
    options.x_tolerance = scale < 1 ? 1e-10 : 2;
    const auto r = Run(
        solver, [scale](double x) { return scale * (x - 0.1); }, {0, 1},
        options);
    Check(r.status == SolverStatus::kMaxIterations && r.root &&
              r.absolute_residual == std::abs(scale * (*r.root - 0.1)) &&
              r.statistics.iterations == 1 && r.history.size() == 2,
          "One tolerance alone must not produce convergence.");
  }
  const double next = std::nextafter(1.0, 2.0);
  auto adjacent = [next](double x) { return (x - 1) - (next - 1) / 2; };
  const auto stuck = Run(solver, adjacent, {1, next},
                         {.x_tolerance = 1e-30, .f_tolerance = 1e-30});
  Check(stuck.status == SolverStatus::kStagnation && stuck.root &&
            stuck.statistics.iterations == 0 &&
            stuck.statistics.function_evaluations == 2,
        "Adjacent floating-point endpoints should stagnate.");

  const double max = std::numeric_limits<double>::max();
  const auto wide =
      Run(solver, [max](double x) { return x / max - 0.25; }, {-max, max},
          {.x_tolerance = max / 2, .f_tolerance = 1});
  Check(wide.status == SolverStatus::kConverged &&
            wide.statistics.iterations == 1,
        "Overflow in the initial width or interpolation.");
  const double tiny = std::numeric_limits<double>::denorm_min();
  const auto near_boundary =
      Run(solver, [](double x) { return x - 0.25; }, {-tiny, 1},
          {.x_tolerance = 0.5, .f_tolerance = 1});
  Check(near_boundary.status == SolverStatus::kConverged &&
            near_boundary.statistics.iterations == 1,
        "Rounding the width hid an endpoint beyond the tolerance.");
  const auto subnormal =
      Run(solver, [tiny](double x) { return x / tiny - 0.25; }, {0, 3 * tiny},
          {.x_tolerance = tiny, .f_tolerance = 1});
  Check(subnormal.status == SolverStatus::kConverged &&
            subnormal.statistics.iterations == 1,
        "Rounded subnormal width.");
}

void CheckNumericalErrors(const RootSolver& solver) {
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  for (double bad : {inf, nan}) {
    for (double location : {0.0, 1.0, 0.5}) {
      const auto r =
          Run(solver, [=](double x) { return x == location ? bad : x - 0.3; },
              {0, 1});
      const std::size_t calls = location == 0 ? 1 : (location == 1 ? 2 : 3);
      Check(r.status == SolverStatus::kNumericalError && r.root == location &&
                !r.absolute_residual &&
                r.statistics.function_evaluations == calls,
            "Nonfinite function value or failed call not accounted for.");
    }
  }
}

void CheckGoldenCuts() {
  const BracketingSolver solver(BracketingMethod::kGoldenSection);
  const double x2 = 1 / std::numbers::phi;
  const double x1 = 1 - x2;
  for (double root : {x1, x2}) {
    const auto r = Run(solver, [root](double x) { return x - root; }, {0, 1},
                       {.record_history = true});
    Check(r.status == SolverStatus::kConverged && r.root == root &&
              r.statistics.iterations == 1 && r.history.size() == 2 &&
              r.statistics.function_evaluations == (root == x1 ? 4u : 5u),
          "Exact golden cut was lost or evaluated twice.");
    const auto failed = Run(
        solver,
        [root](double x) {
          return x == root ? std::numeric_limits<double>::infinity() : x - 0.2;
        },
        {0, 1});
    Check(failed.status == SolverStatus::kNumericalError &&
              failed.root == root && !failed.absolute_residual &&
              failed.statistics.iterations == 0,
          "Nonfinite golden cut was accepted.");
  }
  const auto r =
      Run(solver, [](double x) { return (x - 0.2) * (x - 0.55) * (x - 0.8); },
          {0, 1}, {.max_iterations = 1, .record_history = true});
  const auto bracket = r.history.back().bracket.value();
  Check(r.status == SolverStatus::kMaxIterations && bracket.left == 0 &&
            bracket.right == x1,
        "Expected leftmost sign change.");
}

}  // namespace

int main() {
  try {
    for (auto method :
         {BracketingMethod::kBisection, BracketingMethod::kGoldenSection}) {
      const BracketingSolver solver(method);
      CheckKnownRoot(solver, method, {1, 2}, std::sqrt(2.0));
      CheckKnownRoot(solver, method, {-2, -1}, -std::sqrt(2.0));
      CheckInputs(solver);
      CheckEndpoints(solver);
      CheckStopping(solver);
      CheckNumericalErrors(solver);
    }
    CheckGoldenCuts();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
