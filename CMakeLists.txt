cmake_minimum_required(VERSION 3.16)
project(BouncyBouncy VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(BOUNCY_X11 "Build optional X11 interactive window" ON)
find_package(LibXml2 REQUIRED)
add_library(bouncy_core src/physics.cpp src/config.cpp)
target_include_directories(bouncy_core PUBLIC include)
target_link_libraries(bouncy_core PRIVATE LibXml2::LibXml2)
add_executable(BouncyBouncy src/main.cpp src/render.cpp src/encoder.cpp src/window.cpp)
target_link_libraries(BouncyBouncy PRIVATE bouncy_core)
if(BOUNCY_X11)
  find_package(X11 QUIET)
  if(X11_FOUND)
    target_compile_definitions(BouncyBouncy PRIVATE BOUNCY_X11=1)
    target_link_libraries(BouncyBouncy PRIVATE X11::X11)
  else()
    message(STATUS "X11 not found; headless export is still available")
  endif()
endif()
foreach(target bouncy_core BouncyBouncy)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()
configure_file(config/simulation.xml simulation.xml COPYONLY)
include(CTest)
if(BUILD_TESTING)
  add_executable(physics_tests tests/physics_tests.cpp)
  target_link_libraries(physics_tests PRIVATE bouncy_core)
  add_test(NAME physics COMMAND physics_tests)
endif()
if(BUILD_TESTING)
  add_test(NAME legacy_trajectory_regression
    COMMAND ${CMAKE_COMMAND}
      -DPROGRAM=$<TARGET_FILE:BouncyBouncy>
      -DREFERENCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/reference_ball.dat
      -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/regression_ball.dat
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/regression.cmake)
  find_program(FFMPEG_EXECUTABLE ffmpeg)
  find_program(FFPROBE_EXECUTABLE ffprobe)
  if(FFMPEG_EXECUTABLE AND FFPROBE_EXECUTABLE)
    add_test(NAME simultaneous_video_export
      COMMAND ${CMAKE_COMMAND}
        -DPROGRAM=$<TARGET_FILE:BouncyBouncy>
        -DFFPROBE=${FFPROBE_EXECUTABLE}
        -DOUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/video.cmake)
  endif()
endif()
