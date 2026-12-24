find_package(Catch2 3 REQUIRED)
include(Catch)

# Adds a program with the tests of some libraries and registers each of them with CTest.
function(specan_add_tests name)
  cmake_parse_arguments(PARSE_ARGV 1 TEST "" "" "SOURCES;LIBRARIES;ENVIRONMENT")
  add_executable(${name} ${TEST_SOURCES})
  specan_configure_target(${name})
  target_link_libraries(${name}
    PRIVATE ${TEST_LIBRARIES} specan::testing Catch2::Catch2WithMain)
  catch_discover_tests(${name} PROPERTIES ENVIRONMENT "${TEST_ENVIRONMENT}")
endfunction()
