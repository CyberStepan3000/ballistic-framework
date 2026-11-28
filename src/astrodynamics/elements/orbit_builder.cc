#include "ballistic/astrodynamics/elements/orbit_builder.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ballistic::astrodynamics {
namespace {

constexpr double kLengthToleranceM = 1e-6;
constexpr double kPeriodToleranceS = 1e-9;
constexpr double kEccentricityTolerance = 1e-12;
constexpr double kRelativeTolerance = 1e-10;

bool Agrees(double supplied, double calculated, double absolute_tolerance) {
  // Both values are finite and nonnegative after validation.
  const double scale = std::max(supplied, calculated);
  return std::abs(supplied - calculated) <=
         absolute_tolerance + kRelativeTolerance * scale;
}

OrbitBuildResult Failure(OrbitBuildStatus status, std::string_view message) {
  return {status, std::nullopt, message};
}

}  // namespace

OrbitBuildResult OrbitBuilder::Build(
    const OrbitInput& input, const CelestialBody& body,
    std::optional<OrbitOrientation> orientation) {
  using enum OrbitBuildStatus;
  const auto a = input.semi_major_axis_m;
  const auto e = input.eccentricity;
  const auto p = input.semi_latus_rectum_m;
  const auto b = input.semi_minor_axis_m;
  const auto rp = input.periapsis_m;
  const auto ra = input.apoapsis_m;
  const auto period = input.period_s;
  if (e && !(*e >= 0 && *e < 1)) {
    return Failure(kInvalidInput, "eccentricity must be in [0, 1).");
  }
  int supplied_count = e.has_value();
  struct DimensionedInput {
    std::optional<double> value;
    std::string_view name;
  };
  const DimensionedInput dimensioned_inputs[] = {
      {a, "semi_major_axis_m"}, {p, "semi_latus_rectum_m"},
      {b, "semi_minor_axis_m"}, {rp, "periapsis_m"},
      {ra, "apoapsis_m"},       {period, "period_s"}};
  for (const auto& [value, name] : dimensioned_inputs) {
    if (value) {
      if (*value <= 0 || !std::isfinite(*value))
        return Failure(kInvalidInput, name);
      ++supplied_count;
    }
  }
  if (supplied_count < 2) {
    return Failure(kInsufficientInput,
                   "Supply an independent pair of parameters.");
  }

  std::optional<OrbitGeometry> geometry;
  auto defining_pair = std::pair{&a, &e};
  if (a && e) {
    geometry = OrbitGeometry::FromSemiMajorAxisAndEccentricity(*a, *e);
  } else if (p && e) {
    defining_pair = {&p, &e};
    geometry = OrbitGeometry::FromSemiLatusRectumAndEccentricity(*p, *e);
  } else if (rp && ra) {
    defining_pair = {&rp, &ra};
    if (*rp > *ra)
      return Failure(kInvalidInput, "periapsis_m exceeds apoapsis_m.");
    geometry = OrbitGeometry::FromApsides(*rp, *ra);
  } else if (period && e) {
    defining_pair = {&period, &e};
    geometry =
        OrbitGeometry::FromPeriodAndEccentricity(*period, *e, body.mu_m3_s2());
  } else if (a && p) {
    defining_pair = {&a, &p};
    if (*p > *a)
      return Failure(kInvalidInput,
                     "semi_latus_rectum_m exceeds semi_major_axis_m.");
    geometry = OrbitGeometry::FromSemiMajorAxisAndSemiLatusRectum(*a, *p);
  } else if (a && b) {
    defining_pair = {&a, &b};
    if (*b > *a)
      return Failure(kInvalidInput,
                     "semi_minor_axis_m exceeds semi_major_axis_m.");
    geometry = OrbitGeometry::FromSemiMajorAxisAndSemiMinorAxis(*a, *b);
  } else if (rp && e) {
    defining_pair = {&rp, &e};
    geometry = OrbitGeometry::FromPeriapsisAndEccentricity(*rp, *e);
  } else if (ra && e) {
    defining_pair = {&ra, &e};
    geometry = OrbitGeometry::FromApoapsisAndEccentricity(*ra, *e);
  } else {
    return Failure(kUnsupportedCombination, "No supported independent pair.");
  }
  if (!geometry)
    return Failure(kNumericalError, "Geometry is outside the numeric range.");
  auto orbit = Orbit::Create(*geometry, body, orientation);
  if (!orbit)
    return Failure(kNumericalError,
                   "Derived orbit is outside the numeric range.");

  struct ConsistencyCheck {
    const std::optional<double>& supplied;
    double calculated;
    double absolute_tolerance;
    std::string_view name;
  };
  const ConsistencyCheck checks[] = {
      {a, geometry->semi_major_axis_m(), kLengthToleranceM,
       "semi_major_axis_m"},
      {e, geometry->eccentricity(), kEccentricityTolerance, "eccentricity"},
      {p, geometry->semi_latus_rectum_m(), kLengthToleranceM,
       "semi_latus_rectum_m"},
      {b, geometry->semi_minor_axis_m(), kLengthToleranceM,
       "semi_minor_axis_m"},
      {rp, geometry->periapsis_m(), kLengthToleranceM, "periapsis_m"},
      {ra, geometry->apoapsis_m(), kLengthToleranceM, "apoapsis_m"},
      {period, orbit->period_s(), kPeriodToleranceS, "period_s"}};
  std::string_view conflict;
  for (const auto& [supplied, calculated, absolute_tolerance, name] : checks) {
    if (supplied && !Agrees(*supplied, calculated, absolute_tolerance)) {
      if (&supplied == defining_pair.first ||
          &supplied == defining_pair.second) {
        return Failure(kNumericalError, name);
      }
      if (conflict.empty()) conflict = name;
    }
  }
  if (!conflict.empty()) return Failure(kConflictingInput, conflict);
  return {kSuccess, std::move(orbit), {}};
}

}  // namespace ballistic::astrodynamics
