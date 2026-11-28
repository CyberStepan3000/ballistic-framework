#include "orbit_motion_command.h"

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>

#include "ballistic/astrodynamics/motion/orbit_motion.h"
#include "earth_defaults.h"
#include "kepler_options.h"
#include "parse_number.h"

namespace ballistic::cli {
namespace {

namespace astro = astrodynamics;
namespace rf = numerics::root_finding;

constexpr std::string_view kHelp =
    "Usage: ballistic_cli orbit-motion --a-m VALUE --e VALUE --elapsed-s "
    "VALUE\n"
    "       [--M0-rad RAD] [--mu-m3-s2 VALUE] [--method NAME]\n"
    "       [--x-tol RAD] [--f-tol RAD] [--max-iterations N]\n"
    "Report r in metres and Vr, Vn and V in metres per second.\n"
    "  --a-m           Semimajor axis in metres\n"
    "  --e             Eccentricity in [0, 1)\n"
    "  --elapsed-s     Signed seconds from the reference phase\n"
    "  --M0-rad        Mean anomaly at the reference moment (default 0)\n"
    "  --mu-m3-s2      Central-body GM (default Earth)\n"
    "  --method        bisection | golden-section | fixed-point | newton "
    "(default)\n";

}  // namespace

int RunOrbitMotion(int argc, char* argv[]) {
  if (argc == 3 && std::string_view(argv[2]) == "--help") {
    std::cout << kHelp;
    return 0;
  }

  std::optional<double> a, e, elapsed;
  double reference_mean = 0;
  double mu = kEarthMuM3S2;
  auto method = astro::kepler::KeplerMethod::kNewton;
  rf::RootOptions options;
  std::set<std::string_view> seen;
  for (int i = 2; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (!seen.insert(arg).second) {
      throw std::invalid_argument("Duplicate option: " + std::string(arg));
    }
    if (i + 1 >= argc) {
      throw std::invalid_argument("Expected a value after " + std::string(arg));
    }
    const std::string_view value(argv[++i]);
    if (arg == "--a-m") {
      a = ParseNumber<double>(arg, value);
    } else if (arg == "--e") {
      e = ParseNumber<double>(arg, value);
    } else if (arg == "--elapsed-s") {
      elapsed = ParseNumber<double>(arg, value);
    } else if (arg == "--M0-rad") {
      reference_mean = ParseNumber<double>(arg, value);
    } else if (arg == "--mu-m3-s2") {
      mu = ParseNumber<double>(arg, value);
    } else if (arg == "--method") {
      method = ParseKeplerMethod(value);
    } else if (arg == "--x-tol") {
      options.x_tolerance = ParseNumber<double>(arg, value);
    } else if (arg == "--f-tol") {
      options.f_tolerance = ParseNumber<double>(arg, value);
    } else if (arg == "--max-iterations") {
      options.max_iterations = ParseNumber<std::size_t>(arg, value);
    } else {
      throw std::invalid_argument("Unknown option: " + std::string(arg));
    }
  }
  if (!a || !e || !elapsed) {
    throw std::invalid_argument("Specify --a-m, --e and --elapsed-s.");
  }
  if (!(*a > 0 && std::isfinite(*a) && *e >= 0 && *e < 1 && mu > 0 &&
        std::isfinite(mu))) {
    throw std::invalid_argument(
        "Expected positive finite a and GM and e in [0, 1).");
  }
  const auto geometry =
      astro::OrbitGeometry::FromSemiMajorAxisAndEccentricity(*a, *e);
  const auto body =
      astro::CelestialBody::Create(mu == kEarthMuM3S2 ? "Earth" : "Custom", mu);
  const auto orbit =
      geometry && body ? astro::Orbit::Create(*geometry, *body) : std::nullopt;
  if (!orbit) {
    std::cerr
        << "status=numerical_error The orbit exceeds the numeric range.\n";
    return 1;
  }
  const auto result = astro::OrbitMotion::AtTime(
      *orbit, *elapsed, reference_mean, method, options);
  if (!result.sample) {
    if (result.status == astro::OrbitMotionStatus::kInvalidInput) {
      throw std::invalid_argument(
          "Expected finite times and angles and positive solver limits.");
    }
    if (result.status == astro::OrbitMotionStatus::kKeplerFailure) {
      std::cerr << "status=kepler_failure kepler_status="
                << KeplerStatusName(result.kepler_result->status) << '\n';
    } else {
      std::cerr << "status=numerical_error Motion exceeds the numeric range.\n";
    }
    return 1;
  }

  const auto& sample = *result.sample;
  std::cout << std::setprecision(std::numeric_limits<double>::max_digits10)
            << "status=success\n"
            << "r_m=" << sample.radius_m << '\n'
            << "Vr_m_s=" << sample.radial_velocity_m_s << '\n'
            << "Vn_m_s=" << sample.transverse_velocity_m_s << '\n'
            << "V_m_s=" << sample.speed_m_s << '\n';
  return 0;
}

}  // namespace ballistic::cli
