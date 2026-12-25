include(SpecanTests)

specan_add_tests(core-tests
  SOURCES
    core/band_plan_test.cpp
    core/bin_map_test.cpp
    core/frequency_text_test.cpp
    core/number_text_test.cpp
    core/segment_power_test.cpp
    core/spectrum_layout_test.cpp
    core/spur_filter_test.cpp
    core/welch_test.cpp
    core/window_test.cpp
    core/windowed_fft_test.cpp
  LIBRARIES specan::core
)

specan_add_tests(display-tests
  SOURCES
    display/column_reducer_test.cpp
    display/density_history_test.cpp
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

if (SPECAN_BUILD_GUI)
  specan_add_tests(ui-tests
    SOURCES
      ui/main_window_test.cpp
      ui/panel_test.cpp
      ui/session_test.cpp
      ui/settings_test.cpp
      ui/theme_test.cpp
      ui/view_state_test.cpp
    LIBRARIES specan::ui
    ENVIRONMENT QT_QPA_PLATFORM=offscreen
  )
  target_include_directories(ui-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

  # Qt only draws with Direct3D or Metal on a real desktop.
  if (UNIX AND NOT APPLE)
    set(DRAWING_PLATFORM QT_QPA_PLATFORM=offscreen)
  endif()
  specan_add_tests(drawing-tests
    SOURCES ui/plot_test.cpp
    LIBRARIES specan::ui
    ENVIRONMENT ${DRAWING_PLATFORM}
  )
endif()
