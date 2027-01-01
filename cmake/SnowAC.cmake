# SPDX-License-Identifier: GPL-3.0-only
find_program(SNOWAC_CARGO cargo REQUIRED)
find_package(X11 REQUIRED COMPONENTS Xfixes)
if(NOT EXISTS "${SNOWAC_CONTAINER}/examples/minecraft/prism_session.rs")
    message(FATAL_ERROR "Set SNOWAC_CONTAINER to the checkout with Prism support.")
endif()

add_executable(snowac-window "${SNOWAC_CONTAINER}/examples/minecraft/prism_window.cpp")
set_target_properties(snowac-window PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_link_libraries(snowac-window PRIVATE X11::X11 X11::Xfixes)

# Cargo tracks changes to the external checkout, including include_str! inputs.
set(supervisor "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/snowac-container")
add_custom_target(snowac-supervisor
    COMMAND "${SNOWAC_CARGO}" build --locked --release --example minecraft
            --target-dir "${SNOWAC_CONTAINER}/target"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${SNOWAC_CONTAINER}/target/release/examples/minecraft" "${supervisor}"
    WORKING_DIRECTORY "${SNOWAC_CONTAINER}"
    BYPRODUCTS "${supervisor}"
    VERBATIM)
install(TARGETS snowac-window RUNTIME DESTINATION "${BINARY_DEST_DIR}" COMPONENT Runtime)
install(PROGRAMS "${supervisor}" DESTINATION "${BINARY_DEST_DIR}" COMPONENT Runtime)
