# SPDX-License-Identifier: GPL-3.0-only
find_program(SNOWAC_CARGO cargo REQUIRED)
find_package(X11 REQUIRED COMPONENTS Xfixes)
if(NOT EXISTS "${SNOWAC_CONTAINER}/examples/minecraft/prism_session.rs")
    message(FATAL_ERROR "Set SNOWAC_CONTAINER to the checkout with Prism support.")
endif()
if(NOT EXISTS "${SNOWAC_CONTAINER}/../SnowAC-Checker/Cargo.toml")
    message(FATAL_ERROR "The integrated Linux build requires SnowAC-Checker next to SnowAC-Container.")
endif()

# Compile with the build JDK. The JNI entry point opens the instance runtime
# after the supervisor releases the gate, without linking a host libjvm.
get_filename_component(snowac_javac "${Java_JAVAC_EXECUTABLE}" REALPATH)
get_filename_component(snowac_bin "${snowac_javac}" DIRECTORY)
find_path(SNOWAC_JNI_INCLUDE jni.h HINTS "${snowac_bin}/../include" "$ENV{JAVA_HOME}/include" REQUIRED)
add_executable(snowac-jni "${SNOWAC_CONTAINER}/examples/minecraft/launcher.c")
set_target_properties(snowac-jni PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF
    C_STANDARD 11 POSITION_INDEPENDENT_CODE ON SKIP_BUILD_RPATH ON INSTALL_RPATH "")
target_include_directories(snowac-jni PRIVATE "${SNOWAC_JNI_INCLUDE}" "${SNOWAC_JNI_INCLUDE}/linux")
target_compile_options(snowac-jni PRIVATE -fstack-protector-strong)
target_link_options(snowac-jni PRIVATE -pie -Wl,-z,relro,-z,now -Wl,-z,noexecstack)
target_link_libraries(snowac-jni PRIVATE Threads::Threads ${CMAKE_DL_LIBS})

add_executable(snowac-window "${SNOWAC_CONTAINER}/examples/minecraft/prism_window.cpp")
set_target_properties(snowac-window PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
target_link_libraries(snowac-window PRIVATE X11::X11 X11::Xfixes)

# Keep the installed supervisor restricted to Prism even if the executable is renamed.
# Cargo tracks changes to the external checkout, including include_str! inputs.
set(supervisor "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/snowac-container")
add_custom_target(snowac-supervisor
    COMMAND "${SNOWAC_CARGO}" build --locked --release --example minecraft --features prism-only
            --target-dir "${SNOWAC_CONTAINER}/target"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${SNOWAC_CONTAINER}/target/release/examples/minecraft" "${supervisor}"
    WORKING_DIRECTORY "${SNOWAC_CONTAINER}"
    BYPRODUCTS "${supervisor}"
    VERBATIM)
install(TARGETS snowac-jni snowac-window RUNTIME DESTINATION "${BINARY_DEST_DIR}" COMPONENT Runtime)
install(PROGRAMS "${supervisor}" DESTINATION "${BINARY_DEST_DIR}" COMPONENT Runtime)
