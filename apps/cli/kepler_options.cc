#include "kepler_options.h"

#include <stdexcept>
#include <string>

namespace ballistic::cli {

astrodynamics::kepler::KeplerMethod ParseKeplerMethod(std::string_view name) {
  using astrodynamics::kepler::KeplerMethod;
  if (name == "bisection") return KeplerMethod::kBisection;
  if (name == "golden-section") return KeplerMethod::kGoldenSection;
  if (name == "fixed-point") return KeplerMethod::kFixedPoint;
  if (name == "newton") return KeplerMethod::kNewton;
  throw std::invalid_argument("Unknown method: " + std::string(name));
}

std::string_view KeplerStatusName(numerics::root_finding::SolverStatus status) {
  using enum numerics::root_finding::SolverStatus;
  switch (status) {
    case kConverged:
      return "converged";
    case kMaxIterations:
      return "max_iterations";
    case kInvalidInput:
      return "invalid_input";
    case kInvalidBracket:
      return "invalid_bracket";
    case kZeroDerivative:
      return "zero_derivative";
    case kNumericalError:
      return "numerical_error";
    case kStagnation:
      return "stagnation";
  }
  return "unknown";
}

}  // namespace ballistic::cli
