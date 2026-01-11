cmake_minimum_required(VERSION 3.20)
project(hand_tracking_particles LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(USE_MEDIAPIPE_GPU "Use MediaPipe GPU delegate if available" OFF)

find_package(OpenCV REQUIRED)
find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(Threads REQUIRED)

set(MEDIAPIPE_INCLUDE_DIR "" CACHE PATH "MediaPipe include directory (source root).")
set(MEDIAPIPE_GENERATED_INCLUDE_DIR "" CACHE PATH "MediaPipe generated include directory (bazel-out/.../bin).")
set(MEDIAPIPE_PROTOBUF_INCLUDE_DIR "" CACHE PATH "MediaPipe protobuf include directory (external/com_google_protobuf/src).")
set(MEDIAPIPE_ABSL_INCLUDE_DIR "" CACHE PATH "MediaPipe absl include directory (external/com_google_absl).")
set(MEDIAPIPE_GLOG_INCLUDE_DIR "" CACHE PATH "MediaPipe glog include directory (bazel-out/.../_virtual_includes/glog).")
set(MEDIAPIPE_TFLITE_INCLUDE_DIR "" CACHE PATH "MediaPipe TensorFlow Lite include directory (external/org_tensorflow).")
set(MEDIAPIPE_FLATBUFFERS_INCLUDE_DIR "" CACHE PATH "MediaPipe FlatBuffers include directory (external/flatbuffers/include).")
set(MEDIAPIPE_INCLUDE_DIRS "" CACHE STRING "MediaPipe include dirs (optional, semicolon-separated).")
set(MEDIAPIPE_LIBS "" CACHE STRING "MediaPipe libs to link, separated by semicolons")

if (MEDIAPIPE_INCLUDE_DIRS)
  set(MEDIAPIPE_INCLUDE_DIR_LIST ${MEDIAPIPE_INCLUDE_DIRS})
else()
  if (NOT MEDIAPIPE_INCLUDE_DIR)
    message(FATAL_ERROR "MEDIAPIPE_INCLUDE_DIR is not set. Point it at the MediaPipe source root." )
  endif()
  if (NOT MEDIAPIPE_GENERATED_INCLUDE_DIR)
    message(FATAL_ERROR "MEDIAPIPE_GENERATED_INCLUDE_DIR is not set. Point it at MediaPipe bazel-out/.../bin (for *.pb.h headers)." )
  endif()
  if (NOT MEDIAPIPE_PROTOBUF_INCLUDE_DIR)
    message(FATAL_ERROR "MEDIAPIPE_PROTOBUF_INCLUDE_DIR is not set. Point it at MediaPipe external/com_google_protobuf/src." )
  endif()
  if (NOT MEDIAPIPE_ABSL_INCLUDE_DIR)
    message(FATAL_ERROR "MEDIAPIPE_ABSL_INCLUDE_DIR is not set. Point it at MediaPipe external/com_google_absl." )
  endif()
  if (NOT MEDIAPIPE_GLOG_INCLUDE_DIR)
    message(FATAL_ERROR "MEDIAPIPE_GLOG_INCLUDE_DIR is not set. Point it at MediaPipe bazel-out/.../external/com_github_glog_glog_windows/_virtual_includes/glog." )
  endif()
  if (NOT MEDIAPIPE_TFLITE_INCLUDE_DIR)
    message(FATAL_ERROR "MEDIAPIPE_TFLITE_INCLUDE_DIR is not set. Point it at MediaPipe external/org_tensorflow." )
  endif()
  if (NOT MEDIAPIPE_FLATBUFFERS_INCLUDE_DIR)
    message(FATAL_ERROR "MEDIAPIPE_FLATBUFFERS_INCLUDE_DIR is not set. Point it at MediaPipe external/flatbuffers/include." )
  endif()
  set(MEDIAPIPE_INCLUDE_DIR_LIST
    ${MEDIAPIPE_GENERATED_INCLUDE_DIR}
    ${MEDIAPIPE_PROTOBUF_INCLUDE_DIR}
    ${MEDIAPIPE_ABSL_INCLUDE_DIR}
    ${MEDIAPIPE_GLOG_INCLUDE_DIR}
    ${MEDIAPIPE_TFLITE_INCLUDE_DIR}
    ${MEDIAPIPE_FLATBUFFERS_INCLUDE_DIR}
    ${MEDIAPIPE_INCLUDE_DIR}
  )
endif()
if (NOT MEDIAPIPE_LIBS)
  message(FATAL_ERROR "MEDIAPIPE_LIBS is not set. Provide all required MediaPipe, Abseil, and Protobuf libraries.")
endif()

add_executable(hand_tracking_particles
  src/main.cpp
  src/App.cpp
  src/Camera.cpp
  src/HandTracker.cpp
  src/HandSmoother.cpp
  src/GestureRecognizer.cpp
  src/Log.cpp
  src/Render/Renderer.cpp
  src/Render/Shader.cpp
  src/Effects/ParticleSystem.cpp
  src/Effects/FireEffect.cpp
  src/Effects/SparkBurstEffect.cpp
  src/Effects/TrailEffect.cpp
  src/Effects/ShapeDrawEffect.cpp
)

if (MEDIAPIPE_GENERATED_INCLUDE_DIR)
  file(GLOB_RECURSE MEDIAPIPE_PB_SRCS
    "${MEDIAPIPE_GENERATED_INCLUDE_DIR}/mediapipe/*.pb.cc"
  )
  file(GLOB_RECURSE PROTOBUF_PB_SRCS
    "${MEDIAPIPE_GENERATED_INCLUDE_DIR}/external/com_google_protobuf/src/google/protobuf/_virtual_imports/*.pb.cc"
  )
  target_sources(hand_tracking_particles PRIVATE
    ${MEDIAPIPE_PB_SRCS}
    ${PROTOBUF_PB_SRCS}
  )
endif()

target_include_directories(hand_tracking_particles BEFORE PRIVATE
  ${MEDIAPIPE_INCLUDE_DIR_LIST}
)
target_include_directories(hand_tracking_particles PRIVATE
  src
  ${OpenCV_INCLUDE_DIRS}
  ${SDL2_INCLUDE_DIRS}
)

target_link_libraries(hand_tracking_particles PRIVATE
  ${OpenCV_LIBS}
  SDL2::SDL2
  OpenGL::GL
  GLEW::GLEW
  Threads::Threads
  ${MEDIAPIPE_LIBS}
)

if (MSVC)
  target_link_options(hand_tracking_particles PRIVATE
    "/WHOLEARCHIVE:${CMAKE_BINARY_DIR}/mediapipe_objects.lib"
  )
endif()

target_compile_definitions(hand_tracking_particles PRIVATE
  SDL_MAIN_HANDLED
  GLOG_EXPORT=
  GLOG_DEPRECATED=
)

if (USE_MEDIAPIPE_GPU)
  target_compile_definitions(hand_tracking_particles PRIVATE USE_MEDIAPIPE_GPU=1)
else()
  target_compile_definitions(hand_tracking_particles PRIVATE MEDIAPIPE_DISABLE_GPU=1)
endif()

if (MSVC)
  target_compile_definitions(hand_tracking_particles PRIVATE
    _CRT_SECURE_NO_WARNINGS
    _USE_MATH_DEFINES
    NOMINMAX
  )
  target_compile_options(hand_tracking_particles PRIVATE /W4 /EHsc)
else()
  target_compile_options(hand_tracking_particles PRIVATE -Wall -Wextra -Wpedantic)
endif()
