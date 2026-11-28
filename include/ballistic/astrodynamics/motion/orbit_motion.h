#ifndef BALLISTIC_ASTRODYNAMICS_MOTION_ORBIT_MOTION_H_
#define BALLISTIC_ASTRODYNAMICS_MOTION_ORBIT_MOTION_H_

#include <optional>

#include "ballistic/astrodynamics/elements/orbit.h"
#include "ballistic/astrodynamics/kepler/kepler_solver.h"

namespace ballistic::astrodynamics {

struct OrbitMotionSample {
  double radius_m;
  double radial_velocity_m_s;
  double transverse_velocity_m_s;
  double speed_m_s;
};

enum class OrbitMotionStatus {
  kSuccess,
  kInvalidInput,
  kNumericalError,
  kKeplerFailure,
};

struct OrbitMotionResult {
  OrbitMotionStatus status = OrbitMotionStatus::kInvalidInput;
  std::optional<OrbitMotionSample> sample;
  // Raw diagnostics for the reduced Kepler equation, if it was attempted.
  std::optional<numerics::root_finding::RootResult> kepler_result;
};

class OrbitMotion {
 public:
  // Evaluates in-plane two-body motion at elapsed_s from a reference phase.
  // Zero reference mean anomaly denotes periapsis, or a chosen phase for a
  // circle. Elapsed time may be negative. Positive radial velocity is
  // outward. Transverse velocity is measured along the direction of motion.
  static OrbitMotionResult AtTime(
      const Orbit& orbit, double elapsed_s, double reference_mean_anomaly_rad,
      kepler::KeplerMethod method = kepler::KeplerMethod::kNewton,
      const numerics::root_finding::RootOptions& options = {});
};

}  // namespace ballistic::astrodynamics

#endif  // BALLISTIC_ASTRODYNAMICS_MOTION_ORBIT_MOTION_H_
