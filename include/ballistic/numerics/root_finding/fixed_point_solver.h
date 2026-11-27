#ifndef BALLISTIC_NUMERICS_ROOT_FINDING_FIXED_POINT_SOLVER_H_
#define BALLISTIC_NUMERICS_ROOT_FINDING_FIXED_POINT_SOLVER_H_

#include "ballistic/numerics/root_finding/root_solver.h"

namespace ballistic::numerics::root_finding {

// Iterates x = iteration_function(x) from a PointGuess. Its fixed points
// should solve function(x) = 0. Both callbacks are required.
class FixedPointSolver final : public RootSolver {
 public:
  RootResult Solve(const RootProblem& problem, const RootInitialGuess& guess,
                   const RootOptions& options) const override;
  std::string_view Name() const override { return "Fixed point"; }
};

}  // namespace ballistic::numerics::root_finding

#endif  // BALLISTIC_NUMERICS_ROOT_FINDING_FIXED_POINT_SOLVER_H_
