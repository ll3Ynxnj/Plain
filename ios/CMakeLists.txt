# ${PROJECT_ROOT}/Plain/ios/CMakeLists.txt
#
# Canvas view for iOS (UIKit + Metal). Included by ../CMakeLists.txt when
# CMAKE_SYSTEM_NAME is iOS.

cmake_minimum_required(VERSION 3.20)
project(PlainIOS CXX OBJCXX)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../canvas" canvas)

add_library(PlainIOS STATIC
  include/plain/ios/PLAIOSCanvasView.h
  src/PLAIOSCanvasView.mm
  src/PLAMTLCanvasRenderer.h
  src/PLAMTLCanvasRenderer.mm
)
target_compile_features(PlainIOS PRIVATE cxx_std_20)
target_compile_options(PlainIOS PRIVATE -fobjc-arc -Wall -Wextra)
target_include_directories(PlainIOS PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_link_libraries(PlainIOS PUBLIC
  PlainCanvas
  c++ # Apps written in Swift do not link it on their own
  "-framework UIKit"
  "-framework Metal"
  "-framework QuartzCore"
  "-framework CoreGraphics"
)

option(PLA_IOS_EXAMPLE "Build the example app for iOS (Xcode generator only)" OFF)
if(PLA_IOS_EXAMPLE)
  add_subdirectory(Example)
endif()
