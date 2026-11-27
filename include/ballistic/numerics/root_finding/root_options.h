#ifndef BALLISTIC_NUMERICS_ROOT_FINDING_ROOT_OPTIONS_H_
#define BALLISTIC_NUMERICS_ROOT_FINDING_ROOT_OPTIONS_H_

#include <cstddef>

namespace ballistic::numerics::root_finding {

// Shared settings for scalar root-finding methods.
struct RootOptions {
  // Absolute tolerance on the step or the bracket half-width.
  double x_tolerance = 1e-10;
  // Absolute tolerance on the residual |f(x)|.
  double f_tolerance = 1e-10;
  // Maximum number of updates after the initial evaluation.
  std::size_t max_iterations = 1000;
  // Request iteration samples in the result.
  bool record_history = false;
};

// Returns true if both tolerances are finite and strictly positive and the
// iteration limit is positive. Either history setting is valid.
bool IsValidRootOptions(const RootOptions& options);

}  // namespace ballistic::numerics::root_finding

#endif  // BALLISTIC_NUMERICS_ROOT_FINDING_ROOT_OPTIONS_H_
