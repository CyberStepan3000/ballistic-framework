#include "ballistic/astrodynamics/conversions/anomaly_converter.h"

#include <cmath>
#include <limits>
#include <numbers>
#include <optional>

#include "ballistic/astrodynamics/kepler/kepler_equation.h"

namespace ballistic::astrodynamics {
namespace {

constexpr double kTwoPi = 2 * std::numbers::pi;

double Normalize(double angle) {
  double wrapped = std::fmod(angle, kTwoPi);
  if (wrapped < 0) wrapped += kTwoPi;
  // A tiny negative angle can round to 2*pi when shifted into a positive turn.
  return wrapped == kTwoPi || wrapped == 0 ? 0 : wrapped;
}

bool ValidAngleInput(double eccentricity, double angle) {
  return eccentricity >= 0 && eccentricity < 1 && std::isfinite(angle);
}

// Convert in the signed half-turn. Positive sine_weight and cosine_weight
// preserve the quadrant, including for eccentricities close to one.
double ConvertHalfAngle(double angle, double sine_weight,
                        double cosine_weight) {
  if (angle == 0 || std::abs(angle) == std::numbers::pi) return angle;
  if (std::abs(angle) < std::numeric_limits<double>::min()) {
    // The linear limit is sufficient here and avoids rounding angle/2 away.
    return angle * (sine_weight / cosine_weight);
  }
  return 2 * std::atan2(sine_weight * std::sin(angle / 2),
                        cosine_weight * std::cos(angle / 2));
}

double TrueFromEccentric(double eccentricity, double angle) {
  return ConvertHalfAngle(angle, std::sqrt(1 + eccentricity),
                          std::sqrt(1 - eccentricity));
}

double EccentricFromTrue(double eccentricity, double angle) {
  return ConvertHalfAngle(angle, std::sqrt(1 - eccentricity),
                          std::sqrt(1 + eccentricity));
}

double MeanFromEccentric(double eccentricity, double angle) {
  // With M=0 the residual is E-e*sin(E), including the small-angle evaluation.
  return kepler::KeplerEquation::Create(eccentricity, 0)->Residual(angle);
}

AnomalyConversionResult ConvertFromMean(
    double eccentricity, double mean, kepler::KeplerMethod method,
    const numerics::root_finding::RootOptions& options, bool to_true) {
  AnomalyConversionResult result;
  if (!ValidAngleInput(eccentricity, mean)) return result;

  // The equation is odd in the signed half-turn. Reflecting negative phases
  // lets the existing solver retain its accurate residual near periapsis.
  const double signed_mean = std::remainder(mean, kTwoPi);
  result.kepler_result = kepler::KeplerSolver::Solve(
      eccentricity, std::abs(signed_mean), method, options);
  if (result.kepler_result.status !=
          numerics::root_finding::SolverStatus::kConverged ||
      !result.kepler_result.root) {
    return result;
  }
  const double eccentric = *result.kepler_result.root;
  const double converted = to_true && eccentricity != 0
                               ? TrueFromEccentric(eccentricity, eccentric)
                               : eccentric;
  result.angle_rad = Normalize(signed_mean < 0 ? -converted : converted);
  return result;
}

bool ValidTimeInput(double value, double mean_motion, double reference_mean) {
  return std::isfinite(value) && std::isfinite(mean_motion) &&
         mean_motion > 0 && std::isfinite(reference_mean);
}

}  // namespace

std::optional<double> AnomalyConverter::EccentricToMean(double e,
                                                        double angle) {
  if (!ValidAngleInput(e, angle)) return std::nullopt;
  if (e == 0) return Normalize(angle);
  return Normalize(MeanFromEccentric(e, std::remainder(angle, kTwoPi)));
}

std::optional<double> AnomalyConverter::EccentricToTrue(double e,
                                                        double angle) {
  if (!ValidAngleInput(e, angle)) return std::nullopt;
  if (e == 0) return Normalize(angle);
  return Normalize(TrueFromEccentric(e, std::remainder(angle, kTwoPi)));
}

std::optional<double> AnomalyConverter::TrueToEccentric(double e,
                                                        double angle) {
  if (!ValidAngleInput(e, angle)) return std::nullopt;
  if (e == 0) return Normalize(angle);
  return Normalize(EccentricFromTrue(e, std::remainder(angle, kTwoPi)));
}

std::optional<double> AnomalyConverter::TrueToMean(double e, double angle) {
  if (!ValidAngleInput(e, angle)) return std::nullopt;
  if (e == 0) return Normalize(angle);
  // Keep E signed until the final conversion to avoid rounding near 2*pi.
  const double eccentric = EccentricFromTrue(e, std::remainder(angle, kTwoPi));
  return Normalize(MeanFromEccentric(e, eccentric));
}

std::optional<double> AnomalyConverter::PassageTimeFromTrue(
    double e, double angle, double rate, double periapsis_time_s) {
  if (!ValidAngleInput(e, angle) ||
      !ValidTimeInput(angle, rate, periapsis_time_s))
    return std::nullopt;
  double mean = angle;
  if (e != 0) {
    const double reduced = std::remainder(angle, kTwoPi);
    const double eccentric = EccentricFromTrue(e, reduced);
    mean = (angle - reduced) + MeanFromEccentric(e, eccentric);
  }
  const double time = periapsis_time_s + mean / rate;
  if (!std::isfinite(time)) return std::nullopt;
  return time;
}

AnomalyConversionResult AnomalyConverter::MeanToEccentric(
    double e, double angle, kepler::KeplerMethod method,
    const numerics::root_finding::RootOptions& options) {
  return ConvertFromMean(e, angle, method, options, false);
}

AnomalyConversionResult AnomalyConverter::MeanToTrue(
    double e, double angle, kepler::KeplerMethod method,
    const numerics::root_finding::RootOptions& options) {
  return ConvertFromMean(e, angle, method, options, true);
}

std::optional<double> AnomalyConverter::MeanFromElapsedTime(
    double elapsed_s, double mean_motion, double reference_mean) {
  if (!ValidTimeInput(elapsed_s, mean_motion, reference_mean))
    return std::nullopt;
  double mean = std::fma(mean_motion, elapsed_s, reference_mean);
  if (!std::isfinite(mean) &&
      std::signbit(elapsed_s) != std::signbit(reference_mean)) {
    // Some library implementations overflow the product before cancellation.
    mean = 2 * std::fma(mean_motion, elapsed_s / 2, reference_mean / 2);
  }
  if (!std::isfinite(mean)) return std::nullopt;
  return mean;
}

std::optional<double> AnomalyConverter::ElapsedTimeFromMean(
    double unwrapped_mean, double mean_motion, double reference_mean) {
  if (!ValidTimeInput(unwrapped_mean, mean_motion, reference_mean)) {
    return std::nullopt;
  }
  const double difference = unwrapped_mean - reference_mean;
  // If subtraction overflows, scale before subtracting. In that case only
  // mean_motion > 1 could bring the result back into range.
  if (!std::isfinite(difference) && mean_motion <= 1) return std::nullopt;
  const double elapsed =
      std::isfinite(difference)
          ? difference / mean_motion
          : unwrapped_mean / mean_motion - reference_mean / mean_motion;
  if (!std::isfinite(elapsed)) return std::nullopt;
  return elapsed;
}

}  // namespace ballistic::astrodynamics
