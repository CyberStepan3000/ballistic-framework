#include "ballistic/astrodynamics/kepler/kepler_equation.h"

#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

namespace ballistic::astrodynamics::kepler {
namespace {
constexpr double kTwoPi = 2 * std::numbers::pi;

// With the larger addend first, b - (sum - a) recovers the rounding error.
double OutwardSum(double a, double b, bool lower) {
  if (std::abs(a) < std::abs(b)) std::swap(a, b);
  const double sum = a + b;
  const double error = b - (sum - a);
  if (lower ? error < 0 : error > 0) {
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    return std::nextafter(sum, lower ? -kInfinity : kInfinity);
  }
  return sum;
}

// Use the exact angular origin for an input of half a turn or a full turn.
double SineAt(double angle, double mean) {
  if (mean == kTwoPi) return std::sin(angle - kTwoPi);
  if (mean == std::numbers::pi) return -std::sin(angle - std::numbers::pi);
  return std::sin(angle);
}
}  // namespace

std::optional<KeplerEquation> KeplerEquation::Create(double e, double m) {
  if (!std::isfinite(e) || !std::isfinite(m) || e < 0 || e >= 1 || m < 0 ||
      m > kTwoPi) {
    return std::nullopt;
  }
  return KeplerEquation(e, m);
}

double KeplerEquation::Residual(double angle) const {
  const double m = mean_anomaly_rad_;
  const double e = eccentricity_;
  const double x = m == kTwoPi ? angle - kTwoPi : angle;
  if (e > 0.5 && std::abs(x) < 0.1 && m != std::numbers::pi) {
    // E - sin(E) through degree 11; omitted term <= |E|^13 / 13!.
    const double z = x * x;
    const double series =
        1.0 / 6 -
        z * (1.0 / 120 - z * (1.0 / 5040 - z * (1.0 / 362880 - z / 39916800)));
    const double local_mean = m == kTwoPi ? 0 : m;
    return std::fma(e, x * z * series, std::fma(1 - e, x, -local_mean));
  }
  return std::fma(-e, SineAt(angle, m), angle - m);
}

double KeplerEquation::FirstDerivative(double angle) const {
  if (mean_anomaly_rad_ == std::numbers::pi) {
    return 1 + eccentricity_ * std::cos(angle - std::numbers::pi);
  }
  const double x = mean_anomaly_rad_ == kTwoPi ? angle - kTwoPi : angle;
  const double s = std::sin(x / 2);
  return std::fma(2 * eccentricity_, s * s, 1 - eccentricity_);
}

double KeplerEquation::Iterate(double angle) const {
  return std::fma(eccentricity_, SineAt(angle, mean_anomaly_rad_),
                  mean_anomaly_rad_);
}

numerics::root_finding::IntervalGuess KeplerEquation::InitialInterval() const {
  return {OutwardSum(mean_anomaly_rad_, -eccentricity_, true),
          OutwardSum(mean_anomaly_rad_, eccentricity_, false)};
}

}  // namespace ballistic::astrodynamics::kepler
