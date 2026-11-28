#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <string_view>

#include "ballistic/astrodynamics/elements/orbit_builder.h"

namespace {
using namespace ballistic::astrodynamics;
using enum OrbitBuildStatus;

constexpr double kPeriod = 10 * std::numbers::pi;

void Check(bool condition, std::string_view message) {
  if (!condition) throw std::runtime_error(std::string(message));
}

void Near(double actual, double expected) {
  Check(std::isfinite(actual) &&
            std::abs(actual - expected) <= 1e-13 * std::abs(expected),
        "Numeric result differs from reference.");
}

void CheckEquivalentInputs(const CelestialBody& body) {
  const OrbitInput inputs[] = {
      {.semi_major_axis_m = 10, .eccentricity = 0.6},
      {.eccentricity = 0.6, .semi_latus_rectum_m = 6.4},
      {.periapsis_m = 4, .apoapsis_m = 16},
      {.eccentricity = 0.6, .period_s = kPeriod},
      {.semi_major_axis_m = 10, .semi_latus_rectum_m = 6.4},
      {.semi_major_axis_m = 10, .semi_minor_axis_m = 8},
      {.eccentricity = 0.6, .periapsis_m = 4},
      {.eccentricity = 0.6, .apoapsis_m = 16},
      {.semi_major_axis_m = 10,
       .eccentricity = 0.6,
       .semi_latus_rectum_m = 6.4,
       .semi_minor_axis_m = 8,
       .periapsis_m = 4,
       .apoapsis_m = 16,
       .period_s = kPeriod}};
  for (const auto& input : inputs) {
    const auto result = OrbitBuilder::Build(input, body);
    Check(
        result.status == kSuccess && result.orbit && result.diagnostic.empty(),
        "Valid orbit did not build.");
    const auto& orbit = *result.orbit;
    const auto& g = orbit.geometry();
    Near(g.semi_major_axis_m(), 10);
    Near(g.eccentricity(), 0.6);
    Near(g.semi_latus_rectum_m(), 6.4);
    Near(g.semi_minor_axis_m(), 8);
    Near(g.periapsis_m(), 4);
    Near(g.apoapsis_m(), 16);
    Near(orbit.period_s(), kPeriod);
    Near(orbit.mean_motion_rad_s(), 0.2);
    Near(orbit.specific_energy_m2_s2(), -2);
    Near(orbit.specific_angular_momentum_m2_s(), 16);
    Near(orbit.periapsis_altitude_m().value(), -1);
    Near(orbit.apoapsis_altitude_m().value(), 11);
    Check(orbit.periapsis_at_or_below_reference_radius() == true &&
              !orbit.orientation(),
          "Geometry should work without orientation and inside the sphere.");
  }
}

void CheckCircleAndOrientation() {
  const auto body = CelestialBody::Create("Body", 40).value();
  const auto orientation = OrbitOrientation::Create(std::numbers::pi, 0, 0);
  Check(orientation && orientation->inclination_rad() == std::numbers::pi,
        "Retrograde equatorial inclination not accepted.");
  for (const OrbitInput input :
       {OrbitInput{.semi_major_axis_m = 10, .eccentricity = 0},
        OrbitInput{.semi_major_axis_m = 10, .semi_minor_axis_m = 10},
        OrbitInput{.periapsis_m = 10, .apoapsis_m = 10}}) {
    const auto result = OrbitBuilder::Build(input, body, orientation);
    Check(result.status == kSuccess && result.orbit,
          "Circular input did not build.");
    const auto& orbit = *result.orbit;
    Check(orbit.geometry().eccentricity() == 0 &&
              orbit.geometry().periapsis_m() == orbit.geometry().apoapsis_m() &&
              orbit.orientation() && !orbit.periapsis_altitude_m() &&
              !orbit.apoapsis_altitude_m() &&
              !orbit.periapsis_at_or_below_reference_radius(),
          "Circle, orientation or absent radius handled incorrectly.");
  }
  Check(!OrbitOrientation::Create(-1, 0, 0) &&
            !OrbitOrientation::Create(0, 2 * std::numbers::pi, 0) &&
            !OrbitOrientation::Create(0, 0,
                                      std::numeric_limits<double>::quiet_NaN()),
        "Invalid orientation accepted.");
  const auto touching =
      OrbitBuilder::Build({.periapsis_m = 10, .apoapsis_m = 10},
                          CelestialBody::Create("Body", 40, 10).value());
  Check(touching.orbit->periapsis_altitude_m() == 0 &&
            touching.orbit->periapsis_at_or_below_reference_radius() == true,
        "Tangency must be reported.");
}

void CheckDiagnostics(const CelestialBody& body) {
  struct Case {
    OrbitInput input;
    OrbitBuildStatus status;
  };
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Case cases[] = {
      {{}, kInsufficientInput},
      {{.eccentricity = 0}, kInsufficientInput},
      {{.semi_major_axis_m = 10, .period_s = kPeriod}, kUnsupportedCombination},
      {{.semi_major_axis_m = 10, .eccentricity = 1}, kInvalidInput},
      {{.semi_major_axis_m = 10, .eccentricity = -0.1}, kInvalidInput},
      {{.semi_major_axis_m = 10, .eccentricity = nan}, kInvalidInput},
      {{.eccentricity = 0, .period_s = inf}, kInvalidInput},
      {{.semi_major_axis_m = 0, .eccentricity = 0}, kInvalidInput},
      {{.periapsis_m = 5, .apoapsis_m = 4}, kInvalidInput},
      {{.semi_major_axis_m = 10, .semi_latus_rectum_m = 11}, kInvalidInput},
      {{.semi_major_axis_m = 10, .semi_minor_axis_m = 11}, kInvalidInput},
      {{.semi_major_axis_m = 10, .eccentricity = 0.6, .periapsis_m = 5},
       kConflictingInput},
      {{.semi_major_axis_m = 10, .eccentricity = 0.6, .period_s = kPeriod + 1},
       kConflictingInput},
      {{.semi_major_axis_m = std::numeric_limits<double>::max(),
        .eccentricity = 0.6},
       kNumericalError},
      {{.semi_major_axis_m = 1e18, .semi_latus_rectum_m = 1e6},
       kNumericalError},
      {{.semi_major_axis_m = 1e250, .eccentricity = 0}, kNumericalError}};
  for (const auto& [input, status] : cases) {
    const auto result = OrbitBuilder::Build(input, body);
    Check(
        result.status == status && !result.orbit && !result.diagnostic.empty(),
        "Unexpected diagnostic.");
  }
  Check(OrbitBuilder::Build({.semi_major_axis_m = 10,
                             .eccentricity = 0.6,
                             .periapsis_m = 4 + 5e-7},
                            body)
                .status == kSuccess,
        "Length tolerance rejected a small difference.");
  Check(!CelestialBody::Create("", 40) && !CelestialBody::Create("Body", inf) &&
            !CelestialBody::Create("Body", 0) &&
            !CelestialBody::Create("Body", 40, 0),
        "Invalid central body accepted.");
}

void CheckScaling() {
  for (double scale : {1e180, 1e-180}) {
    const auto body = CelestialBody::Create("Body", scale).value();
    const auto result = OrbitBuilder::Build(
        {.eccentricity = 0, .period_s = 2 * std::numbers::pi * scale}, body);
    Check(result.status == kSuccess && result.orbit,
          "Intermediate overflow or underflow lost a representable orbit.");
    Near(result.orbit->geometry().semi_major_axis_m(), scale);
    Near(result.orbit->specific_energy_m2_s2(), -0.5);
    Near(result.orbit->specific_angular_momentum_m2_s(), scale);
  }
  const auto near_parabolic = OrbitGeometry::FromSemiMajorAxisAndEccentricity(
      1e8, std::nextafter(1.0, 0.0));
  Check(near_parabolic && near_parabolic->periapsis_m() > 0 &&
            near_parabolic->semi_latus_rectum_m() > 0,
        "Finite ellipse near e=1 must stay elliptic.");
}

}  // namespace

int main() {
  try {
    const auto body = CelestialBody::Create("Body", 40, 5).value();
    CheckEquivalentInputs(body);
    CheckCircleAndOrientation();
    CheckDiagnostics(body);
    CheckScaling();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
