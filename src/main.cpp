#include "App.h"

#include <cstdlib>
#include <cstring>

#include "Log.h"

namespace {

bool ParseInt(const char* arg, int& out) {
  if (!arg) return false;
  out = std::atoi(arg);
  return true;
}

}

int main(int argc, char** argv) {
  AppConfig config;
  config.modelPath = "assets/hand_landmarker.task";

  for (int i = 1; i < argc; ++i) {
    const char* arg = argv[i];
    if (std::strcmp(arg, "--model") == 0 && i + 1 < argc) {
      config.modelPath = argv[++i];
    } else if (std::strcmp(arg, "--gpu") == 0) {
      config.useGpu = true;
    } else if (std::strcmp(arg, "--cpu") == 0) {
      config.useGpu = false;
    } else if (std::strcmp(arg, "--camera") == 0 && i + 1 < argc) {
      ParseInt(argv[++i], config.cameraIndex);
    } else if (std::strcmp(arg, "--width") == 0 && i + 1 < argc) {
      ParseInt(argv[++i], config.width);
    } else if (std::strcmp(arg, "--height") == 0 && i + 1 < argc) {
      ParseInt(argv[++i], config.height);
    } else if (std::strcmp(arg, "--fps") == 0 && i + 1 < argc) {
      ParseInt(argv[++i], config.fps);
    } else if (std::strcmp(arg, "--novsync") == 0) {
      config.vsync = false;
    }
  }

  if (config.modelPath.empty()) {
    LOG_ERROR("No hand landmarker model specified");
    return 1;
  }

  App app;
  if (!app.Init(config)) {
    return 1;
  }

  app.Run();
  app.Shutdown();
  return 0;
}
