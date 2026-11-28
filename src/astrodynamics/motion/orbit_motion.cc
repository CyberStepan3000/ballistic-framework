#include "ballistic/astrodynamics/motion/orbit_motion.h"

#include <cmath>
#include <numbers>
#include <utility>

#include "ballistic/astrodynamics/conversions/anomaly_converter.h"

namespace ballistic::astrodynamics {
namespace rf = numerics::root_finding;

OrbitMotionResult OrbitMotion::AtTime(const Orbit& orbit, double elapsed_s,
                                      double reference_mean_anomaly_rad,
                                      kepler::KeplerMethod method,
                                      const rf::RootOptions& options) {
  OrbitMotionResult result;
  if (!std::isfinite(elapsed_s) || !std::isfinite(reference_mean_anomaly_rad) ||
      !rf::IsValidRootOptions(options)) {
    return result;
  }

  const auto mean = AnomalyConverter::MeanFromElapsedTime(
      elapsed_s, orbit.mean_motion_rad_s(), reference_mean_anomaly_rad);
  if (!mean) {
    result.status = OrbitMotionStatus::kNumericalError;
    return result;
  }

  const auto& geometry = orbit.geometry();
  const double e = geometry.eccentricity();
  auto conversion =
      AnomalyConverter::MeanToEccentric(e, *mean, method, options);
  result.kepler_result = std::move(conversion.kepler_result);
  if (!conversion.angle_rad) {
    if (result.kepler_result->status != rf::SolverStatus::kInvalidInput) {
      result.status = OrbitMotionStatus::kKeplerFailure;
    }
    return result;
  }

  // Use the reduced Kepler root before mapping it to [0, 2*pi). This keeps
  // small negative angles with their full precision near periapsis.
  constexpr double kTwoPi = 2 * std::numbers::pi;
  const double signed_mean = std::remainder(*mean, kTwoPi);
  const double abs_mean = std::abs(signed_mean);
  // At either apsis the exact solution is E=M for every eccentricity.
  const double eccentric = (abs_mean == 0 || abs_mean == std::numbers::pi)
                               ? abs_mean
                               : *result.kepler_result->root;
  const double half_sine = std::sin(eccentric / 2);
  const double radius_factor = std::fma(2 * e, half_sine * half_sine, 1 - e);
  const double a = geometry.semi_major_axis_m();
  const double radius = a * radius_factor;
  if (!std::isfinite(radius) || radius <= 0) {
    result.status = OrbitMotionStatus::kNumericalError;
    return result;
  }
  const double transverse = orbit.specific_angular_momentum_m2_s() / radius;
  double radial = 0;
  if (e != 0 && eccentric != 0 && eccentric != std::numbers::pi) {
    const double velocity_scale =
        std::sqrt(orbit.body().mu_m3_s2()) / std::sqrt(a);
    radial = (velocity_scale / radius_factor) * e * std::sin(eccentric);
    if (signed_mean < 0) radial = -radial;
  }
  const double speed = std::hypot(radial, transverse);
  if (!std::isfinite(radial) || !std::isfinite(transverse) || transverse <= 0 ||
      !std::isfinite(speed)) {
    result.status = OrbitMotionStatus::kNumericalError;
    return result;
  }
  result.status = OrbitMotionStatus::kSuccess;
  result.sample = OrbitMotionSample{radius, radial, transverse, speed};
  return result;
}

}  // namespace ballistic::astrodynamics
