#ifndef BALLISTIC_ASTRODYNAMICS_KEPLER_KEPLER_SOLVER_H_
#define BALLISTIC_ASTRODYNAMICS_KEPLER_KEPLER_SOLVER_H_

#include "ballistic/numerics/root_finding/root_solver.h"

namespace ballistic::astrodynamics::kepler {

enum class KeplerMethod { kBisection, kGoldenSection, kFixedPoint, kNewton };

class KeplerSolver {
 public:
  // Solves M = E - e*sin(E). The returned root, residual and tolerances are
  // in radians. Inspect status before treating a trial point as a solution.
  static numerics::root_finding::RootResult Solve(
      double eccentricity, double mean_anomaly_rad, KeplerMethod method,
      const numerics::root_finding::RootOptions& options = {});
};

}  // namespace ballistic::astrodynamics::kepler

#endif  // BALLISTIC_ASTRODYNAMICS_KEPLER_KEPLER_SOLVER_H_
