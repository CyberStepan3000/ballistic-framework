#include "orbit_geometry_command.h"

#include <algorithm>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "ballistic/astrodynamics/elements/orbit_builder.h"
#include "earth_defaults.h"
#include "parse_number.h"

namespace ballistic::cli {
namespace {

using astrodynamics::OrbitBuildStatus;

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

CommandResult DescribeOrbit(const astrodynamics::Orbit& orbit) {
  const auto& geometry = orbit.geometry();
  CommandResult report;
  report.fields = {
      {"status", "success"},
      {"body", orbit.body().name()},
      {"mu_m3_s2", Number(orbit.body().mu_m3_s2())},
      {"a_m", Number(geometry.semi_major_axis_m())},
      {"e", Number(geometry.eccentricity())},
      {"p_m", Number(geometry.semi_latus_rectum_m())},
      {"b_m", Number(geometry.semi_minor_axis_m())},
      {"rp_m", Number(geometry.periapsis_m())},
      {"ra_m", Number(geometry.apoapsis_m())},
      {"period_s", Number(orbit.period_s())},
      {"mean_motion_rad_s", Number(orbit.mean_motion_rad_s())},
      {"specific_angular_momentum_m2_s",
       Number(orbit.specific_angular_momentum_m2_s())},
      {"specific_energy_m2_s2", Number(orbit.specific_energy_m2_s2())}};
  if (const auto radius = orbit.body().reference_radius_m()) {
    report.fields.emplace_back("reference_radius_m", Number(*radius));
    report.fields.emplace_back("periapsis_altitude_m",
                               Number(*orbit.periapsis_altitude_m()));
    report.fields.emplace_back("apoapsis_altitude_m",
                               Number(*orbit.apoapsis_altitude_m()));
    if (*orbit.periapsis_at_or_below_reference_radius())
      std::cerr << "Warning: periapsis is at or below the reference sphere.\n";
  }
  return report;
}

}  // namespace

CommandResult RunOrbitGeometry(const Arguments& args) {
  if (args == Arguments{"--help"}) {
    std::cout << kHelp;
    return {};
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
  for (std::size_t i = 0; i < args.size(); ++i) {
    const std::string_view arg(args[i]);
    const auto option = std::ranges::find(options, arg, &Option::name);
    if (option == std::ranges::end(options)) {
      throw std::invalid_argument("Unknown option: " + std::string(arg));
    }
    if (option->value->has_value()) {
      throw std::invalid_argument("Duplicate option: " + std::string(arg));
    }
    if (i + 1 == args.size()) {
      throw std::invalid_argument("Expected a value after " + std::string(arg));
    }
    *option->value = ParseNumber<double>(arg, args[++i]);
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
    return {.exit_code =
                result.status == OrbitBuildStatus::kNumericalError ? 1 : 2};
  }
  return DescribeOrbit(*result.orbit);
}

}  // namespace ballistic::cli
