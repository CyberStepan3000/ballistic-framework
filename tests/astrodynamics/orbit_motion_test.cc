#include "ballistic/astrodynamics/motion/orbit_motion.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace {
using ballistic::astrodynamics::CelestialBody;
using ballistic::astrodynamics::Orbit;
using ballistic::astrodynamics::OrbitGeometry;
using ballistic::astrodynamics::OrbitMotion;
using ballistic::astrodynamics::OrbitMotionResult;
using ballistic::astrodynamics::OrbitMotionStatus;
using ballistic::astrodynamics::kepler::KeplerMethod;
namespace rf = ballistic::numerics::root_finding;

Orbit MakeOrbit(double a, double e, double mu) {
  return Orbit::Create(
             OrbitGeometry::FromSemiMajorAxisAndEccentricity(a, e).value(),
             CelestialBody::Create("Test", mu).value())
      .value();
}

void Check(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

void CheckSample(const OrbitMotionResult& result, double radius, double radial,
                 double transverse, double speed) {
  Check(result.status == OrbitMotionStatus::kSuccess && result.sample &&
            result.kepler_result &&
            result.kepler_result->status == rf::SolverStatus::kConverged,
        "Expected a converged sample.");
  const auto& sample = *result.sample;
  constexpr double kTolerance = 1e-9;
  Check(std::abs(sample.radius_m - radius) < kTolerance, "Unexpected radius.");
  Check(std::abs(sample.radial_velocity_m_s - radial) < kTolerance,
        "Unexpected radial velocity.");
  Check(std::abs(sample.transverse_velocity_m_s - transverse) < kTolerance,
        "Unexpected transverse velocity.");
  Check(std::abs(sample.speed_m_s - speed) < kTolerance, "Unexpected speed.");
}

void CheckEllipse() {
  const Orbit orbit = MakeOrbit(10, 0.6, 40);
  constexpr double kPi = std::numbers::pi;
  CheckSample(OrbitMotion::AtTime(orbit, 0, 0), 4, 0, 4, 4);
  CheckSample(OrbitMotion::AtTime(orbit, 0, kPi), 16, 0, 1, 1);
  // At E=pi/2, M=pi/2-e and n=0.2 rad/s.
  constexpr double kMean = kPi / 2 - 0.6;
  constexpr double kTime = kMean / 0.2;
  CheckSample(OrbitMotion::AtTime(orbit, -kTime, 0), 10, -1.2, 1.6, 2);
  CheckSample(OrbitMotion::AtTime(orbit, kTime + 30 * kPi, 0), 10, 1.2, 1.6, 2);
  CheckSample(OrbitMotion::AtTime(orbit, 0, kMean), 10, 1.2, 1.6, 2);
  for (auto method : {KeplerMethod::kBisection, KeplerMethod::kGoldenSection,
                      KeplerMethod::kFixedPoint, KeplerMethod::kNewton}) {
    CheckSample(OrbitMotion::AtTime(orbit, kTime, 0, method), 10, 1.2, 1.6, 2);
    for (double mean : {0.0, kPi}) {
      const auto apsis =
          OrbitMotion::AtTime(orbit, 0, mean, method).sample.value();
      Check(apsis.radial_velocity_m_s == 0,
            "Expected zero radial speed at an apsis.");
    }
  }
  for (double time : {-21.0, -3.0, 0.0, 5.0, 18.0}) {
    const auto s = OrbitMotion::AtTime(orbit, time, 0.7).sample.value();
    Check(std::abs(s.radius_m * s.transverse_velocity_m_s - 16) < 1e-12,
          "Angular momentum changed.");
    Check(std::abs(s.speed_m_s * s.speed_m_s / 2 - 40 / s.radius_m + 2) < 1e-12,
          "Specific energy changed.");
  }
}

void CheckLimits() {
  const double e = std::nextafter(1.0, 0.0);
  const auto narrow = MakeOrbit(1, e, 1);
  const auto periapsis = OrbitMotion::AtTime(narrow, 0, 0).sample.value();
  const double periapsis_speed = std::sqrt((1 + e) / (1 - e));
  Check(periapsis.radius_m == 1 - e && periapsis.radial_velocity_m_s == 0 &&
            std::abs(periapsis.speed_m_s / periapsis_speed - 1) < 1e-14,
        "Incorrect periapsis for a highly eccentric orbit.");
  const auto circle = MakeOrbit(4, 0, 16);
  for (double time : {-20.0, 0.0, 7.0}) {
    CheckSample(OrbitMotion::AtTime(circle, time, 1.3), 4, 0, 2, 2);
  }
  const auto ellipse = MakeOrbit(10, 0.6, 40);
  rf::RootOptions options;
  options.max_iterations = 1;
  const auto limited =
      OrbitMotion::AtTime(ellipse, 4, 0, KeplerMethod::kFixedPoint, options);
  Check(!limited.sample &&
            limited.status == OrbitMotionStatus::kKeplerFailure &&
            limited.kepler_result &&
            limited.kepler_result->status == rf::SolverStatus::kMaxIterations,
        "Unconverged phases must return solver diagnostics only.");
  options.max_iterations = 0;
  Check(OrbitMotion::AtTime(ellipse, 0, 0, KeplerMethod::kNewton, options)
                .status == OrbitMotionStatus::kInvalidInput,
        "Invalid solver options accepted.");
  const double nan = std::numeric_limits<double>::quiet_NaN();
  Check(OrbitMotion::AtTime(circle, nan, 0).status ==
                OrbitMotionStatus::kInvalidInput &&
            OrbitMotion::AtTime(circle, 0, nan).status ==
                OrbitMotionStatus::kInvalidInput,
        "Nonfinite input accepted.");
  const auto overflow = OrbitMotion::AtTime(
      MakeOrbit(1, 0, 4), std::numeric_limits<double>::max(), 0);
  Check(overflow.status == OrbitMotionStatus::kNumericalError &&
            !overflow.sample && !overflow.kepler_result,
        "Phase overflow must be reported before solving.");
}
}  // namespace

int main() {
  try {
    CheckEllipse();
    CheckLimits();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
