# ${PROJECT_ROOT}/Plain/canvas/CMakeLists.txt
#
# OS-independent part of the canvas view: coordinate transform, grid layout and
# touch interpretation. Depends on the standard library only. Builds on its own
# (with tests), or as a part of a platform layer such as ../ios.

cmake_minimum_required(VERSION 3.16)
project(PlainCanvas CXX)

add_library(PlainCanvas STATIC
  src/PLACVSGrid.cpp
  src/PLACVSTransform.cpp
  src/PLACVSTouchTracker.cpp
)
target_compile_features(PlainCanvas PUBLIC cxx_std_20)
set_target_properties(PlainCanvas PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(PlainCanvas PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  enable_testing()
  include(FetchContent)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(googletest)

  add_executable(plain-canvas-test
    test/PLACVSGridTest.cpp
    test/PLACVSTransformTest.cpp
    test/PLACVSTouchTrackerTest.cpp
  )
  target_link_libraries(plain-canvas-test PRIVATE PlainCanvas gtest_main)
  target_compile_options(plain-canvas-test PRIVATE -Wall -Wextra)
  target_compile_options(PlainCanvas PRIVATE -Wall -Wextra)
  add_test(NAME plain-canvas-test COMMAND plain-canvas-test)
endif()
