cmake_minimum_required(VERSION 3.20)
project(BallisticFramework VERSION 0.2.1 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_library(ballistic_numerics STATIC
  src/numerics/root_finding/bracketing_solver.cc
  src/numerics/root_finding/point_solvers.cc
  src/numerics/root_finding/root_options.cc
)
target_include_directories(ballistic_numerics PUBLIC include)
target_compile_features(ballistic_numerics PUBLIC cxx_std_20)

add_library(ballistic_astrodynamics STATIC
  src/astrodynamics/conversions/anomaly_converter.cc
  src/astrodynamics/elements/orbit.cc
  src/astrodynamics/elements/orbit_builder.cc
  src/astrodynamics/elements/orbit_geometry.cc
  src/astrodynamics/kepler/kepler_equation.cc
  src/astrodynamics/kepler/kepler_solver.cc
  src/astrodynamics/motion/orbit_motion.cc
)
target_include_directories(ballistic_astrodynamics PUBLIC include)
target_link_libraries(ballistic_astrodynamics PUBLIC ballistic_numerics)

add_executable(ballistic_cli
  apps/cli/anomaly_command.cc
  apps/cli/kepler_command.cc
  apps/cli/kepler_options.cc
  apps/cli/main.cc
  apps/cli/menu.cc
  apps/cli/report.cc
  apps/cli/orbit_geometry_command.cc
  apps/cli/orbit_motion_command.cc
)
target_link_libraries(ballistic_cli PRIVATE ballistic_astrodynamics)
target_compile_definitions(ballistic_cli PRIVATE
  BALLISTIC_VERSION="${PROJECT_VERSION}"
)

include(CTest)
if(BUILD_TESTING)
  add_executable(root_options_test tests/numerics/root_options_test.cc)
  target_link_libraries(root_options_test PRIVATE ballistic_numerics)
  add_test(NAME numerics.root_options COMMAND root_options_test)

  add_executable(bracketing_solver_test tests/numerics/bracketing_solver_test.cc)
  target_link_libraries(bracketing_solver_test PRIVATE ballistic_numerics)
  add_test(NAME numerics.bracketing_solver COMMAND bracketing_solver_test)

  add_executable(point_solvers_test tests/numerics/point_solvers_test.cc)
  target_link_libraries(point_solvers_test PRIVATE ballistic_numerics)
  add_test(NAME numerics.point_solvers COMMAND point_solvers_test)

  add_executable(kepler_test tests/astrodynamics/kepler_test.cc)
  target_link_libraries(kepler_test PRIVATE ballistic_astrodynamics)
  add_test(NAME astrodynamics.kepler COMMAND kepler_test)
  add_executable(orbit_geometry_test tests/astrodynamics/orbit_geometry_test.cc)
  target_link_libraries(orbit_geometry_test PRIVATE ballistic_astrodynamics)
  add_test(NAME astrodynamics.orbit_geometry COMMAND orbit_geometry_test)
  add_executable(anomaly_converter_test tests/astrodynamics/anomaly_converter_test.cc)
  target_link_libraries(anomaly_converter_test PRIVATE ballistic_astrodynamics)
  add_test(NAME astrodynamics.anomaly_converter COMMAND anomaly_converter_test)
  add_executable(orbit_motion_test tests/astrodynamics/orbit_motion_test.cc)
  target_link_libraries(orbit_motion_test PRIVATE ballistic_astrodynamics)
  add_test(NAME astrodynamics.orbit_motion COMMAND orbit_motion_test)
  add_test(NAME cli.orbit_motion COMMAND "${CMAKE_COMMAND}"
    "-DCLI=$<TARGET_FILE:ballistic_cli>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli/orbit_motion.cmake"
  )
  add_test(NAME cli.orbit_geometry COMMAND "${CMAKE_COMMAND}"
    "-DCLI=$<TARGET_FILE:ballistic_cli>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli/orbit_geometry.cmake"
  )
  add_test(NAME cli.kepler COMMAND "${CMAKE_COMMAND}"
    "-DCLI=$<TARGET_FILE:ballistic_cli>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli/kepler.cmake"
  )

  foreach(scenario menu export anomaly)
    add_test(NAME cli.${scenario} COMMAND "${CMAKE_COMMAND}"
      "-DCLI=$<TARGET_FILE:ballistic_cli>"
      -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli/${scenario}.cmake"
    )
  endforeach()
  add_test(NAME cli.version COMMAND ballistic_cli --version)
  string(REPLACE "." "[.]" version_pattern "${PROJECT_VERSION}")
  set_tests_properties(cli.version PROPERTIES
    PASS_REGULAR_EXPRESSION "Ballistic Framework ${version_pattern}"
  )
endif()
