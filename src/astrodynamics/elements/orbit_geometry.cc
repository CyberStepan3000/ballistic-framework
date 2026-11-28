#include "ballistic/astrodynamics/elements/orbit_geometry.h"

#include <cmath>
#include <numbers>
#include <numeric>

namespace ballistic::astrodynamics {
namespace {

bool PositiveFinite(double value) { return value > 0 && std::isfinite(value); }

bool ValidEccentricity(double e) { return e >= 0 && e < 1; }

double EllipseFactor(double e) { return (1 - e) * (1 + e); }

}  // namespace

std::optional<OrbitGeometry> OrbitGeometry::FromSemiMajorAxisAndEccentricity(
    double a, double e) {
  if (!PositiveFinite(a) || !ValidEccentricity(e)) return std::nullopt;
  const OrbitGeometry result(a, e);
  // The periapsis is the smallest length, the apoapsis the largest.
  if (result.periapsis_m() == 0 || !std::isfinite(result.apoapsis_m())) {
    return std::nullopt;
  }
  return result;
}

std::optional<OrbitGeometry> OrbitGeometry::FromSemiLatusRectumAndEccentricity(
    double p, double e) {
  if (!PositiveFinite(p) || !ValidEccentricity(e)) return std::nullopt;
  return FromSemiMajorAxisAndEccentricity(p / EllipseFactor(e), e);
}

std::optional<OrbitGeometry> OrbitGeometry::FromApsides(double rp, double ra) {
  if (!PositiveFinite(rp) || !PositiveFinite(ra) || rp > ra)
    return std::nullopt;
  const double a = std::midpoint(rp, ra);
  return FromSemiMajorAxisAndEccentricity(a, ((ra - rp) / a) / 2);
}

std::optional<OrbitGeometry> OrbitGeometry::FromPeriodAndEccentricity(
    double period, double e, double mu) {
  if (!PositiveFinite(period) || !PositiveFinite(mu) || !ValidEccentricity(e)) {
    return std::nullopt;
  }
  const double scale = std::cbrt(period) / std::cbrt(2 * std::numbers::pi);
  return FromSemiMajorAxisAndEccentricity(std::cbrt(mu) * (scale * scale), e);
}

std::optional<OrbitGeometry> OrbitGeometry::FromSemiMajorAxisAndSemiLatusRectum(
    double a, double p) {
  if (!PositiveFinite(a) || !PositiveFinite(p) || p > a) return std::nullopt;
  return FromSemiMajorAxisAndEccentricity(a, std::sqrt((a - p) / a));
}

std::optional<OrbitGeometry> OrbitGeometry::FromSemiMajorAxisAndSemiMinorAxis(
    double a, double b) {
  if (!PositiveFinite(a) || !PositiveFinite(b) || b > a) return std::nullopt;
  return FromSemiMajorAxisAndEccentricity(
      a, std::sqrt(((a - b) / a) * (1 + b / a)));
}

std::optional<OrbitGeometry> OrbitGeometry::FromPeriapsisAndEccentricity(
    double rp, double e) {
  if (!PositiveFinite(rp) || !ValidEccentricity(e)) return std::nullopt;
  return FromSemiMajorAxisAndEccentricity(rp / (1 - e), e);
}

std::optional<OrbitGeometry> OrbitGeometry::FromApoapsisAndEccentricity(
    double ra, double e) {
  if (!PositiveFinite(ra) || !ValidEccentricity(e)) return std::nullopt;
  return FromSemiMajorAxisAndEccentricity(ra / (1 + e), e);
}

double OrbitGeometry::semi_latus_rectum_m() const {
  return semi_major_axis_m_ * EllipseFactor(eccentricity_);
}

double OrbitGeometry::semi_minor_axis_m() const {
  return semi_major_axis_m_ * std::sqrt(EllipseFactor(eccentricity_));
}

double OrbitGeometry::periapsis_m() const {
  return semi_major_axis_m_ * (1 - eccentricity_);
}

double OrbitGeometry::apoapsis_m() const {
  return semi_major_axis_m_ * (1 + eccentricity_);
}

}  // namespace ballistic::astrodynamics
