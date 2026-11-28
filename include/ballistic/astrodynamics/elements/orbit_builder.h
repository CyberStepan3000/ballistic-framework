#ifndef BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_BUILDER_H_
#define BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_BUILDER_H_

#include <optional>
#include <string_view>

#include "ballistic/astrodynamics/elements/orbit.h"

namespace ballistic::astrodynamics {

// Absent fields use nullopt. A supplied eccentricity of zero is a circle.
struct OrbitInput {
  std::optional<double> semi_major_axis_m;
  std::optional<double> eccentricity;
  std::optional<double> semi_latus_rectum_m;
  std::optional<double> semi_minor_axis_m;
  std::optional<double> periapsis_m;
  std::optional<double> apoapsis_m;
  std::optional<double> period_s;
};

enum class OrbitBuildStatus {
  kSuccess,
  kInsufficientInput,
  kUnsupportedCombination,
  kInvalidInput,
  kConflictingInput,
  kNumericalError,
};

struct OrbitBuildResult {
  OrbitBuildStatus status;
  std::optional<Orbit> orbit;
  // English diagnostic with static storage duration. Empty on success.
  std::string_view diagnostic;
};

class OrbitBuilder {
 public:
  // Uses the first available pair in this order: (a,e), (p,e), (rp,ra),
  // (T,e), (a,p), (a,b), (rp,e), (ra,e). Checks every extra supplied field.
  static OrbitBuildResult Build(
      const OrbitInput& input, const CelestialBody& body,
      std::optional<OrbitOrientation> orientation = std::nullopt);
};

}  // namespace ballistic::astrodynamics

#endif  // BALLISTIC_ASTRODYNAMICS_ELEMENTS_ORBIT_BUILDER_H_
