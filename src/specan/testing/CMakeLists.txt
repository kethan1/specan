# Signals, spectra and files for the tests of this library and of the programs built on it.
add_library(specan-testing INTERFACE)
add_library(specan::testing ALIAS specan-testing)
find_package(Threads REQUIRED)
target_link_libraries(specan-testing INTERFACE specan::core Threads::Threads)
