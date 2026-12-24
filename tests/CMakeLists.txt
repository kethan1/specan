include(SpecanTests)

specan_add_tests(core-tests
  SOURCES
    core/band_plan_test.cpp
    core/frequency_text_test.cpp
    core/spectrum_layout_test.cpp
    core/spur_filter_test.cpp
    core/welch_test.cpp
    core/window_test.cpp
  LIBRARIES specan::core
)
