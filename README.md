# Hand Tracking Particles

Real-time hand tracking and particle effects using MediaPipe Hands, OpenCV, SDL2, and OpenGL.

## Features
- Low-latency camera capture and latest-frame processing
- MediaPipe Hands inference with GPU option and CPU fallback
- Smooth hand outline rendering (no landmark dots in normal mode)
- One Euro filtering and confidence-aware pose stabilization
- Gesture-driven effects and modular effect system
- Particle pooling for stable frame times
- On-screen overlay: FPS, inference time, render time, gesture, confidence

## Dependencies
- CMake 3.20+
- C++20 compiler (MSVC 2022 or clang-cl recommended)
- OpenCV 4.x
- SDL2
- OpenGL 3.3+
- GLEW
- MediaPipe Tasks (C++ hand landmarker)

## MediaPipe model
Download the hand landmarker model and place it in `assets/hand_landmarker.task` or pass `--model` on the command line.

## Build (Windows)
1) Install dependencies (OpenCV, SDL2, GLEW). vcpkg is recommended for these.
2) Build MediaPipe Tasks for C++ and locate the include folder and built libraries.
3) Configure and build by setting `MEDIAPIPE_INCLUDE_DIR` and `MEDIAPIPE_LIBS` in your CMake cache. Include all MediaPipe, Abseil, and Protobuf libraries required by your MediaPipe build. If you use vcpkg, set `CMAKE_TOOLCHAIN_FILE` to the vcpkg toolchain file.

## Run
From the build output directory:

```
hand_tracking_particles.exe --model assets/hand_landmarker.task --camera 0 --width 1280 --height 720 --fps 60
```

Optional flags:
- `--gpu` to request MediaPipe GPU delegate (requires GPU build)
- `--cpu` to force CPU
- `--novsync` to disable vsync

## Controls
- 1/2/3/4: switch active effect
- R: reset effects
- G: toggle debug view (landmarks)
- ESC: exit

## VS Code
Use the CMake Tools extension and set CMake cache variables for `MEDIAPIPE_INCLUDE_DIR` and `MEDIAPIPE_LIBS` in `.vscode/settings.json` or the CMake Tools UI.
