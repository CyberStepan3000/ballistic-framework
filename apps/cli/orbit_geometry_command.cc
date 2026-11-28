#include "orbit_geometry_command.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "ballistic/astrodynamics/elements/orbit_builder.h"
#include "parse_number.h"

namespace ballistic::cli {
namespace {

using astrodynamics::OrbitBuildStatus;

// Defining GM and equatorial radius from WGS 84 (NGA).
constexpr double kEarthMuM3S2 = 3.986004418e14;
constexpr double kEarthRadiusM = 6'378'137;

constexpr std::string_view kHelp =
    "Usage: ballistic_cli orbit-geometry [orbital parameters] [body options]\n"
    "  --a-m, --p-m, --b-m, --rp-m, --ra-m  Lengths in metres\n"
    "  --e                                 Eccentricity in [0, 1)\n"
    "  --period-s                          Orbital period in seconds\n"
    "  --mu-m3-s2                          Custom central-body GM\n"
    "  --radius-m                          Spherical reference radius in "
    "metres\n"
    "Pairs: (a,e), (p,e), (rp,ra), (T,e), (a,p), (a,b), (rp,e), (ra,e).\n"
    "Extra orbit parameters are checked for consistency. Earth is the "
    "default.\n";

std::string_view StatusName(OrbitBuildStatus status) {
  switch (status) {
    case OrbitBuildStatus::kSuccess:
      return "success";
    case OrbitBuildStatus::kInsufficientInput:
      return "insufficient_input";
    case OrbitBuildStatus::kUnsupportedCombination:
      return "unsupported_combination";
    case OrbitBuildStatus::kInvalidInput:
      return "invalid_input";
    case OrbitBuildStatus::kConflictingInput:
      return "conflicting_input";
    case OrbitBuildStatus::kNumericalError:
      return "numerical_error";
  }
  return "unknown";
}

void PrintOrbit(const astrodynamics::Orbit& orbit) {
  const auto& geometry = orbit.geometry();
  std::cout << std::setprecision(std::numeric_limits<double>::max_digits10)
            << "status=success\n"
            << "body=" << orbit.body().name() << '\n'
            << "mu_m3_s2=" << orbit.body().mu_m3_s2() << '\n'
            << "a_m=" << geometry.semi_major_axis_m() << '\n'
            << "e=" << geometry.eccentricity() << '\n'
            << "p_m=" << geometry.semi_latus_rectum_m() << '\n'
            << "b_m=" << geometry.semi_minor_axis_m() << '\n'
            << "rp_m=" << geometry.periapsis_m() << '\n'
            << "ra_m=" << geometry.apoapsis_m() << '\n'
            << "period_s=" << orbit.period_s() << '\n'
            << "mean_motion_rad_s=" << orbit.mean_motion_rad_s() << '\n'
            << "specific_angular_momentum_m2_s="
            << orbit.specific_angular_momentum_m2_s() << '\n'
            << "specific_energy_m2_s2=" << orbit.specific_energy_m2_s2()
            << '\n';
  if (const auto radius = orbit.body().reference_radius_m()) {
    std::cout << "reference_radius_m=" << *radius << '\n'
              << "periapsis_altitude_m=" << orbit.periapsis_altitude_m().value()
              << '\n'
              << "apoapsis_altitude_m=" << orbit.apoapsis_altitude_m().value()
              << '\n';
    if (orbit.periapsis_at_or_below_reference_radius().value()) {
      std::cerr << "Warning: periapsis is at or below the reference sphere.\n";
    }
  }
}

}  // namespace

int RunOrbitGeometry(int argc, char* argv[]) {
  if (argc == 3 && std::string_view(argv[2]) == "--help") {
    std::cout << kHelp;
    return 0;
  }

  astrodynamics::OrbitInput input;
  std::optional<double> mu, radius;
  struct Option {
    std::string_view name;
    std::optional<double>* value;
  };
  const Option options[] = {{"--a-m", &input.semi_major_axis_m},
                            {"--e", &input.eccentricity},
                            {"--p-m", &input.semi_latus_rectum_m},
                            {"--b-m", &input.semi_minor_axis_m},
                            {"--rp-m", &input.periapsis_m},
                            {"--ra-m", &input.apoapsis_m},
                            {"--period-s", &input.period_s},
                            {"--mu-m3-s2", &mu},
                            {"--radius-m", &radius}};
  for (int i = 2; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    const auto option = std::ranges::find(options, arg, &Option::name);
    if (option == std::ranges::end(options)) {
      throw std::invalid_argument("Unknown option: " + std::string(arg));
    }
    if (option->value->has_value()) {
      throw std::invalid_argument("Duplicate option: " + std::string(arg));
    }
    if (i + 1 == argc) {
      throw std::invalid_argument("Expected a value after " + std::string(arg));
    }
    *option->value = ParseNumber<double>(arg, argv[++i]);
  }
  if (!mu && !radius) radius = kEarthRadiusM;
  const auto body = astrodynamics::CelestialBody::Create(
      mu ? "Custom" : "Earth", mu.value_or(kEarthMuM3S2), radius);
  if (!body) {
    throw std::invalid_argument(
        "Body GM and reference radius must be finite and positive.");
  }
  const auto result = astrodynamics::OrbitBuilder::Build(input, *body);
  if (!result.orbit) {
    std::cerr << "status=" << StatusName(result.status) << ' '
              << result.diagnostic << '\n';
    return result.status == OrbitBuildStatus::kNumericalError ? 1 : 2;
  }
  PrintOrbit(*result.orbit);
  return 0;
}

}  // namespace ballistic::cli
