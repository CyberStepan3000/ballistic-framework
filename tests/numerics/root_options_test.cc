#include "ballistic/numerics/root_finding/root_options.h"

#include <iostream>
#include <limits>

namespace {

using ballistic::numerics::root_finding::IsValidRootOptions;
using ballistic::numerics::root_finding::RootOptions;

bool CheckDefaults() {
  const RootOptions options;
  if (options.x_tolerance != 1e-10 || options.f_tolerance != 1e-10 ||
      options.max_iterations != 1000 || options.record_history ||
      !IsValidRootOptions(options)) {
    std::cerr << "Default root options must match the public contract.\n";
    return false;
  }
  return true;
}

bool CheckIterationLimitAndHistory() {
  RootOptions options;
  options.max_iterations = 1;
  options.record_history = true;
  options.x_tolerance = std::numeric_limits<double>::min();
  options.f_tolerance = std::numeric_limits<double>::max();
  if (!IsValidRootOptions(options)) {
    std::cerr << "Expected valid custom tolerances, limit and history.\n";
    return false;
  }
  options.max_iterations = 0;
  if (IsValidRootOptions(options)) {
    std::cerr << "Accepted a zero iteration limit.\n";
    return false;
  }
  return true;
}

bool CheckInvalidTolerances() {
  const double infinity = std::numeric_limits<double>::infinity();
  const double invalid_values[] = {0.0, -1.0, infinity, -infinity,
                                   std::numeric_limits<double>::quiet_NaN()};
  for (double value : invalid_values) {
    if (IsValidRootOptions(RootOptions{.x_tolerance = value})) {
      std::cerr << "Accepted invalid x_tolerance: " << value << '\n';
      return false;
    }
    if (IsValidRootOptions(RootOptions{.f_tolerance = value})) {
      std::cerr << "Accepted invalid f_tolerance: " << value << '\n';
      return false;
    }
  }
  return true;
}

}  // namespace

int main() {
  return CheckDefaults() && CheckIterationLimitAndHistory() &&
                 CheckInvalidTolerances()
             ? 0
             : 1;
}
