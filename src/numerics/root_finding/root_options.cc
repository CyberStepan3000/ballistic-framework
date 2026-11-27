#include "ballistic/numerics/root_finding/root_options.h"

#include <cmath>

namespace ballistic::numerics::root_finding {

bool IsValidRootOptions(const RootOptions& options) {
  return std::isfinite(options.x_tolerance) && options.x_tolerance > 0.0 &&
         std::isfinite(options.f_tolerance) && options.f_tolerance > 0.0 &&
         options.max_iterations > 0;
}

}  // namespace ballistic::numerics::root_finding
