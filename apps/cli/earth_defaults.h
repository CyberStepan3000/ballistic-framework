#ifndef BALLISTIC_APPS_CLI_EARTH_DEFAULTS_H_
#define BALLISTIC_APPS_CLI_EARTH_DEFAULTS_H_

namespace ballistic::cli {

// Defining GM and equatorial radius from WGS 84 (NGA).
inline constexpr double kEarthMuM3S2 = 3.986004418e14;
inline constexpr double kEarthRadiusM = 6'378'137;

}  // namespace ballistic::cli

#endif  // BALLISTIC_APPS_CLI_EARTH_DEFAULTS_H_
