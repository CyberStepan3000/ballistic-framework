#ifndef BALLISTIC_NUMERICS_ROOT_FINDING_BRACKETING_SOLVER_H_
#define BALLISTIC_NUMERICS_ROOT_FINDING_BRACKETING_SOLVER_H_

#include "ballistic/numerics/root_finding/root_solver.h"

namespace ballistic::numerics::root_finding {

enum class BracketingMethod { kBisection, kGoldenSection };

// Searches a finite ordered interval for a zero of a continuous function.
// Endpoints must have opposite signs or include an exact zero. A singleton
// interval is valid only at an exact zero. Only problem.function is called.
class BracketingSolver final : public RootSolver {
 public:
  explicit BracketingSolver(BracketingMethod method) : method_(method) {}
  RootResult Solve(const RootProblem& problem,
                   const RootInitialGuess& initial_guess,
                   const RootOptions& options) const override;
  std::string_view Name() const override;

 private:
  BracketingMethod method_;
};

}  // namespace ballistic::numerics::root_finding

#endif  // BALLISTIC_NUMERICS_ROOT_FINDING_BRACKETING_SOLVER_H_
