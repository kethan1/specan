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

specan_add_tests(display-tests
  SOURCES
    display/column_reducer_test.cpp
    display/display_pipeline_test.cpp
    display/noise_floor_test.cpp
    display/peak_finder_test.cpp
    display/spectrum_axis_test.cpp
    display/trace_set_test.cpp
    display/waterfall_history_test.cpp
  LIBRARIES specan::display
)

specan_add_tests(recording-tests
  SOURCES
    recording/player_test.cpp
    recording/recorder_test.cpp
  LIBRARIES specan::recording
)
