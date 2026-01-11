#pragma once

#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <GL/glew.h>
#include <SDL.h>
#include <opencv2/opencv.hpp>

#include "Camera.h"
#include "Effects/FireEffect.h"
#include "Effects/ShapeDrawEffect.h"
#include "Effects/SparkBurstEffect.h"
#include "Effects/TrailEffect.h"
#include "GestureRecognizer.h"
#include "HandSmoother.h"
#include "HandTracker.h"
#include "Render/Renderer.h"

struct AppConfig {
  int cameraIndex = 0;
  int width = 1280;
  int height = 720;
  int fps = 60;
  bool vsync = true;
  bool useGpu = false;
  std::string modelPath;
};

struct Stroke {
  std::vector<Vec2> points;
  Color color{};
  float thickness = 2.0f;
  float opacity = 0.9f;
  TrailEffect::BrushStyle style = TrailEffect::BrushStyle::Ink;
  bool eraser = false;
  bool blur = false;
};

struct CanvasLayer {
  std::vector<Stroke> strokes;
  std::vector<Stroke> redo;
};

class App {
public:
  bool Init(const AppConfig& config);
  void Run();
  void Shutdown();

private:
  void InferenceLoop();
  void UpdateEffects(float dt, const HandState& hand, const GestureState& gesture);
  void RenderFrame(float dt, const HandState& hand, const HandState& secondaryHand, const GestureState& gesture,
                   const cv::Mat& cameraFrame, float fps, float renderMs);

  AppConfig config_{};
  Camera camera_{};
  HandTracker tracker_{};
  HandSmoother smoother_{};
  HandSmoother secondarySmoother_{};
  GestureRecognizer gestures_{};
  Renderer renderer_{};

  FireEffect fireEffect_{};
  SparkBurstEffect sparkEffect_{};
  TrailEffect trailEffect_{};
  ShapeDrawEffect shapeEffect_{};

  std::array<EffectBase*, 4> effects_{};

  std::atomic<bool> running_{false};
  std::thread inferenceThread_;

  std::mutex stateMutex_;
  HandState latestHand_{};
  HandState latestHandSecondary_{};
  GestureState latestGesture_{};

  std::atomic<float> inferenceMs_{0.0f};

  bool debugView_ = false;
  int activeEffect_ = 0;
  int windowWidth_ = 0;
  int windowHeight_ = 0;
  int selectedColorIndex_ = 0;
  TrailEffect::BrushStyle selectedBrush_ = TrailEffect::BrushStyle::Ink;
  bool pinchWasActive_ = false;
  bool showHelp_ = true;
  bool showSettings_ = false;
  bool helpDismissed_ = false;
  double helpStartTime_ = 0.0;
  bool autoContrast_ = false;
  bool audioReactive_ = false;
  bool recording_ = false;
  bool screenshotRequested_ = false;
  double lastCommandTime_ = 0.0;
  int lastDigitPrimary_ = -1;
  int lastDigitSecondary_ = -1;
  double lastDigitTimePrimary_ = 0.0;
  double lastDigitTimeSecondary_ = 0.0;
  bool hasPrimaryHistory_ = false;
  bool hasSecondaryHistory_ = false;
  Vec2 lastPrimaryPalm_{};
  Vec2 lastSecondaryPalm_{};
  Handedness lastPrimaryHandedness_ = Handedness::Unknown;
  Handedness lastSecondaryHandedness_ = Handedness::Unknown;
  std::atomic<bool> perfMode_{false};
  int activeLayer_ = 0;
  float brushSize_ = 4.0f;
  float brushOpacity_ = 0.9f;
  bool eraserOn_ = false;
  bool blurOn_ = false;
  bool drawingStroke_ = false;
  Stroke currentStroke_{};
  std::array<CanvasLayer, 2> layers_{};
  bool mouseDown_ = false;
  bool mouseClick_ = false;
  Vec2 mousePos_{};
  SDL_AudioDeviceID audioDevice_ = 0;
  SDL_AudioFormat audioFormat_ = 0;
  int audioChannels_ = 0;
  std::atomic<float> audioLevel_{0.0f};
  cv::VideoWriter recorder_{};
  std::string recordingPath_{};
  int themeIndex_ = 0;

  SDL_Window* window_ = nullptr;
  SDL_GLContext glContext_ = nullptr;

  static void SDLAudioCallback(void* userdata, Uint8* stream, int len);
  bool InitAudio();
  void ShutdownAudio();
};
