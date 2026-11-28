#ifndef BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_H_
#define BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_H_

#include <optional>
#include <string>
#include <utility>

#include "ballistic/astrodynamics/elements/orbit_geometry.h"

namespace ballistic::astrodynamics {

class CelestialBody {
 public:
  // The name is nonempty, mu is in m^3/s^2 and the optional radius is in m.
  // Supplied physical parameters must be finite and strictly positive.
  static std::optional<CelestialBody> Create(
      std::string name, double mu_m3_s2,
      std::optional<double> reference_radius_m = std::nullopt);

  const std::string& name() const { return name_; }
  double mu_m3_s2() const { return mu_m3_s2_; }
  std::optional<double> reference_radius_m() const {
    return reference_radius_m_;
  }

 private:
  CelestialBody(std::string name, double mu_m3_s2,
                std::optional<double> reference_radius_m)
      : name_(std::move(name)),
        mu_m3_s2_(mu_m3_s2),
        reference_radius_m_(reference_radius_m) {}

  std::string name_;
  double mu_m3_s2_;
  std::optional<double> reference_radius_m_;
};

// Classical angles relative to the caller's reference plane and direction.
// Choosing meaningful angles for degenerate orbits requires that context.
class OrbitOrientation {
 public:
  // Inclination is in [0, pi], longitude of the ascending node and argument
  // of periapsis are in [0, 2*pi). All angles are finite and in radians.
  static std::optional<OrbitOrientation> Create(
      double inclination_rad, double raan_rad,
      double argument_of_periapsis_rad);

  double inclination_rad() const { return inclination_rad_; }
  double raan_rad() const { return raan_rad_; }
  double argument_of_periapsis_rad() const {
    return argument_of_periapsis_rad_;
  }

 private:
  OrbitOrientation(double inclination_rad, double raan_rad,
                   double argument_of_periapsis_rad)
      : inclination_rad_(inclination_rad),
        raan_rad_(raan_rad),
        argument_of_periapsis_rad_(argument_of_periapsis_rad) {}

  double inclination_rad_;
  double raan_rad_;
  double argument_of_periapsis_rad_;
};

class Orbit {
 public:
  // Returns a value if the derived two-body characteristics fit in double.
  // Geometry calculations can omit the orientation.
  static std::optional<Orbit> Create(
      OrbitGeometry geometry, CelestialBody body,
      std::optional<OrbitOrientation> orientation = std::nullopt);

  const OrbitGeometry& geometry() const { return geometry_; }
  const CelestialBody& body() const { return body_; }
  const std::optional<OrbitOrientation>& orientation() const {
    return orientation_;
  }
  double period_s() const;
  double mean_motion_rad_s() const;
  double specific_angular_momentum_m2_s() const;
  double specific_energy_m2_s2() const;
  std::optional<double> periapsis_altitude_m() const;
  std::optional<double> apoapsis_altitude_m() const;
  // Empty without a reference radius. True at or below the reference sphere.
  std::optional<bool> periapsis_at_or_below_reference_radius() const;

 private:
  Orbit(OrbitGeometry geometry, CelestialBody body,
        std::optional<OrbitOrientation> orientation)
      : geometry_(geometry),
        body_(std::move(body)),
        orientation_(orientation) {}

  OrbitGeometry geometry_;
  CelestialBody body_;
  std::optional<OrbitOrientation> orientation_;
};

}  // namespace ballistic::astrodynamics

#endif  // BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_H_
