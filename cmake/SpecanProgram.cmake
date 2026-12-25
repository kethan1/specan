include(GNUInstallDirs)

set(SPECAN_PACKAGING_DIR ${CMAKE_CURRENT_LIST_DIR}/../packaging)

# Adds the window of a program, and whatever a desktop needs to show it among its applications.
function(specan_add_program target)
  cmake_parse_arguments(PARSE_ARGV 1 PROGRAM "" "TITLE;COMMENT" "SOURCES;LIBRARIES")

  add_executable(${target} ${PROGRAM_SOURCES})
  specan_configure_target(${target})
  target_compile_definitions(${target} PRIVATE SPECAN_VERSION="${PROJECT_VERSION}")
  target_link_libraries(${target} PRIVATE ${PROGRAM_LIBRARIES} specan::ui)
  set_target_properties(${target} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_BUNDLE_NAME "${PROGRAM_TITLE}"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.kethan1.${target}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
  )
  install(TARGETS ${target} BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

  if (UNIX AND NOT APPLE)
    configure_file(${SPECAN_PACKAGING_DIR}/program.desktop.in ${target}.desktop @ONLY)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${target}.desktop
      DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES ${SPECAN_PACKAGING_DIR}/icon.svg
      DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
      RENAME ${target}.svg)
  endif()
endfunction()
