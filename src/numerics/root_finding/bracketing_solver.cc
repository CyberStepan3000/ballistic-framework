#include "ballistic/numerics/root_finding/bracketing_solver.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <numbers>
#include <numeric>

namespace ballistic::numerics::root_finding {
namespace {

struct Sample {
  double x;
  double value;
};

bool Evaluate(const ScalarFunction& function, double x, Sample& sample,
              RootResult& result) {
  ++result.statistics.function_evaluations;
  sample = {x, function(x)};
  if (std::isfinite(sample.value)) return true;
  result.status = SolverStatus::kNumericalError;
  result.root = x;
  result.absolute_residual.reset();
  return false;
}

void Record(Sample sample, IntervalGuess bracket, bool record_history,
            RootResult& result) {
  result.root = sample.x;
  result.absolute_residual = std::abs(sample.value);
  if (record_history) {
    result.history.push_back({result.statistics.iterations, sample.x,
                              *result.absolute_residual, std::nullopt,
                              bracket});
  }
}

bool OppositeSigns(Sample first, Sample second) {
  return std::signbit(first.value) != std::signbit(second.value);
}

bool WithinXTolerance(double left, double right, double tolerance) {
  // Compare b-a <= 2*t without rounding a tiny endpoint out of the width.
  // For nonnegative u,v, compare u+v to a limit by subtracting the larger
  // addend from the limit. Near equality that subtraction is exact (Sterbenz).
  const double large = std::max(std::abs(left), std::abs(right));
  const double small = std::min(std::abs(left), std::abs(right));
  constexpr double kHalfMax = std::numeric_limits<double>::max() / 2;
  if (left >= 0 || right <= 0) {
    if (tolerance > kHalfMax) return true;
    const double diameter = 2 * tolerance;
    // large <= small + diameter
    return large - std::max(small, diameter) <= std::min(small, diameter);
  }
  // large + small <= 2*tolerance
  if (tolerance <= kHalfMax) return small <= 2 * tolerance - large;
  if (large <= tolerance) return true;
  const double excess = large - tolerance;
  return std::min(small, excess) <= tolerance - std::max(small, excess);
}

bool SampleAt(double x, Sample left, Sample right, Sample previous,
              const ScalarFunction& function, Sample& sample,
              RootResult& result) {
  for (Sample known : {left, right, previous}) {
    if (x == known.x) {
      sample = known;
      return true;
    }
  }
  return Evaluate(function, x, sample, result);
}

// Evaluate both cuts so an exact zero takes priority over a sign change.
// A singleton output represents an exact zero found at a cut.
bool NarrowByGoldenSection(Sample& left, Sample& right, Sample middle,
                           const ScalarFunction& function, RootResult& result) {
  constexpr double kFraction = 1.0 / std::numbers::phi;
  const double x1 = std::lerp(left.x, right.x, 1.0 - kFraction);
  const double x2 = std::lerp(left.x, right.x, kFraction);
  Sample first;
  if (!SampleAt(x1, left, right, middle, function, first, result)) return false;
  if (first.value == 0) {
    left = right = first;
    return true;
  }
  Sample second = first;
  if (x2 != x1 &&
      !SampleAt(x2, left, right, middle, function, second, result)) {
    return false;
  }
  if (second.value == 0) {
    left = right = second;
  } else if (OppositeSigns(left, first)) {
    right = first;
  } else if (OppositeSigns(first, second)) {
    left = first;
    right = second;
  } else {
    left = second;
  }
  return true;
}

}  // namespace

std::string_view BracketingSolver::Name() const {
  switch (method_) {
    case BracketingMethod::kBisection:
      return "Bisection";
    case BracketingMethod::kGoldenSection:
      return "Golden-section bracketing";
  }
  return "Unknown bracketing method";
}

RootResult BracketingSolver::Solve(const RootProblem& problem,
                                   const RootInitialGuess& initial_guess,
                                   const RootOptions& options) const {
  RootResult result;
  const auto* interval = std::get_if<IntervalGuess>(&initial_guess);
  if (!interval || !problem.function || !IsValidRootOptions(options) ||
      !std::isfinite(interval->left) || !std::isfinite(interval->right) ||
      (method_ != BracketingMethod::kBisection &&
       method_ != BracketingMethod::kGoldenSection)) {
    return result;
  }
  result.status = SolverStatus::kInvalidBracket;
  if (interval->left > interval->right) return result;

  Sample left, right;
  if (!Evaluate(problem.function, interval->left, left, result)) return result;
  if (left.value == 0 || left.x == interval->right) {
    Record(left, *interval, options.record_history, result);
    if (left.value == 0) result.status = SolverStatus::kConverged;
    return result;
  }
  if (!Evaluate(problem.function, interval->right, right, result)) {
    return result;
  }
  if (right.value == 0 || !OppositeSigns(left, right)) {
    Record(right, *interval, options.record_history, result);
    if (right.value == 0) result.status = SolverStatus::kConverged;
    return result;
  }

  Sample previous = left;
  while (true) {
    Sample middle;
    if (!SampleAt(std::midpoint(left.x, right.x), left, right, previous,
                  problem.function, middle, result)) {
      return result;
    }
    Record(middle, {left.x, right.x}, options.record_history, result);
    if (middle.value == 0 ||
        (*result.absolute_residual <= options.f_tolerance &&
         WithinXTolerance(left.x, right.x, options.x_tolerance))) {
      result.status = SolverStatus::kConverged;
      return result;
    }
    if (result.statistics.iterations == options.max_iterations) {
      result.status = SolverStatus::kMaxIterations;
      return result;
    }
    if (middle.x == left.x || middle.x == right.x) {
      result.status = SolverStatus::kStagnation;
      return result;
    }

    Sample next_left = left;
    Sample next_right = right;
    if (method_ == BracketingMethod::kBisection) {
      if (OppositeSigns(left, middle)) {
        next_right = middle;
      } else {
        next_left = middle;
      }
    } else if (!NarrowByGoldenSection(next_left, next_right, middle,
                                      problem.function, result)) {
      return result;
    }
    if (next_left.x == left.x && next_right.x == right.x) {
      result.status = SolverStatus::kStagnation;
      return result;
    }
    ++result.statistics.iterations;
    previous = middle;
    left = next_left;
    right = next_right;
  }
}

}  // namespace ballistic::numerics::root_finding
