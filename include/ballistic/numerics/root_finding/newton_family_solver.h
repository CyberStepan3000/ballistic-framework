#ifndef BALLISTIC_NUMERICS_ROOT_FINDING_NEWTON_FAMILY_SOLVER_H_
#define BALLISTIC_NUMERICS_ROOT_FINDING_NEWTON_FAMILY_SOLVER_H_

#include "ballistic/numerics/root_finding/root_solver.h"

namespace ballistic::numerics::root_finding {

enum class NewtonMethod { kNewton };

// Uses function and first_derivative with a PointGuess. Classical Newton
// takes a full step and requires a nonzero derivative at each update.
class NewtonFamilySolver final : public RootSolver {
 public:
  explicit NewtonFamilySolver(NewtonMethod method = NewtonMethod::kNewton)
      : method_(method) {}
  RootResult Solve(const RootProblem& problem, const RootInitialGuess& guess,
                   const RootOptions& options) const override;
  std::string_view Name() const override { return "Newton"; }

 private:
  NewtonMethod method_;
};

}  // namespace ballistic::numerics::root_finding

#endif  // BALLISTIC_NUMERICS_ROOT_FINDING_NEWTON_FAMILY_SOLVER_H_
