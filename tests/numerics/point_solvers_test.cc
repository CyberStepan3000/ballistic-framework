#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "ballistic/numerics/root_finding/fixed_point_solver.h"
#include "ballistic/numerics/root_finding/newton_family_solver.h"

namespace {
using namespace ballistic::numerics::root_finding;

void Check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

void CheckConvergence(const RootSolver& solver, bool newton) {
  std::vector<std::pair<char, double>> calls;
  auto f = [](double x) { return x * x - 2; };
  RootProblem problem;
  problem.function = [&](double x) {
    calls.emplace_back('f', x);
    return f(x);
  };
  problem.first_derivative = [&](double x) {
    calls.emplace_back('d', x);
    return 2 * x;
  };
  problem.iteration_function = [&](double x) {
    calls.emplace_back('p', x);
    return (x + 2) / (x + 1);
  };
  auto plain = solver.Solve(problem, PointGuess{1}, {});
  auto plain_calls = std::exchange(calls, {});
  RootOptions options{.record_history = true};
  auto r = solver.Solve(problem, PointGuess{1}, options);
  const auto& s = r.statistics;
  Check(r.status == SolverStatus::kConverged && r.root &&
            std::abs(*r.root - std::sqrt(2.0)) < options.x_tolerance &&
            r.absolute_residual == std::abs(f(*r.root)) &&
            *r.absolute_residual <= options.f_tolerance,
        "Incorrect root or residual.");
  Check(plain.history.empty() && plain.status == r.status &&
            plain.root == r.root &&
            plain.absolute_residual == r.absolute_residual &&
            calls == plain_calls &&
            plain.statistics.iterations == s.iterations &&
            plain.statistics.function_evaluations == s.function_evaluations &&
            plain.statistics.first_derivative_evaluations ==
                s.first_derivative_evaluations &&
            plain.statistics.iteration_function_evaluations ==
                s.iteration_function_evaluations,
        "History changed the result or callback sequence.");
  Check(s.iterations > 0 && s.function_evaluations == s.iterations + 1 &&
            s.first_derivative_evaluations == (newton ? s.iterations : 0) &&
            s.iteration_function_evaluations == (newton ? 0 : s.iterations) &&
            s.second_derivative_evaluations == 0 &&
            calls.size() == 2 * s.iterations + 1 &&
            r.history.size() == s.iterations + 1,
        "Incorrect evaluation counts.");
  for (std::size_t i = 0; i < r.history.size(); ++i) {
    const auto& sample = r.history[i];
    Check(sample.iteration == i && !sample.bracket &&
              sample.absolute_residual == std::abs(f(sample.x)) &&
              calls[2 * i] == std::pair{'f', sample.x},
          "Invalid recorded sample.");
    if (i == 0) {
      Check(!sample.step && sample.x == 1, "Invalid initial sample.");
    } else {
      const double previous = r.history[i - 1].x;
      Check(sample.step == std::abs(sample.x - previous) &&
                calls[2 * i - 1] == std::pair{newton ? 'd' : 'p', previous},
            "Incorrect step or auxiliary callback.");
    }
  }
  Check(r.history.back().step.value() <= options.x_tolerance,
        "Large final step.");
  std::cout << solver.Name() << ": iterations=" << s.iterations
            << ", f=" << s.function_evaluations
            << ", f'=" << s.first_derivative_evaluations
            << ", phi=" << s.iteration_function_evaluations << '\n';
}

void CheckInputs(const RootSolver& solver, bool newton) {
  std::size_t calls = 0;
  auto count = [&](double x) {
    ++calls;
    return x;
  };
  RootProblem problem{count, count, count, count};
  const double nan = std::numeric_limits<double>::quiet_NaN();
  for (auto guess : {RootInitialGuess{IntervalGuess{0, 1}},
                     RootInitialGuess{TwoPointGuess{0, 1}},
                     RootInitialGuess{PointGuess{nan}}}) {
    Check(
        solver.Solve(problem, guess, {}).status == SolverStatus::kInvalidInput,
        "Accepted invalid start.");
  }
  Check(solver.Solve(problem, PointGuess{0}, {.x_tolerance = 0}).status ==
            SolverStatus::kInvalidInput,
        "Accepted invalid options.");
  auto missing = problem;
  missing.function = {};
  Check(solver.Solve(missing, PointGuess{0}, {}).status ==
            SolverStatus::kInvalidInput,
        "Missing original function.");
  if (newton)
    problem.first_derivative = {};
  else
    problem.iteration_function = {};
  Check(solver.Solve(problem, PointGuess{0}, {}).status ==
                SolverStatus::kInvalidInput &&
            calls == 0,
        "Validation must precede all callbacks.");
}

void CheckStopping(const RootSolver& solver, bool newton) {
  RootProblem problem;
  problem.function = [](double x) { return x; };
  problem.first_derivative = [](double) { return 1.0; };
  problem.iteration_function = [](double) { return 0.0; };
  auto r = solver.Solve(problem, PointGuess{0}, {.record_history = true});
  Check(r.status == SolverStatus::kConverged && r.root == 0 &&
            r.absolute_residual == 0 && r.statistics.iterations == 0 &&
            r.statistics.function_evaluations == 1 &&
            r.statistics.first_derivative_evaluations == 0 &&
            r.statistics.iteration_function_evaluations == 0 &&
            r.history.size() == 1,
        "Exact initial root should finish immediately.");
  r = solver.Solve(problem, PointGuess{1}, {.max_iterations = 1});
  Check(r.status == SolverStatus::kConverged && r.statistics.iterations == 1 &&
            r.absolute_residual == 0,
        "Exact root on last update.");

  // A two-cycle with small residuals but large steps (Newton on a cubic).
  problem.function = [](double x) { return 1e-12 * (x * x * x - 2 * x + 2); };
  problem.first_derivative = [](double x) { return 1e-12 * (3 * x * x - 2); };
  problem.iteration_function = [](double x) { return 1 - x; };
  r = solver.Solve(problem, PointGuess{0}, {.max_iterations = 3});
  Check(r.status == SolverStatus::kMaxIterations && r.root == 1 &&
            r.statistics.iterations == 3 && r.absolute_residual == 1e-12,
        "Small residual alone or cycle incorrectly reported convergence.");
  // Rounding a small Newton correction (or an identity map) gives a zero step.
  problem.function = [](double x) { return 1 + (x - 1) * 1e30; };
  problem.first_derivative = [](double) { return 1e30; };
  problem.iteration_function = [](double x) { return x; };
  r = solver.Solve(problem, PointGuess{1}, {.record_history = true});
  Check(r.status == SolverStatus::kStagnation && r.root == 1 &&
            r.absolute_residual == 1 && r.statistics.iterations == 1 &&
            r.statistics.function_evaluations == 1 &&
            r.history.back().step == 0 &&
            (newton ? r.statistics.first_derivative_evaluations
                    : r.statistics.iteration_function_evaluations) == 1,
        "Unchanged point with large residual should stagnate.");
}

void CheckFailures(const RootSolver& solver, bool newton) {
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  for (double bad : {inf, nan}) {
    RootProblem p;
    p.function = [bad](double x) { return x == 0 ? 1.0 : bad; };
    p.first_derivative = [](double) { return -1.0; };
    p.iteration_function = [](double) { return 1.0; };
    for (double start : {0.0, 1.0}) {
      const auto r = solver.Solve(p, PointGuess{start}, {});
      Check(r.status == SolverStatus::kNumericalError && r.root == 1 &&
                !r.absolute_residual &&
                r.statistics.function_evaluations == (start == 0 ? 2u : 1u) &&
                r.statistics.iterations == (start == 0 ? 1u : 0u),
            "Invalid residual handling.");
    }
    p.first_derivative = p.iteration_function = [bad](double) { return bad; };
    const auto r = solver.Solve(p, PointGuess{0}, {});
    Check(r.status == SolverStatus::kNumericalError && r.root == 0 &&
              r.absolute_residual == 1 && r.statistics.iterations == 0 &&
              r.statistics.function_evaluations == 1 &&
              (newton ? r.statistics.first_derivative_evaluations
                      : r.statistics.iteration_function_evaluations) == 1,
          "Failed update accounting.");
  }
}

void CheckExtremeSteps() {
  const double max = std::numeric_limits<double>::max();
  RootProblem p;
  p.function = [](double) { return 1.0; };
  p.first_derivative = [](double) { return -0.0; };
  NewtonFamilySolver solver;
  auto r = solver.Solve(p, PointGuess{0}, {});
  Check(r.status == SolverStatus::kZeroDerivative && r.root == 0 &&
            r.statistics.first_derivative_evaluations == 1 &&
            r.statistics.iterations == 0,
        "Zero derivative.");
  p.first_derivative = [](double) {
    return std::numeric_limits<double>::denorm_min();
  };
  r = solver.Solve(p, PointGuess{0}, {});
  Check(r.status == SolverStatus::kNumericalError && r.root == 0,
        "Overflow in Newton quotient.");
  p.function = [](double x) { return 1e-280 * (x - 1); };
  p.first_derivative = [](double) { return 1e-280; };
  r = solver.Solve(p, PointGuess{0}, {});
  Check(r.status == SolverStatus::kConverged && r.root == 1,
        "Rejected small valid derivative.");
  p.function = [](double) { return 1.0; };
  p.iteration_function = [max](double) { return max; };
  r = FixedPointSolver{}.Solve(p, PointGuess{-max},
                               {.x_tolerance = max,
                                .f_tolerance = 1,
                                .max_iterations = 1,
                                .record_history = true});
  Check(r.status == SolverStatus::kMaxIterations && r.root == max &&
            !r.history.back().step,
        "Unrepresentable distance passed the step test.");
}
}  // namespace

int main() {
  try {
    const FixedPointSolver fixed;
    const NewtonFamilySolver newton;
    const RootSolver* solvers[] = {&fixed, &newton};
    for (const RootSolver* solver : solvers) {
      CheckConvergence(*solver, solver == &newton);
      CheckInputs(*solver, solver == &newton);
      CheckStopping(*solver, solver == &newton);
      CheckFailures(*solver, solver == &newton);
    }
    CheckExtremeSteps();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
