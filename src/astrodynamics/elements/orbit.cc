#include "ballistic/astrodynamics/elements/orbit.h"

#include <cmath>
#include <numbers>
#include <utility>

namespace ballistic::astrodynamics {
namespace {

constexpr double kTwoPi = 2 * std::numbers::pi;

bool PositiveFinite(double value) { return value > 0 && std::isfinite(value); }

}  // namespace

std::optional<CelestialBody> CelestialBody::Create(
    std::string name, double mu, std::optional<double> radius) {
  if (name.empty() || !PositiveFinite(mu) ||
      (radius && !PositiveFinite(*radius))) {
    return std::nullopt;
  }
  return CelestialBody(std::move(name), mu, radius);
}

std::optional<OrbitOrientation> OrbitOrientation::Create(
    double inclination, double raan, double argument_of_periapsis) {
  if (!(inclination >= 0 && inclination <= std::numbers::pi && raan >= 0 &&
        raan < kTwoPi && argument_of_periapsis >= 0 &&
        argument_of_periapsis < kTwoPi)) {
    return std::nullopt;
  }
  return OrbitOrientation(inclination, raan, argument_of_periapsis);
}

std::optional<Orbit> Orbit::Create(
    OrbitGeometry geometry, CelestialBody body,
    std::optional<OrbitOrientation> orientation) {
  Orbit orbit(geometry, std::move(body), orientation);
  if (!PositiveFinite(orbit.mean_motion_rad_s()) ||
      !PositiveFinite(orbit.period_s()) ||
      !PositiveFinite(orbit.specific_angular_momentum_m2_s()) ||
      !PositiveFinite(-orbit.specific_energy_m2_s2())) {
    return std::nullopt;
  }
  return orbit;
}

double Orbit::period_s() const { return kTwoPi / mean_motion_rad_s(); }

double Orbit::mean_motion_rad_s() const {
  const double a = geometry_.semi_major_axis_m();
  return (std::sqrt(body_.mu_m3_s2()) / std::sqrt(a)) / a;
}

double Orbit::specific_angular_momentum_m2_s() const {
  return std::sqrt(body_.mu_m3_s2()) *
         std::sqrt(geometry_.semi_latus_rectum_m());
}

double Orbit::specific_energy_m2_s2() const {
  // Scale the quotient without forming 2*a or mu/a, either of which can
  // overflow even when mu/(2*a) fits in double.
  int mu_exponent, a_exponent;
  const double mu_fraction = std::frexp(body_.mu_m3_s2(), &mu_exponent);
  const double a_fraction =
      std::frexp(geometry_.semi_major_axis_m(), &a_exponent);
  return -std::ldexp(mu_fraction / a_fraction, mu_exponent - a_exponent - 1);
}

std::optional<double> Orbit::periapsis_altitude_m() const {
  const auto radius = body_.reference_radius_m();
  if (!radius) return std::nullopt;
  return geometry_.periapsis_m() - *radius;
}

std::optional<double> Orbit::apoapsis_altitude_m() const {
  const auto radius = body_.reference_radius_m();
  if (!radius) return std::nullopt;
  return geometry_.apoapsis_m() - *radius;
}

std::optional<bool> Orbit::periapsis_at_or_below_reference_radius() const {
  const auto altitude = periapsis_altitude_m();
  if (!altitude) return std::nullopt;
  return *altitude <= 0;
}

}  // namespace ballistic::astrodynamics
