#ifndef BALLISTIC_NUMERICS_ROOT_FINDING_ROOT_SOLVER_H_
#define BALLISTIC_NUMERICS_ROOT_FINDING_ROOT_SOLVER_H_

#include <cstddef>
#include <functional>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "ballistic/numerics/root_finding/root_options.h"

namespace ballistic::numerics::root_finding {

using ScalarFunction = std::function<double(double)>;

// Callbacks must be deterministic on the search domain. The residual always
// comes from function. Each solver documents which extra callbacks it uses.
struct RootProblem {
  ScalarFunction function;
  ScalarFunction first_derivative;
  ScalarFunction second_derivative;
  ScalarFunction iteration_function;
};

struct IntervalGuess {
  double left;
  double right;
};
struct PointGuess {
  double x0;
};
struct TwoPointGuess {
  double x0;
  double x1;
};
using RootInitialGuess = std::variant<IntervalGuess, PointGuess, TwoPointGuess>;

enum class SolverStatus {
  kConverged,
  kMaxIterations,
  kInvalidInput,
  kInvalidBracket,
  kZeroDerivative,
  kNumericalError,
  kStagnation
};

// Counts actual callback invocations, including initial and failing calls.
struct SolverStatistics {
  std::size_t iterations = 0;
  std::size_t function_evaluations = 0;
  std::size_t first_derivative_evaluations = 0;
  std::size_t second_derivative_evaluations = 0;
  std::size_t iteration_function_evaluations = 0;
};

// The initial sample has index 0. Step is the absolute change when available.
struct RootIteration {
  std::size_t iteration;
  double x;
  double absolute_residual;
  std::optional<double> step;
  std::optional<IntervalGuess> bracket;
};

struct RootResult {
  SolverStatus status = SolverStatus::kInvalidInput;
  // A finite trial point can also be returned on failure. Check status first.
  std::optional<double> root;
  std::optional<double> absolute_residual;
  SolverStatistics statistics;
  // Empty unless recording was requested and a sample is available.
  std::vector<RootIteration> history;
};

class RootSolver {
 public:
  virtual ~RootSolver() = default;
  virtual RootResult Solve(const RootProblem& problem,
                           const RootInitialGuess& initial_guess,
                           const RootOptions& options) const = 0;
  virtual std::string_view Name() const = 0;
};

}  // namespace ballistic::numerics::root_finding

#endif  // BALLISTIC_NUMERICS_ROOT_FINDING_ROOT_SOLVER_H_
