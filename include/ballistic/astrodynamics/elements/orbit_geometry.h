#ifndef BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_GEOMETRY_H_
#define BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_GEOMETRY_H_

#include <optional>

namespace ballistic::astrodynamics {

// An ellipse stored as (a, e). Lengths are in metres. Factories return an
// empty value when the inputs or the resulting geometry cannot be represented.
class OrbitGeometry {
 public:
  static std::optional<OrbitGeometry> FromSemiMajorAxisAndEccentricity(
      double semi_major_axis_m, double eccentricity);
  static std::optional<OrbitGeometry> FromSemiLatusRectumAndEccentricity(
      double semi_latus_rectum_m, double eccentricity);
  static std::optional<OrbitGeometry> FromApsides(double periapsis_m,
                                                  double apoapsis_m);
  static std::optional<OrbitGeometry> FromPeriodAndEccentricity(
      double period_s, double eccentricity, double mu_m3_s2);
  static std::optional<OrbitGeometry> FromSemiMajorAxisAndSemiLatusRectum(
      double semi_major_axis_m, double semi_latus_rectum_m);
  static std::optional<OrbitGeometry> FromSemiMajorAxisAndSemiMinorAxis(
      double semi_major_axis_m, double semi_minor_axis_m);
  static std::optional<OrbitGeometry> FromPeriapsisAndEccentricity(
      double periapsis_m, double eccentricity);
  static std::optional<OrbitGeometry> FromApoapsisAndEccentricity(
      double apoapsis_m, double eccentricity);

  double semi_major_axis_m() const { return semi_major_axis_m_; }
  double eccentricity() const { return eccentricity_; }
  double semi_latus_rectum_m() const;
  double semi_minor_axis_m() const;
  double periapsis_m() const;
  double apoapsis_m() const;

 private:
  OrbitGeometry(double a, double e) : semi_major_axis_m_(a), eccentricity_(e) {}

  double semi_major_axis_m_;
  double eccentricity_;
};

}  // namespace ballistic::astrodynamics

#endif  // BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_GEOMETRY_H_
