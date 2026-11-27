cmake_minimum_required(VERSION 3.20)
project(BallisticFramework VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_library(ballistic_numerics STATIC
  src/numerics/root_finding/bracketing_solver.cc
  src/numerics/root_finding/point_solvers.cc
  src/numerics/root_finding/root_options.cc
)
target_include_directories(ballistic_numerics PUBLIC include)
target_compile_features(ballistic_numerics PUBLIC cxx_std_20)

add_executable(ballistic_cli apps/cli/main.cc)
target_link_libraries(ballistic_cli PRIVATE ballistic_numerics)
set(ballistic_version "${PROJECT_VERSION}-dev")
target_compile_definitions(ballistic_cli PRIVATE
  BALLISTIC_VERSION="${ballistic_version}"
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

  add_test(NAME cli.version COMMAND ballistic_cli)
  string(REPLACE "." "[.]" version_pattern "${ballistic_version}")
  set_tests_properties(cli.version PROPERTIES
    PASS_REGULAR_EXPRESSION "Ballistic Framework ${version_pattern}"
  )
endif()
