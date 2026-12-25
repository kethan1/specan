find_package(Qt6 6.8 REQUIRED COMPONENTS Gui ShaderTools Widgets)

# QRhiWidget is public, but the QRhi classes it hands out are only declared in private headers.
# Since Qt 6.10, those are a package of their own.
if (Qt6_VERSION VERSION_GREATER_EQUAL 6.10)
  set(QT_NO_PRIVATE_MODULE_WARNING ON)
  find_package(Qt6 REQUIRED COMPONENTS GuiPrivate)
endif()

add_library(specan-ui STATIC
  application.cpp
  canvas/palette.cpp
  canvas/shader_canvas.cpp
  canvas/spectrum_canvas.cpp
  canvas/waterfall_canvas.cpp
  main_window.cpp
  panels/band_panel.cpp
  panels/choice.cpp
  panels/display_panel.cpp
  panels/frequency_edit.cpp
  panels/gain_slider.cpp
  panels/range_list.cpp
  panels/range_panel.cpp
  panels/section.cpp
  plot/playback_bar.cpp
  plot/plot_overlay.cpp
  plot/plot_text.cpp
  plot/spectrum_plot.cpp
  plot/view_state.cpp
  plot/waterfall_plot.cpp
  receiver.hpp
  session.cpp
  settings.cpp
  settings_store.cpp
  theme/colors.cpp
  theme/control_style.cpp
  theme/icons.cpp
  theme/theme.cpp
)
add_library(specan::ui ALIAS specan-ui)
specan_configure_target(specan-ui)
set_target_properties(specan-ui PROPERTIES AUTOMOC ON)
target_link_libraries(specan-ui
  PUBLIC specan::display specan::recording Qt6::Widgets
  PRIVATE Qt6::GuiPrivate
)

qt_add_shaders(specan-ui specan-shaders
  PREFIX "/shaders"
  BASE shaders
  GLSL "300es,140,330"
  HLSL 50
  MSL 12
  FILES
    shaders/canvas.vert
    shaders/spectrum.frag
    shaders/waterfall.frag
)
