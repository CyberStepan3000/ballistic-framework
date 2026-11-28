#include "ballistic/astrodynamics/conversions/anomaly_converter.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <optional>
#include <stdexcept>

namespace {

using ballistic::astrodynamics::AnomalyConverter;
using ballistic::astrodynamics::kepler::KeplerMethod;
using ballistic::numerics::root_finding::RootOptions;
using ballistic::numerics::root_finding::SolverStatus;
constexpr double kPi = std::numbers::pi;
constexpr double kTwoPi = 2 * kPi;

void Check(bool condition, const char* message) {
  if (!condition) throw std::runtime_error(message);
}

void CheckAngle(std::optional<double> actual, double reference,
                double tolerance = 1e-12) {
  Check(actual && *actual >= 0 && *actual < kTwoPi &&
            std::abs(std::remainder(*actual - reference, kTwoPi)) <= tolerance,
        "Wrong angle or normalization.");
}

void CheckAnalyticConversions() {
  constexpr double kEccentricity = 0.6;
  const double true_at_quadrature = std::atan2(0.8, -0.6);
  CheckAngle(AnomalyConverter::EccentricToTrue(kEccentricity, kPi / 2),
             true_at_quadrature);
  CheckAngle(
      AnomalyConverter::TrueToEccentric(kEccentricity, true_at_quadrature),
      kPi / 2);
  CheckAngle(AnomalyConverter::TrueToMean(kEccentricity, true_at_quadrature),
             kPi / 2 - kEccentricity);
  for (double angle : {0.0, kPi / 3, 2 * kPi / 3, kPi, 4 * kPi / 3, 5 * kPi / 3,
                       -0.4, kTwoPi, 8 * kTwoPi + 0.2}) {
    const double nu =
        AnomalyConverter::EccentricToTrue(kEccentricity, angle).value();
    const double e =
        AnomalyConverter::TrueToEccentric(kEccentricity, nu).value();
    CheckAngle(e, angle);
    CheckAngle(AnomalyConverter::TrueToMean(kEccentricity, nu),
               angle - kEccentricity * std::sin(angle));
    CheckAngle(AnomalyConverter::EccentricToMean(kEccentricity, angle),
               angle - kEccentricity * std::sin(angle));
    CheckAngle(AnomalyConverter::EccentricToTrue(kEccentricity, angle + kTwoPi),
               nu);
  }
  Check(AnomalyConverter::EccentricToMean(0, kTwoPi) == 0 &&
            AnomalyConverter::EccentricToTrue(0, -kPi) == kPi &&
            AnomalyConverter::TrueToMean(0, kTwoPi + 0.25) == 0.25,
        "Circular anomalies must differ only by normalization.");
  Check(AnomalyConverter::TrueToEccentric(std::nextafter(1.0, 0.0), kPi) == kPi,
        "Exact half-turn must be preserved near e=1.");
  const double e = std::nextafter(1.0, 0.0);
  const double eccentric =
      AnomalyConverter::TrueToEccentric(e, kPi / 2).value();
  CheckAngle(AnomalyConverter::EccentricToTrue(e, eccentric), kPi / 2);
  const double tiny = std::numeric_limits<double>::denorm_min();
  Check(AnomalyConverter::EccentricToTrue(0.6, tiny) == 2 * tiny,
        "Subnormal angle disappeared in the half-angle formula.");
}

void CheckKeplerConversions() {
  constexpr double kEccentricity = 0.6;
  const double mean = kPi / 2 - kEccentricity;
  const double nu = std::atan2(0.8, -0.6);
  const RootOptions options{
      .x_tolerance = 1e-13, .f_tolerance = 1e-13, .record_history = true};
  for (auto method : {KeplerMethod::kBisection, KeplerMethod::kGoldenSection,
                      KeplerMethod::kFixedPoint, KeplerMethod::kNewton}) {
    for (double m : {mean, mean + 3 * kTwoPi, -mean, kTwoPi - mean}) {
      const double direction = std::remainder(m, kTwoPi) < 0 ? -1 : 1;
      const auto eccentric =
          AnomalyConverter::MeanToEccentric(kEccentricity, m, method, options);
      const auto true_anomaly =
          AnomalyConverter::MeanToTrue(kEccentricity, m, method, options);
      Check(eccentric.kepler_result.status == SolverStatus::kConverged &&
                true_anomaly.kepler_result.status == SolverStatus::kConverged &&
                !eccentric.kepler_result.history.empty(),
            "Missing successful Kepler diagnostics.");
      CheckAngle(eccentric.angle_rad, direction * kPi / 2);
      CheckAngle(true_anomaly.angle_rad, direction * nu);
      CheckAngle(eccentric.kepler_result.root, kPi / 2);
    }
    const auto circle = AnomalyConverter::MeanToTrue(0, -kPi / 2, method);
    Check(circle.angle_rad == 3 * kPi / 2 &&
              circle.kepler_result.statistics.iterations == 0 &&
              circle.kepler_result.statistics.function_evaluations == 1,
          "Incorrect circular solution.");
  }
  const auto limited = AnomalyConverter::MeanToTrue(
      0.75, 0.8928, KeplerMethod::kFixedPoint, {.max_iterations = 1});
  Check(!limited.angle_rad &&
            limited.kepler_result.status == SolverStatus::kMaxIterations &&
            limited.kepler_result.root &&
            limited.kepler_result.statistics.iterations == 1,
        "Unconverged trial point became an angle.");

  // Independent high-precision root already checked in the Kepler suite.
  const double near_periapsis = 0.0034072645977199290;
  const auto reflected = AnomalyConverter::MeanToEccentric(
      0.999999, -1e-8, KeplerMethod::kNewton,
      {.x_tolerance = 1e-14, .f_tolerance = 1e-22});
  Check(reflected.kepler_result.status == SolverStatus::kConverged,
        "Reflected near-periapsis solve failed.");
  CheckAngle(reflected.angle_rad, -near_periapsis, 1e-14);
}

void CheckTimeConversions() {
  constexpr double kMeanMotion = 0.125;
  constexpr double kReference = 0.75;
  for (double elapsed : {-200.0, 0.0, 200.0}) {
    const auto mean =
        AnomalyConverter::MeanFromElapsedTime(elapsed, kMeanMotion, kReference);
    Check(mean == kReference + elapsed * kMeanMotion &&
              AnomalyConverter::ElapsedTimeFromMean(*mean, kMeanMotion,
                                                    kReference) == elapsed,
          "Lost elapsed time or an entire revolution.");
  }
  Check(AnomalyConverter::MeanFromElapsedTime(2, kMeanMotion) == 0.25 &&
            AnomalyConverter::ElapsedTimeFromMean(0.25, kMeanMotion) == 2,
        "Zero reference must work in both directions.");
  const double max = std::numeric_limits<double>::max();
  Check(AnomalyConverter::MeanFromElapsedTime(max, 2, -max) == max &&
            AnomalyConverter::ElapsedTimeFromMean(max, 2, -max) == max,
        "Avoidable overflow lost a representable result.");
}

void CheckPassageTimes() {
  const double nu = std::atan2(0.8, -0.6);  // E = pi/2 for e = 0.6.
  for (int turn : {-2, 0, 3}) {
    for (int sign : {-1, 1}) {
      const double mean = turn * kTwoPi + sign * (kPi / 2 - 0.6);
      const auto t = AnomalyConverter::PassageTimeFromTrue(
          0.6, turn * kTwoPi + sign * nu, 0.2, 100);
      Check(t && std::abs(*t - (100 + mean / 0.2)) < 1e-12,
            "Incorrect passage epoch or revolution.");
    }
  }
  Check(AnomalyConverter::PassageTimeFromTrue(0.99, 0, 1, 50) == 50 &&
            AnomalyConverter::PassageTimeFromTrue(0, -5, 0.5) == -10 &&
            !AnomalyConverter::PassageTimeFromTrue(1, 0, 1) &&
            !AnomalyConverter::PassageTimeFromTrue(0, 1, 0) &&
            !AnomalyConverter::PassageTimeFromTrue(
                0, std::numeric_limits<double>::max(), 0.1),
        "Invalid passage time at a limit.");
}

void CheckInvalidInputs() {
  const double inf = std::numeric_limits<double>::infinity();
  const double nan = std::numeric_limits<double>::quiet_NaN();
  for (double e : {-0.1, 1.0, inf, nan}) {
    const auto invalid =
        AnomalyConverter::MeanToEccentric(e, 0, KeplerMethod::kNewton);
    Check(!AnomalyConverter::EccentricToMean(e, 0) &&
              !AnomalyConverter::EccentricToTrue(e, 0) &&
              !AnomalyConverter::TrueToEccentric(e, 0) &&
              !AnomalyConverter::TrueToMean(e, 0) && !invalid.angle_rad &&
              invalid.kepler_result.status == SolverStatus::kInvalidInput,
          "Accepted invalid eccentricity.");
  }
  Check(!AnomalyConverter::TrueToMean(0.5, inf) &&
            !AnomalyConverter::MeanToTrue(0.5, nan, KeplerMethod::kNewton)
                 .angle_rad &&
            AnomalyConverter::MeanToEccentric(0, 0, KeplerMethod::kNewton,
                                              {.max_iterations = 0})
                    .kepler_result.status == SolverStatus::kInvalidInput,
        "Invalid angle or solver options accepted.");
  Check(!AnomalyConverter::MeanFromElapsedTime(inf, 1) &&
            !AnomalyConverter::MeanFromElapsedTime(1, 0) &&
            !AnomalyConverter::MeanFromElapsedTime(1, 1, nan) &&
            !AnomalyConverter::ElapsedTimeFromMean(1, -1) &&
            !AnomalyConverter::ElapsedTimeFromMean(1, inf) &&
            !AnomalyConverter::MeanFromElapsedTime(
                std::numeric_limits<double>::max(), 2) &&
            !AnomalyConverter::ElapsedTimeFromMean(
                std::numeric_limits<double>::max(), 0.5),
        "Invalid time input or overflow accepted.");
}

}  // namespace

int main() {
  try {
    CheckAnalyticConversions();
    CheckKeplerConversions();
    CheckTimeConversions();
    CheckPassageTimes();
    CheckInvalidInputs();
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
