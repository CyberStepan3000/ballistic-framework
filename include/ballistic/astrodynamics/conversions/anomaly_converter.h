#ifndef BALLISTIC_ASTRODYNAMICS_CONVERSIONS_ANOMALY_CONVERTER_H_
#define BALLISTIC_ASTRODYNAMICS_CONVERSIONS_ANOMALY_CONVERTER_H_

#include <optional>

#include "ballistic/astrodynamics/kepler/kepler_solver.h"

namespace ballistic::astrodynamics {

struct AnomalyConversionResult {
  // Converted angle in [0, 2*pi), present only on convergence.
  std::optional<double> angle_rad;
  // Raw result of solving for E at abs(remainder(M, 2*pi)). The root and
  // history refer to that reduced equation, before any reflection or
  // conversion.
  numerics::root_finding::RootResult kepler_result;
};

class AnomalyConverter {
 public:
  // Angular conversions accept finite radians and 0 <= eccentricity < 1.
  // They return one revolution in [0, 2*pi). Invalid input gives an empty
  // angle. For a circle, every anomaly uses the caller's reference direction.
  static std::optional<double> EccentricToMean(double eccentricity,
                                               double eccentric_anomaly_rad);
  static std::optional<double> EccentricToTrue(double eccentricity,
                                               double eccentric_anomaly_rad);
  static std::optional<double> TrueToEccentric(double eccentricity,
                                               double true_anomaly_rad);
  static std::optional<double> TrueToMean(double eccentricity,
                                          double true_anomaly_rad);
  // Time in seconds on the same clock as periapsis_time_s. An unwrapped
  // true anomaly selects the revolution; negative angles precede the epoch.
  static std::optional<double> PassageTimeFromTrue(double eccentricity,
                                                   double unwrapped_true_rad,
                                                   double mean_motion_rad_s,
                                                   double periapsis_time_s = 0);
  static AnomalyConversionResult MeanToEccentric(
      double eccentricity, double mean_anomaly_rad, kepler::KeplerMethod method,
      const numerics::root_finding::RootOptions& options = {});
  static AnomalyConversionResult MeanToTrue(
      double eccentricity, double mean_anomaly_rad, kepler::KeplerMethod method,
      const numerics::root_finding::RootOptions& options = {});

  // M = M_reference + n*elapsed. The result is unwrapped, so it retains
  // multiple revolutions to the precision of double. Elapsed time may be
  // negative. A zero reference denotes periapsis or a chosen origin on a
  // circle. Both time conversions require finite inputs, positive n and a
  // finite result.
  static std::optional<double> MeanFromElapsedTime(
      double elapsed_s, double mean_motion_rad_s,
      double reference_mean_anomaly_rad = 0);
  // Pass an unwrapped mean anomaly to recover elapsed time across revolutions.
  static std::optional<double> ElapsedTimeFromMean(
      double unwrapped_mean_anomaly_rad, double mean_motion_rad_s,
      double reference_mean_anomaly_rad = 0);
};

}  // namespace ballistic::astrodynamics

#endif  // BALLISTIC_ASTRODYNAMICS_CONVERSIONS_ANOMALY_CONVERTER_H_
