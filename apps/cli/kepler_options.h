#ifndef BALLISTIC_APPS_CLI_KEPLER_OPTIONS_H_
#define BALLISTIC_APPS_CLI_KEPLER_OPTIONS_H_

#include <string_view>

#include "ballistic/astrodynamics/kepler/kepler_solver.h"

namespace ballistic::cli {

astrodynamics::kepler::KeplerMethod ParseKeplerMethod(std::string_view name);

std::string_view KeplerStatusName(numerics::root_finding::SolverStatus status);

}  // namespace ballistic::cli

#endif  // BALLISTIC_APPS_CLI_KEPLER_OPTIONS_H_
