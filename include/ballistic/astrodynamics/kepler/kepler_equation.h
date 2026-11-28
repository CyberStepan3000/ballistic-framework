#ifndef BALLISTIC_ASTRODYNAMICS_KEPLER_KEPLER_EQUATION_H_
#define BALLISTIC_ASTRODYNAMICS_KEPLER_KEPLER_EQUATION_H_

#include <optional>

#include "ballistic/numerics/root_finding/root_solver.h"

namespace ballistic::astrodynamics::kepler {

// Elliptic Kepler equation on one revolution. All angles are in radians.
class KeplerEquation {
 public:
  // Accepts finite 0 <= eccentricity < 1 and 0 <= mean_anomaly_rad <= 2*pi.
  static std::optional<KeplerEquation> Create(double eccentricity,
                                              double mean_anomaly_rad);
  double Residual(double eccentric_anomaly_rad) const;
  double FirstDerivative(double eccentric_anomaly_rad) const;
  double Iterate(double eccentric_anomaly_rad) const;
  // The theoretical interval [M-e, M+e], rounded outwards if necessary.
  numerics::root_finding::IntervalGuess InitialInterval() const;

 private:
  KeplerEquation(double e, double m) : eccentricity_(e), mean_anomaly_rad_(m) {}
  double eccentricity_;
  double mean_anomaly_rad_;
};

}  // namespace ballistic::astrodynamics::kepler

#endif  // BALLISTIC_ASTRODYNAMICS_KEPLER_KEPLER_EQUATION_H_
