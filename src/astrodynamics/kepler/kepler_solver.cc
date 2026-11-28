#include "ballistic/astrodynamics/kepler/kepler_solver.h"

#include "ballistic/astrodynamics/kepler/kepler_equation.h"
#include "ballistic/numerics/root_finding/bracketing_solver.h"
#include "ballistic/numerics/root_finding/fixed_point_solver.h"
#include "ballistic/numerics/root_finding/newton_family_solver.h"

namespace ballistic::astrodynamics::kepler {
namespace rf = numerics::root_finding;

rf::RootResult KeplerSolver::Solve(double eccentricity, double mean_anomaly_rad,
                                   KeplerMethod method,
                                   const rf::RootOptions& options) {
  const auto equation = KeplerEquation::Create(eccentricity, mean_anomaly_rad);
  if (!equation) return {};
  rf::RootProblem problem;
  problem.function = [&](double x) { return equation->Residual(x); };
  const rf::PointGuess point{mean_anomaly_rad};
  switch (method) {
    case KeplerMethod::kBisection:
    case KeplerMethod::kGoldenSection: {
      const rf::BracketingSolver solver(
          method == KeplerMethod::kBisection
              ? rf::BracketingMethod::kBisection
              : rf::BracketingMethod::kGoldenSection);
      return solver.Solve(problem, equation->InitialInterval(), options);
    }
    case KeplerMethod::kFixedPoint:
      problem.iteration_function = [&](double x) {
        return equation->Iterate(x);
      };
      return rf::FixedPointSolver{}.Solve(problem, point, options);
    case KeplerMethod::kNewton:
      problem.first_derivative = [&](double x) {
        return equation->FirstDerivative(x);
      };
      return rf::NewtonFamilySolver{}.Solve(problem, point, options);
  }
  return {};
}
}  // namespace ballistic::astrodynamics::kepler
