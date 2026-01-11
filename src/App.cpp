#include "App.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <vector>

#include "Log.h"

namespace {

double NowSeconds() {
  using clock = std::chrono::steady_clock;
  return std::chrono::duration<double>(clock::now().time_since_epoch()).count();
}

struct Rect {
  float x = 0.0f;
  float y = 0.0f;
  float w = 0.0f;
  float h = 0.0f;
};

bool InRect(const Rect& rect, float px, float py) {
  return px >= rect.x && px <= rect.x + rect.w && py >= rect.y && py <= rect.y + rect.h;
}

constexpr float kToolbarPadding = 10.0f;
constexpr float kSwatchSize = 22.0f;
constexpr float kSwatchGap = 8.0f;
constexpr float kBrushWidth = 62.0f;
constexpr float kBrushHeight = 24.0f;
constexpr float kBrushGap = 8.0f;
constexpr float kSettingsWidth = 56.0f;
constexpr float kSettingsHeight = 24.0f;
constexpr float kSettingsGap = 16.0f;
constexpr float kToolbarLabelScale = 1.4f;
constexpr float kToolbarSectionGap = 18.0f;
constexpr float kToolbarMargin = 12.0f;
constexpr float kToolbarY = 10.0f;

constexpr float kSettingsPanelWidth = 260.0f;
constexpr float kSettingsPanelPadding = 12.0f;
constexpr float kSettingsPanelRowGap = 8.0f;
constexpr float kSettingsPanelColGap = 10.0f;
constexpr float kSettingsButtonHeight = 22.0f;
constexpr int kSettingsPanelRows = 7;

float TextWidth(const char* text, float scale) {
  if (!text) {
    return 0.0f;
  }
  return static_cast<float>(std::strlen(text)) * 6.0f * scale;
}

struct ToolbarLayout {
  Rect toolbarRect{};
  Rect settingsRect{};
  float toolbarPadding = kToolbarPadding;
  float labelScale = kToolbarLabelScale;
  float swatchSize = kSwatchSize;
  float swatchGap = kSwatchGap;
  float brushWidth = kBrushWidth;
  float brushHeight = kBrushHeight;
  float brushGap = kBrushGap;
  float labelY = 0.0f;
  float swatchY = 0.0f;
  float brushY = 0.0f;
  float colorStartX = 0.0f;
  float brushLabelX = 0.0f;
  float brushStartX = 0.0f;
};

ToolbarLayout ComputeToolbarLayout(int windowWidth, const Rect& cameraRect, bool hasCameraPreview,
                                   size_t paletteSize, size_t brushCount) {
  ToolbarLayout layout{};
  const float labelHeight = 8.0f * layout.labelScale;
  const float rowHeight = std::max({layout.swatchSize, layout.brushHeight, labelHeight});
  const float toolbarHeight = rowHeight + layout.toolbarPadding * 2.0f;
  const float colorLabelWidth = TextWidth("COLOR", layout.labelScale) + 8.0f;
  const float brushLabelWidth = TextWidth("BRUSH", layout.labelScale) + 8.0f;
  const float colorsWidth = static_cast<float>(paletteSize) * layout.swatchSize +
                            static_cast<float>(std::max<size_t>(paletteSize, 1) - 1) * layout.swatchGap;
  const float brushesWidth = static_cast<float>(brushCount) * layout.brushWidth +
                             static_cast<float>(std::max<size_t>(brushCount, 1) - 1) * layout.brushGap;
  const float toolbarWidth = layout.toolbarPadding * 2.0f + colorLabelWidth + colorsWidth + kToolbarSectionGap +
                             brushLabelWidth + brushesWidth + kSettingsGap + kSettingsWidth;
  float toolbarX = std::max(kToolbarMargin, (windowWidth - toolbarWidth) * 0.5f);
  const float toolbarY = kToolbarY;
  if (hasCameraPreview && toolbarX + toolbarWidth > cameraRect.x - kToolbarMargin) {
    toolbarX = std::max(kToolbarMargin, cameraRect.x - toolbarWidth - kToolbarMargin);
  }

  layout.toolbarRect = {toolbarX, toolbarY, toolbarWidth, toolbarHeight};
  layout.labelY = toolbarY + (toolbarHeight - labelHeight) * 0.5f;
  layout.swatchY = toolbarY + (toolbarHeight - layout.swatchSize) * 0.5f;
  layout.brushY = toolbarY + (toolbarHeight - layout.brushHeight) * 0.5f;
  layout.colorStartX = toolbarX + layout.toolbarPadding + colorLabelWidth;
  layout.brushLabelX = layout.colorStartX + colorsWidth + kToolbarSectionGap;
  layout.brushStartX = layout.brushLabelX + brushLabelWidth;

  const float settingsX = layout.brushStartX + brushesWidth + kSettingsGap;
  const float settingsY = toolbarY + (toolbarHeight - kSettingsHeight) * 0.5f;
  layout.settingsRect = {settingsX, settingsY, kSettingsWidth, kSettingsHeight};
  return layout;
}

Rect ComputeSettingsPanelRect(const ToolbarLayout& layout) {
  const float panelHeight = kSettingsPanelPadding * 2.0f +
                            kSettingsPanelRows * kSettingsButtonHeight +
                            (kSettingsPanelRows - 1) * kSettingsPanelRowGap;
  const float panelX = layout.settingsRect.x + layout.settingsRect.w - kSettingsPanelWidth;
  const float panelY = layout.toolbarRect.y + layout.toolbarRect.h + 8.0f;
  return {panelX, panelY, kSettingsPanelWidth, panelHeight};
}

Rect ComputeCameraRect(const cv::Mat& cameraFrame, int windowWidth, int windowHeight, bool& hasPreview) {
  Rect cameraRect{};
  hasPreview = false;
  if (cameraFrame.empty()) {
    return cameraRect;
  }

  const float margin = 16.0f;
  const float maxWidth = std::min(windowWidth * 0.28f, 320.0f);
  const float maxHeight = windowHeight * 0.28f;
  const float aspect = (cameraFrame.cols > 0)
                           ? (static_cast<float>(cameraFrame.rows) / static_cast<float>(cameraFrame.cols))
                           : (9.0f / 16.0f);
  float previewWidth = std::min(maxWidth, windowWidth - margin * 2.0f);
  float previewHeight = previewWidth * aspect;
  if (previewHeight > maxHeight) {
    previewHeight = maxHeight;
    previewWidth = previewHeight / aspect;
  }
  previewWidth = std::max(120.0f, previewWidth);
  previewHeight = std::max(80.0f, previewHeight);
  const float previewX = std::max(margin, windowWidth - margin - previewWidth);
  const float previewY = margin;
  cameraRect = {previewX, previewY, previewWidth, previewHeight};
  hasPreview = true;
  return cameraRect;
}

std::string TimestampString() {
  const auto now = std::chrono::system_clock::now();
  const auto nowTime = std::chrono::system_clock::to_time_t(now);
  std::tm localTime{};
  localtime_s(&localTime, &nowTime);
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;

  std::ostringstream oss;
  oss << std::put_time(&localTime, "%Y%m%d_%H%M%S")
      << '_' << std::setw(3) << std::setfill('0') << ms;
  return oss.str();
}

std::string MakeExportPath(const char* prefix, const char* extension) {
  std::filesystem::path exportDir("exports");
  std::error_code ec;
  std::filesystem::create_directories(exportDir, ec);
  std::ostringstream name;
  name << prefix << '_' << TimestampString() << '.' << extension;
  return (exportDir / name.str()).string();
}

bool CaptureFrameBgr(cv::Mat& outFrame, int width, int height) {
  if (width <= 0 || height <= 0) {
    return false;
  }

  cv::Mat rgba(height, width, CV_8UC4);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data);

  cv::Mat flipped;
  cv::flip(rgba, flipped, 0);
  cv::cvtColor(flipped, outFrame, cv::COLOR_RGBA2BGR);
  return true;
}

float FingerExtension(const std::array<Vec2, 21>& lm, int tip, int mcp, float palmSize) {
  const float d = Length(lm[tip] - lm[mcp]);
  return (palmSize > 1e-5f) ? d / palmSize : 0.0f;
}

int CountExtendedFingers(const HandState& hand) {
  if (!hand.detected) {
    return -1;
  }

  const auto& lm = hand.landmarks2D;
  const float palmSize = std::max(Length(lm[0] - lm[9]), 1e-4f);
  const float thumbExt = FingerExtension(lm, 4, 2, palmSize);
  const float indexExt = FingerExtension(lm, 8, 5, palmSize);
  const float middleExt = FingerExtension(lm, 12, 9, palmSize);
  const float ringExt = FingerExtension(lm, 16, 13, palmSize);
  const float pinkyExt = FingerExtension(lm, 20, 17, palmSize);

  int count = 0;
  count += (thumbExt > 0.6f) ? 1 : 0;
  count += (indexExt > 0.75f) ? 1 : 0;
  count += (middleExt > 0.75f) ? 1 : 0;
  count += (ringExt > 0.7f) ? 1 : 0;
  count += (pinkyExt > 0.7f) ? 1 : 0;
  return count;
}

struct Theme {
  const char* name = "NEON";
  std::array<Color, 6> palette{};
  Color panel{};
  Color panelShadow{};
  Color panelBorder{};
  Color accent{};
  Color accentSoft{};
  Color text{};
  Color textMuted{};
};

const std::array<Theme, 3> kThemes = {{
  {
    "NEON",
    {{
      {0.22f, 0.95f, 0.58f, 0.95f},
      {0.25f, 0.7f, 1.0f, 0.95f},
      {1.0f, 0.55f, 0.25f, 0.95f},
      {1.0f, 0.35f, 0.75f, 0.95f},
      {0.95f, 0.95f, 0.95f, 0.95f},
      {0.98f, 0.9f, 0.2f, 0.95f}
    }},
    {0.05f, 0.06f, 0.08f, 0.7f},
    {0.0f, 0.0f, 0.0f, 0.25f},
    {0.18f, 0.2f, 0.25f, 0.9f},
    {0.25f, 0.9f, 0.65f, 0.9f},
    {0.6f, 0.85f, 1.0f, 0.8f},
    {0.92f, 0.94f, 0.96f, 0.95f},
    {0.75f, 0.78f, 0.85f, 0.9f}
  },
  {
    "MONO",
    {{
      {0.9f, 0.9f, 0.9f, 0.95f},
      {0.75f, 0.75f, 0.75f, 0.95f},
      {0.6f, 0.6f, 0.6f, 0.95f},
      {0.45f, 0.45f, 0.45f, 0.95f},
      {1.0f, 1.0f, 1.0f, 0.95f},
      {0.3f, 0.3f, 0.3f, 0.95f}
    }},
    {0.06f, 0.06f, 0.07f, 0.7f},
    {0.0f, 0.0f, 0.0f, 0.2f},
    {0.22f, 0.22f, 0.25f, 0.9f},
    {0.9f, 0.9f, 0.9f, 0.9f},
    {0.75f, 0.75f, 0.8f, 0.8f},
    {0.95f, 0.95f, 0.96f, 0.95f},
    {0.75f, 0.75f, 0.78f, 0.9f}
  },
  {
    "EMBER",
    {{
      {1.0f, 0.55f, 0.2f, 0.95f},
      {0.95f, 0.35f, 0.15f, 0.95f},
      {0.9f, 0.2f, 0.35f, 0.95f},
      {1.0f, 0.75f, 0.25f, 0.95f},
      {0.95f, 0.95f, 0.9f, 0.95f},
      {0.6f, 0.2f, 0.1f, 0.95f}
    }},
    {0.07f, 0.05f, 0.04f, 0.7f},
    {0.0f, 0.0f, 0.0f, 0.25f},
    {0.3f, 0.18f, 0.12f, 0.9f},
    {0.95f, 0.55f, 0.2f, 0.9f},
    {0.9f, 0.7f, 0.4f, 0.8f},
    {0.95f, 0.92f, 0.9f, 0.95f},
    {0.82f, 0.75f, 0.7f, 0.9f}
  }
}};

int ClampIndex(int value, int maxValue) {
  return std::max(0, std::min(value, maxValue));
}

const std::array<const char*, 3> kBrushLabels = {{
  "INK",
  "GLOW",
  "DOTS"
}};

void StabilizeHands(HandState& primary, HandState& secondary,
                    bool& hasPrimaryHistory, bool& hasSecondaryHistory,
                    Vec2& lastPrimaryPalm, Vec2& lastSecondaryPalm,
                    Handedness& lastPrimaryHandedness, Handedness& lastSecondaryHandedness) {
  if (!primary.detected && secondary.detected) {
    std::swap(primary, secondary);
  }

  if (primary.detected && secondary.detected) {
    auto cost = [](const HandState& current, const Vec2& last, bool hasLast, Handedness lastHandedness) {
      float c = hasLast ? Length(current.palmCenter - last) : 0.0f;
      if (lastHandedness != Handedness::Unknown && current.handedness != Handedness::Unknown &&
          current.handedness != lastHandedness) {
        c += 0.35f;
      }
      return c;
    };

    const float keepCost = cost(primary, lastPrimaryPalm, hasPrimaryHistory, lastPrimaryHandedness) +
                           cost(secondary, lastSecondaryPalm, hasSecondaryHistory, lastSecondaryHandedness);
    const float swapCost = cost(secondary, lastPrimaryPalm, hasPrimaryHistory, lastPrimaryHandedness) +
                           cost(primary, lastSecondaryPalm, hasSecondaryHistory, lastSecondaryHandedness);

    if (swapCost + 0.02f < keepCost) {
      std::swap(primary, secondary);
    }
  }

  if (primary.detected) {
    lastPrimaryPalm = primary.palmCenter;
    lastPrimaryHandedness = primary.handedness;
    hasPrimaryHistory = true;
  } else {
    hasPrimaryHistory = false;
  }

  if (secondary.detected) {
    lastSecondaryPalm = secondary.palmCenter;
    lastSecondaryHandedness = secondary.handedness;
    hasSecondaryHistory = true;
  } else {
    hasSecondaryHistory = false;
  }
}

const int kHandConnections[][2] = {
  {0, 1}, {1, 2}, {2, 3}, {3, 4},
  {0, 5}, {5, 6}, {6, 7}, {7, 8},
  {0, 9}, {9, 10}, {10, 11}, {11, 12},
  {0, 13}, {13, 14}, {14, 15}, {15, 16},
  {0, 17}, {17, 18}, {18, 19}, {19, 20},
  {5, 9}, {9, 13}, {13, 17}, {5, 17}
};

void DrawHandSkeleton(Renderer& renderer, const HandState& hand, const Color& lineColor, const Color& pointColor,
                      float lineWidth, float pointSize) {
  if (!hand.detected) {
    return;
  }

  const float speed = Length(hand.palmVelocity);
  const float widthBoost = Clamp(speed * 0.18f, 0.0f, 1.2f);
  const float glowWidth = lineWidth * 2.3f + widthBoost;
  const float baseWidth = lineWidth + widthBoost * 0.6f;
  const Color glowLine{lineColor.r, lineColor.g, lineColor.b, lineColor.a * 0.28f};

  for (const auto& link : kHandConnections) {
    renderer.DrawLineSegment(hand.landmarks2D[link[0]], hand.landmarks2D[link[1]], glowLine, glowWidth);
    renderer.DrawLineSegment(hand.landmarks2D[link[0]], hand.landmarks2D[link[1]], lineColor, baseWidth);
  }

  const Color glow{pointColor.r, pointColor.g, pointColor.b, pointColor.a * 0.35f};
  renderer.DrawPoints(hand.landmarks2D.data(), 21, glow, pointSize * 1.8f);
  renderer.DrawPoints(hand.landmarks2D.data(), 21, pointColor, pointSize);

  Vec2 tips[5] = {
    hand.landmarks2D[4],
    hand.landmarks2D[8],
    hand.landmarks2D[12],
    hand.landmarks2D[16],
    hand.landmarks2D[20]
  };
  renderer.DrawPoints(tips, 5, Color{1.0f, 1.0f, 1.0f, pointColor.a}, pointSize * 1.4f);
}

void DrawHandLabel(Renderer& renderer, const HandState& hand, const char* label, const Color& color,
                   float scale, int width, int height) {
  if (!hand.detected || label == nullptr || label[0] == '\0') {
    return;
  }

  float x = hand.palmCenter.x * static_cast<float>(width) + 12.0f;
  float y = hand.palmCenter.y * static_cast<float>(height) - 18.0f;
  x = Clamp(x, 8.0f, static_cast<float>(width) - 140.0f);
  y = Clamp(y, 8.0f, static_cast<float>(height) - 40.0f);
  renderer.DrawText(x, y, scale, color, label);
}

void ClearCanvas(std::array<CanvasLayer, 2>& layers) {
  for (auto& layer : layers) {
    layer.strokes.clear();
    layer.redo.clear();
  }
}

bool UndoLayer(CanvasLayer& layer) {
  if (layer.strokes.empty()) {
    return false;
  }
  layer.redo.push_back(layer.strokes.back());
  layer.strokes.pop_back();
  return true;
}

bool RedoLayer(CanvasLayer& layer) {
  if (layer.redo.empty()) {
    return false;
  }
  layer.strokes.push_back(layer.redo.back());
  layer.redo.pop_back();
  return true;
}

void RenderStroke(Renderer& renderer, const Stroke& stroke) {
  if (stroke.points.size() < 2) {
    return;
  }

  Color color = stroke.color;
  color.a *= stroke.opacity;
  float thickness = stroke.thickness;

  if (stroke.eraser) {
    color = Color{0.0f, 0.0f, 0.0f, 1.0f * stroke.opacity};
  } else if (stroke.blur) {
    color.a *= 0.35f;
    thickness *= 2.0f;
  }

  if (stroke.style == TrailEffect::BrushStyle::Dots) {
    for (const auto& p : stroke.points) {
      renderer.DrawPoints(&p, 1, color, thickness * 1.2f);
    }
    return;
  }

  if (stroke.style == TrailEffect::BrushStyle::Glow) {
    Color glow{color.r, color.g, color.b, color.a * 0.35f};
    for (size_t i = 0; i + 1 < stroke.points.size(); ++i) {
      renderer.DrawLineSegment(stroke.points[i], stroke.points[i + 1], glow, thickness * 2.2f);
    }
  }

  for (size_t i = 0; i + 1 < stroke.points.size(); ++i) {
    renderer.DrawLineSegment(stroke.points[i], stroke.points[i + 1], color, thickness);
  }
}

}

bool App::Init(const AppConfig& config) {
  config_ = config;
  effects_ = {&fireEffect_, &sparkEffect_, &trailEffect_, &shapeEffect_};

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_AUDIO) != 0) {
    LOG_ERROR("SDL init failed: %s", SDL_GetError());
    return false;
  }

  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);

  window_ = SDL_CreateWindow(
      "Hand Tracking Particles",
      SDL_WINDOWPOS_CENTERED,
      SDL_WINDOWPOS_CENTERED,
      config_.width,
      config_.height,
      SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

  if (!window_) {
    LOG_ERROR("Failed to create SDL window: %s", SDL_GetError());
    return false;
  }

  glContext_ = SDL_GL_CreateContext(window_);
  if (!glContext_) {
    LOG_ERROR("Failed to create GL context: %s", SDL_GetError());
    return false;
  }

  SDL_GL_MakeCurrent(window_, glContext_);
  SDL_GL_SetSwapInterval(config_.vsync ? 1 : 0);

  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK) {
    LOG_ERROR("Failed to init GLEW");
    return false;
  }

  SDL_GetWindowSize(window_, &windowWidth_, &windowHeight_);
  if (!renderer_.Init(windowWidth_, windowHeight_)) {
    LOG_ERROR("Renderer init failed");
    return false;
  }

  if (!camera_.Start(config_.cameraIndex, config_.width, config_.height, config_.fps)) {
    bool started = false;
    for (int i = 0; i < 4; ++i) {
      if (i == config_.cameraIndex) {
        continue;
      }
      if (camera_.Start(i, config_.width, config_.height, config_.fps)) {
        LOG_WARN("Camera index %d failed, using camera index %d instead.", config_.cameraIndex, i);
        started = true;
        break;
      }
    }
    if (!started) {
      return false;
    }
  }

  if (!std::filesystem::exists(config_.modelPath)) {
    LOG_ERROR("Model file not found: %s", config_.modelPath.c_str());
    return false;
  }

  HandTracker::Config trackerConfig;
  trackerConfig.modelPath = config_.modelPath;
  trackerConfig.useGpu = config_.useGpu;
  trackerConfig.maxHands = 2;
  trackerConfig.minDetectionConfidence = 0.5f;
  trackerConfig.minPresenceConfidence = 0.5f;
  trackerConfig.minTrackingConfidence = 0.5f;

  if (!tracker_.Init(trackerConfig)) {
    LOG_ERROR("HandTracker init failed");
    return false;
  }

  InitAudio();
  helpStartTime_ = NowSeconds();
  running_.store(true);
  inferenceThread_ = std::thread(&App::InferenceLoop, this);
  return true;
}

void App::Shutdown() {
  running_.store(false);
  if (inferenceThread_.joinable()) {
    inferenceThread_.join();
  }
  camera_.Stop();
  if (recorder_.isOpened()) {
    recorder_.release();
  }
  ShutdownAudio();
  renderer_.Shutdown();

  if (glContext_) {
    SDL_GL_DeleteContext(glContext_);
    glContext_ = nullptr;
  }
  if (window_) {
    SDL_DestroyWindow(window_);
    window_ = nullptr;
  }
  SDL_Quit();
}

bool App::InitAudio() {
  SDL_AudioSpec desired{};
  SDL_AudioSpec obtained{};
  desired.freq = 48000;
  desired.format = AUDIO_F32SYS;
  desired.channels = 1;
  desired.samples = 1024;
  desired.callback = &App::SDLAudioCallback;
  desired.userdata = this;
  audioDevice_ = SDL_OpenAudioDevice(nullptr, SDL_TRUE, &desired, &obtained, SDL_AUDIO_ALLOW_FORMAT_CHANGE);
  if (audioDevice_ == 0) {
    LOG_WARN("Audio capture init failed: %s", SDL_GetError());
    return false;
  }
  audioFormat_ = obtained.format;
  audioChannels_ = obtained.channels;
  SDL_PauseAudioDevice(audioDevice_, 0);
  return true;
}

void App::ShutdownAudio() {
  if (audioDevice_ != 0) {
    SDL_CloseAudioDevice(audioDevice_);
    audioDevice_ = 0;
  }
}

void App::SDLAudioCallback(void* userdata, Uint8* stream, int len) {
  App* app = static_cast<App*>(userdata);
  if (!app || len <= 0) {
    return;
  }

  float sum = 0.0f;
  int count = 0;

  if (app->audioFormat_ == AUDIO_F32SYS) {
    const float* samples = reinterpret_cast<const float*>(stream);
    const int sampleCount = len / static_cast<int>(sizeof(float));
    const int channels = std::max(1, app->audioChannels_);
    for (int i = 0; i + channels - 1 < sampleCount; i += channels) {
      const float s = samples[i];
      sum += s * s;
      ++count;
    }
  } else if (app->audioFormat_ == AUDIO_S16SYS) {
    const int16_t* samples = reinterpret_cast<const int16_t*>(stream);
    const int sampleCount = len / static_cast<int>(sizeof(int16_t));
    const int channels = std::max(1, app->audioChannels_);
    for (int i = 0; i + channels - 1 < sampleCount; i += channels) {
      const float s = static_cast<float>(samples[i]) / 32768.0f;
      sum += s * s;
      ++count;
    }
  }

  float level = 0.0f;
  if (count > 0) {
    level = std::sqrt(sum / static_cast<float>(count));
  }
  app->audioLevel_.store(Clamp(level * 2.0f, 0.0f, 1.0f));
}

void App::InferenceLoop() {
  cv::Mat frame;
  cv::Mat inferenceFrame;
  cv::Mat contrastFrame;
  double timestamp = 0.0;
  double lastTimestamp = 0.0;

  while (running_.load()) {
    if (!camera_.GetLatestFrame(frame, timestamp)) {
      SDL_Delay(1);
      continue;
    }
    if (timestamp == lastTimestamp) {
      SDL_Delay(1);
      continue;
    }
    lastTimestamp = timestamp;

    const auto t0 = std::chrono::steady_clock::now();
    const bool perf = perfMode_.load();
    cv::Mat* inputFrame = &frame;
    if (perf && frame.cols > 640) {
      const float scale = 640.0f / static_cast<float>(frame.cols);
      const int targetWidth = static_cast<int>(frame.cols * scale);
      const int targetHeight = std::max(1, static_cast<int>(frame.rows * scale));
      cv::resize(frame, inferenceFrame, cv::Size(targetWidth, targetHeight), 0.0, 0.0, cv::INTER_AREA);
      inputFrame = &inferenceFrame;
    }

    if (autoContrast_) {
      cv::cvtColor(*inputFrame, contrastFrame, cv::COLOR_BGR2YCrCb);
      std::vector<cv::Mat> channels;
      cv::split(contrastFrame, channels);
      if (!channels.empty()) {
        cv::equalizeHist(channels[0], channels[0]);
      }
      cv::merge(channels, contrastFrame);
      cv::cvtColor(contrastFrame, contrastFrame, cv::COLOR_YCrCb2BGR);
      inputFrame = &contrastFrame;
    }

    HandState rawSecondary;
    HandState raw = tracker_.Process(*inputFrame, timestamp, &rawSecondary);
    HandState smooth = smoother_.Update(raw, timestamp);
    HandState smoothSecondary = secondarySmoother_.Update(rawSecondary, timestamp);
    StabilizeHands(smooth, smoothSecondary, hasPrimaryHistory_, hasSecondaryHistory_, lastPrimaryPalm_, lastSecondaryPalm_,
                   lastPrimaryHandedness_, lastSecondaryHandedness_);
    GestureState gesture = gestures_.Update(smooth, timestamp);
    const auto t1 = std::chrono::steady_clock::now();
    const float ms = std::chrono::duration<float, std::milli>(t1 - t0).count();
    inferenceMs_.store(ms);

    {
      std::lock_guard<std::mutex> lock(stateMutex_);
      latestHand_ = smooth;
      latestHandSecondary_ = smoothSecondary;
      latestGesture_ = gesture;
    }
  }
}

void App::UpdateEffects(float dt, const HandState& hand, const GestureState& gesture) {
  const bool drawStroke = gesture.pinchActive;
  const bool sparkGesture = gesture.drawActive;
  const bool perf = perfMode_.load();
  const float perfScale = perf ? 0.7f : 1.0f;

  const int themeClamped = ClampIndex(themeIndex_, static_cast<int>(kThemes.size()) - 1);
  const auto& palette = kThemes[static_cast<size_t>(themeClamped)].palette;
  const int colorIndex = ClampIndex(selectedColorIndex_, static_cast<int>(palette.size()) - 1);
  trailEffect_.SetBrushColor(palette[static_cast<size_t>(colorIndex)]);
  trailEffect_.SetBrushStyle(selectedBrush_);

  fireEffect_.setIntensity(0.0f);
  sparkEffect_.setIntensity(sparkGesture ? perfScale : 0.0f);
  trailEffect_.setIntensity(drawStroke ? perfScale : 0.0f);
  shapeEffect_.setIntensity(0.0f);

  GestureState fireGesture = gesture;
  fireGesture.pinchStrength = 0.0f;
  fireGesture.handUp = false;

  fireEffect_.update(dt, hand, fireGesture);
  sparkEffect_.update(dt, hand, gesture);
  trailEffect_.update(dt, hand, gesture);
  shapeEffect_.update(dt, hand, gesture);
}

void App::RenderFrame(float dt, const HandState& hand, const HandState& secondaryHand, const GestureState& gesture,
                      const cv::Mat& cameraFrame, float fps, float renderMs) {
  for (const auto& layer : layers_) {
    for (const auto& stroke : layer.strokes) {
      RenderStroke(renderer_, stroke);
    }
  }
  if (drawingStroke_) {
    RenderStroke(renderer_, currentStroke_);
  }

  for (auto* effect : effects_) {
    effect->render(renderer_);
  }

  const float audio = audioReactive_ ? audioLevel_.load() : 0.0f;
  const float audioBoost = Clamp(audio * 0.35f, 0.0f, 0.35f);
  const Color primaryLine{0.25f, 0.95f, 0.6f, Clamp(0.75f + audioBoost, 0.0f, 1.0f)};
  const Color primaryPoint{0.3f, 1.0f, 0.7f, Clamp(0.85f + audioBoost, 0.0f, 1.0f)};
  const Color secondaryLine{0.35f, 0.7f, 1.0f, Clamp(0.7f + audioBoost * 0.8f, 0.0f, 1.0f)};
  const Color secondaryPoint{0.45f, 0.8f, 1.0f, Clamp(0.85f + audioBoost * 0.8f, 0.0f, 1.0f)};

  DrawHandSkeleton(renderer_, hand, primaryLine, primaryPoint, 2.6f, 7.0f);
  DrawHandSkeleton(renderer_, secondaryHand, secondaryLine, secondaryPoint, 2.3f, 6.5f);

  if (hand.detected) {
    const float speed = Length(hand.palmVelocity);
    const float pulseSize = 10.0f + Clamp(speed * 18.0f, 0.0f, 18.0f);
    const float pulseAlpha = 0.15f + Clamp(speed * 0.12f, 0.0f, 0.45f);
    Vec2 center = hand.palmCenter;
    renderer_.DrawPoints(&center, 1, Color{0.2f, 0.9f, 0.6f, pulseAlpha}, pulseSize);
  }

  if (secondaryHand.detected) {
    const float speed = Length(secondaryHand.palmVelocity);
    const float pulseSize = 9.0f + Clamp(speed * 16.0f, 0.0f, 16.0f);
    const float pulseAlpha = 0.12f + Clamp(speed * 0.12f, 0.0f, 0.4f);
    Vec2 center = secondaryHand.palmCenter;
    renderer_.DrawPoints(&center, 1, Color{0.35f, 0.7f, 1.0f, pulseAlpha}, pulseSize);
  }

  const char* gestureName = std::strcmp(gesture.triggeredName, "None") != 0 ? gesture.triggeredName : gesture.activeName;

  char primaryLabel[96];
  const char* handLabel = "HAND";
  if (hand.handedness == Handedness::Left) {
    handLabel = "LEFT HAND";
  } else if (hand.handedness == Handedness::Right) {
    handLabel = "RIGHT HAND";
  }
  std::snprintf(primaryLabel, sizeof(primaryLabel), "%s\n%s", handLabel, gestureName);
  DrawHandLabel(renderer_, hand, primaryLabel, Color{0.85f, 0.95f, 0.9f, 0.95f}, 1.4f, windowWidth_, windowHeight_);

  const char* secondaryLabel = "HAND 2";
  if (secondaryHand.handedness == Handedness::Left) {
    secondaryLabel = "LEFT HAND";
  } else if (secondaryHand.handedness == Handedness::Right) {
    secondaryLabel = "RIGHT HAND";
  }
  DrawHandLabel(renderer_, secondaryHand, secondaryLabel, Color{0.75f, 0.85f, 1.0f, 0.9f}, 1.2f, windowWidth_, windowHeight_);

  const double now = NowSeconds();
  const int primaryCount = CountExtendedFingers(hand);
  const int secondaryCount = CountExtendedFingers(secondaryHand);

  if (primaryCount >= 0 && primaryCount != lastDigitPrimary_) {
    lastDigitPrimary_ = primaryCount;
    lastDigitTimePrimary_ = now;
  }
  if (secondaryCount >= 0 && secondaryCount != lastDigitSecondary_) {
    lastDigitSecondary_ = secondaryCount;
    lastDigitTimeSecondary_ = now;
  }

  if (primaryCount >= 0) {
    const float elapsed = static_cast<float>(now - lastDigitTimePrimary_);
    const float pulse = Clamp(1.0f - elapsed / 0.45f, 0.0f, 1.0f);
    const float scale = 2.2f + pulse * 1.0f;
    const float alpha = 0.6f + pulse * 0.35f;
    char digit[8];
    std::snprintf(digit, sizeof(digit), "%d", primaryCount);
    const float x = hand.palmCenter.x * windowWidth_ + 20.0f;
    const float y = hand.palmCenter.y * windowHeight_ - 46.0f;
    renderer_.DrawText(x, y, scale, Color{0.95f, 1.0f, 0.85f, alpha}, digit);
  }

  if (secondaryCount >= 0) {
    const float elapsed = static_cast<float>(now - lastDigitTimeSecondary_);
    const float pulse = Clamp(1.0f - elapsed / 0.45f, 0.0f, 1.0f);
    const float scale = 2.0f + pulse * 0.9f;
    const float alpha = 0.55f + pulse * 0.35f;
    char digit[8];
    std::snprintf(digit, sizeof(digit), "%d", secondaryCount);
    const float x = secondaryHand.palmCenter.x * windowWidth_ + 18.0f;
    const float y = secondaryHand.palmCenter.y * windowHeight_ - 42.0f;
    renderer_.DrawText(x, y, scale, Color{0.75f, 0.9f, 1.0f, alpha}, digit);
  }

  if (gesture.pinchActive || gesture.drawActive) {
    helpDismissed_ = true;
  }

  bool hasCameraPreview = false;
  Rect cameraRect = ComputeCameraRect(cameraFrame, windowWidth_, windowHeight_, hasCameraPreview);
  if (hasCameraPreview) {
    const float radius = std::min(14.0f, std::min(cameraRect.w, cameraRect.h) * 0.2f);
    renderer_.DrawCameraFrame(cameraFrame, cameraRect.x, cameraRect.y, cameraRect.w, cameraRect.h, radius);
  }

  const int themeClamped = ClampIndex(themeIndex_, static_cast<int>(kThemes.size()) - 1);
  const Theme& theme = kThemes[static_cast<size_t>(themeClamped)];
  const auto& palette = theme.palette;
  const Color panelShadow = theme.panelShadow;
  const Color panelBorder = theme.panelBorder;
  const Color accent = theme.accent;
  const Color accentSoft = theme.accentSoft;
  const Color text = theme.text;
  const Color muted = theme.textMuted;

  ToolbarLayout toolbar = ComputeToolbarLayout(windowWidth_, cameraRect, hasCameraPreview,
                                               palette.size(), kBrushLabels.size());
  renderer_.DrawSolidRect(toolbar.toolbarRect.x, toolbar.toolbarRect.y, toolbar.toolbarRect.w,
                          toolbar.toolbarRect.h, theme.panel);
  renderer_.DrawSolidRect(toolbar.toolbarRect.x, toolbar.toolbarRect.y, toolbar.toolbarRect.w, 2.0f, accent);
  renderer_.DrawText(toolbar.toolbarRect.x + toolbar.toolbarPadding, toolbar.labelY, toolbar.labelScale, muted, "COLOR");
  renderer_.DrawText(toolbar.brushLabelX, toolbar.labelY, toolbar.labelScale, muted, "BRUSH");

  const bool pointerIsMouse = mouseDown_ || mouseClick_ || !hand.detected;
  const bool hasPointer = pointerIsMouse || hand.detected;
  const float pointerX = hasPointer ? (pointerIsMouse ? mousePos_.x : hand.indexTip.x * windowWidth_) : -1000.0f;
  const float pointerY = hasPointer ? (pointerIsMouse ? mousePos_.y : hand.indexTip.y * windowHeight_) : -1000.0f;
  const bool click = pointerIsMouse ? mouseClick_ : (hasPointer && gesture.pinchActive && !pinchWasActive_);

  auto DrawOutline = [&](const Rect& rect, const Color& color, float thickness) {
    const float ox0 = rect.x / static_cast<float>(windowWidth_);
    const float oy0 = rect.y / static_cast<float>(windowHeight_);
    const float ox1 = (rect.x + rect.w) / static_cast<float>(windowWidth_);
    const float oy1 = (rect.y + rect.h) / static_cast<float>(windowHeight_);
    const Vec2 outline[4] = {{ox0, oy0}, {ox1, oy0}, {ox1, oy1}, {ox0, oy1}};
    renderer_.DrawPolyline(outline, 4, color, thickness, true);
  };

  for (size_t i = 0; i < palette.size(); ++i) {
    Rect rect{toolbar.colorStartX + static_cast<float>(i) * (toolbar.swatchSize + toolbar.swatchGap),
              toolbar.swatchY, toolbar.swatchSize, toolbar.swatchSize};
    const bool hovered = hasPointer && InRect(rect, pointerX, pointerY);
    if (click && hovered) {
      selectedColorIndex_ = static_cast<int>(i);
      helpDismissed_ = true;
    }
    renderer_.DrawSolidRect(rect.x, rect.y, rect.w, rect.h, palette[i]);
    if (static_cast<int>(i) == selectedColorIndex_) {
      DrawOutline(rect, text, 2.0f);
    } else if (hovered) {
      DrawOutline(rect, accentSoft, 1.5f);
    }
  }

  for (size_t i = 0; i < kBrushLabels.size(); ++i) {
    Rect rect{toolbar.brushStartX + static_cast<float>(i) * (toolbar.brushWidth + toolbar.brushGap),
              toolbar.brushY, toolbar.brushWidth, toolbar.brushHeight};
    const bool hovered = hasPointer && InRect(rect, pointerX, pointerY);
    if (click && hovered) {
      selectedBrush_ = static_cast<TrailEffect::BrushStyle>(i);
      helpDismissed_ = true;
    }
    const bool selected = static_cast<int>(i) == static_cast<int>(selectedBrush_);
    Color fill = selected ? Color{0.16f, 0.2f, 0.26f, 0.95f} : Color{0.1f, 0.12f, 0.16f, 0.85f};
    renderer_.DrawSolidRect(rect.x, rect.y, rect.w, rect.h, fill);
    DrawOutline(rect, selected ? accent : panelBorder, 1.4f);
    renderer_.DrawText(rect.x + 8.0f, rect.y + 5.0f, 1.3f, text, kBrushLabels[i]);
    if (hovered && !selected) {
      DrawOutline(rect, accentSoft, 1.4f);
    }
  }

  Rect settingsRect = toolbar.settingsRect;
  const bool settingsHover = hasPointer && InRect(settingsRect, pointerX, pointerY);
  if (click && settingsHover) {
    showSettings_ = !showSettings_;
    helpDismissed_ = true;
  }
  const Color settingsFill = showSettings_ ? Color{0.18f, 0.22f, 0.28f, 0.95f} : Color{0.1f, 0.12f, 0.16f, 0.85f};
  renderer_.DrawSolidRect(settingsRect.x, settingsRect.y, settingsRect.w, settingsRect.h, settingsFill);
  DrawOutline(settingsRect, showSettings_ ? accent : panelBorder, 1.4f);
  renderer_.DrawText(settingsRect.x + 8.0f, settingsRect.y + 5.0f, 1.3f, text, "SET");
  if (settingsHover && !showSettings_) {
    DrawOutline(settingsRect, accentSoft, 1.4f);
  }

  if (showSettings_) {
    Rect panelRect = ComputeSettingsPanelRect(toolbar);
    renderer_.DrawSolidRect(panelRect.x + 4.0f, panelRect.y + 4.0f, panelRect.w, panelRect.h, panelShadow);
    renderer_.DrawSolidRect(panelRect.x, panelRect.y, panelRect.w, panelRect.h,
                            Color{theme.panel.r, theme.panel.g, theme.panel.b, 0.92f});
    renderer_.DrawSolidRect(panelRect.x, panelRect.y, panelRect.w, 2.0f, accent);

    const float buttonW = (panelRect.w - kSettingsPanelPadding * 2.0f - kSettingsPanelColGap) * 0.5f;
    const float buttonH = kSettingsButtonHeight;
    const float leftX = panelRect.x + kSettingsPanelPadding;
    const float rightX = leftX + buttonW + kSettingsPanelColGap;
    float rowY = panelRect.y + kSettingsPanelPadding;

    auto DrawButton = [&](const Rect& rect, const char* label, bool active) -> bool {
      const bool hovered = hasPointer && InRect(rect, pointerX, pointerY);
      const Color fill = active ? Color{0.18f, 0.22f, 0.28f, 0.95f} : Color{0.1f, 0.12f, 0.16f, 0.85f};
      renderer_.DrawSolidRect(rect.x, rect.y, rect.w, rect.h, fill);
      DrawOutline(rect, active ? accent : panelBorder, 1.2f);
      renderer_.DrawText(rect.x + 7.0f, rect.y + 4.0f, 1.15f, text, label);
      if (hovered && !active) {
        DrawOutline(rect, accentSoft, 1.2f);
      }
      return hovered && click;
    };

    char label[32];

    std::snprintf(label, sizeof(label), "PERF\n%s", perfMode_.load() ? "ON" : "OFF");
    if (DrawButton({leftX, rowY, buttonW, buttonH}, label, perfMode_.load())) {
      perfMode_.store(!perfMode_.load());
      helpDismissed_ = true;
    }
    std::snprintf(label, sizeof(label), "HELP\n%s", showHelp_ ? "ON" : "OFF");
    if (DrawButton({rightX, rowY, buttonW, buttonH}, label, showHelp_)) {
      showHelp_ = !showHelp_;
      helpDismissed_ = true;
    }
    rowY += buttonH + kSettingsPanelRowGap;

    std::snprintf(label, sizeof(label), "AUDIO\n%s", audioReactive_ ? "ON" : "OFF");
    if (DrawButton({leftX, rowY, buttonW, buttonH}, label, audioReactive_)) {
      audioReactive_ = !audioReactive_;
      helpDismissed_ = true;
    }
    std::snprintf(label, sizeof(label), "CONTRAST\n%s", autoContrast_ ? "ON" : "OFF");
    if (DrawButton({rightX, rowY, buttonW, buttonH}, label, autoContrast_)) {
      autoContrast_ = !autoContrast_;
      helpDismissed_ = true;
    }
    rowY += buttonH + kSettingsPanelRowGap;

    std::snprintf(label, sizeof(label), "THEME\n%s", theme.name);
    if (DrawButton({leftX, rowY, buttonW, buttonH}, label, false)) {
      themeIndex_ = (themeIndex_ + 1) % static_cast<int>(kThemes.size());
      helpDismissed_ = true;
    }
    std::snprintf(label, sizeof(label), "LAYER\n%d", activeLayer_ + 1);
    if (DrawButton({rightX, rowY, buttonW, buttonH}, label, false)) {
      activeLayer_ = (activeLayer_ + 1) % static_cast<int>(layers_.size());
      helpDismissed_ = true;
    }
    rowY += buttonH + kSettingsPanelRowGap;

    std::snprintf(label, sizeof(label), "ERASER\n%s", eraserOn_ ? "ON" : "OFF");
    if (DrawButton({leftX, rowY, buttonW, buttonH}, label, eraserOn_)) {
      eraserOn_ = !eraserOn_;
      if (eraserOn_) {
        blurOn_ = false;
      }
      helpDismissed_ = true;
    }
    std::snprintf(label, sizeof(label), "BLUR\n%s", blurOn_ ? "ON" : "OFF");
    if (DrawButton({rightX, rowY, buttonW, buttonH}, label, blurOn_)) {
      blurOn_ = !blurOn_;
      if (blurOn_) {
        eraserOn_ = false;
      }
      helpDismissed_ = true;
    }
    rowY += buttonH + kSettingsPanelRowGap;

    if (DrawButton({leftX, rowY, buttonW, buttonH}, "UNDO", false)) {
      if (UndoLayer(layers_[activeLayer_])) {
        helpDismissed_ = true;
      }
    }
    if (DrawButton({rightX, rowY, buttonW, buttonH}, "REDO", false)) {
      if (RedoLayer(layers_[activeLayer_])) {
        helpDismissed_ = true;
      }
    }
    rowY += buttonH + kSettingsPanelRowGap;

    if (DrawButton({leftX, rowY, buttonW, buttonH}, "CLEAR", false)) {
      ClearCanvas(layers_);
      helpDismissed_ = true;
    }
    if (DrawButton({rightX, rowY, buttonW, buttonH}, "SNAP", false)) {
      screenshotRequested_ = true;
      helpDismissed_ = true;
    }
    rowY += buttonH + kSettingsPanelRowGap;

    std::snprintf(label, sizeof(label), "REC\n%s", recording_ ? "ON" : "OFF");
    if (DrawButton({leftX, rowY, buttonW, buttonH}, label, recording_)) {
      recording_ = !recording_;
      helpDismissed_ = true;
    }
    std::snprintf(label, sizeof(label), "SIZE\n%d", static_cast<int>(brushSize_));
    if (DrawButton({rightX, rowY, buttonW, buttonH}, label, false)) {
      const std::array<float, 5> sizes = {{2.0f, 4.0f, 6.0f, 9.0f, 12.0f}};
      size_t index = 0;
      for (size_t i = 0; i < sizes.size(); ++i) {
        if (std::abs(sizes[i] - brushSize_) < 0.1f) {
          index = i;
          break;
        }
      }
      brushSize_ = sizes[(index + 1) % sizes.size()];
      helpDismissed_ = true;
    }
  }

  pinchWasActive_ = hasPointer && gesture.pinchActive;

  const float panelX = 16.0f;
  const float panelY = toolbar.toolbarRect.y + toolbar.toolbarRect.h + 12.0f;
  const float panelPadding = 10.0f;
  const float headerScale = 1.2f;
  const float infoScale = 1.35f;
  const float headerHeight = 8.0f * headerScale + 4.0f;
  const float lineHeight = 8.0f * infoScale + 3.0f;
  const int lineCount = debugView_ ? 6 : 5;
  const float panelWidth = 210.0f;
  const float panelHeight = panelPadding * 2.0f + headerHeight + lineHeight * lineCount;

  renderer_.DrawSolidRect(panelX + 4.0f, panelY + 4.0f, panelWidth, panelHeight, panelShadow);
  renderer_.DrawSolidRect(panelX, panelY, panelWidth, panelHeight,
                          Color{theme.panel.r, theme.panel.g, theme.panel.b, 0.85f});
  renderer_.DrawSolidRect(panelX, panelY, panelWidth, 2.0f, accent);
  renderer_.DrawText(panelX + panelPadding, panelY + panelPadding - 2.0f, headerScale, muted, "SYSTEM");

  float cursorY = panelY + panelPadding + headerHeight;
  char value[128];

  std::snprintf(value, sizeof(value), "FPS %.1f", fps);
  renderer_.DrawText(panelX + panelPadding, cursorY, infoScale, text, value);
  cursorY += lineHeight;

  std::snprintf(value, sizeof(value), "INFER %.2f MS", inferenceMs_.load());
  renderer_.DrawText(panelX + panelPadding, cursorY, infoScale, muted, value);
  cursorY += lineHeight;

  std::snprintf(value, sizeof(value), "RENDER %.2f MS", renderMs);
  renderer_.DrawText(panelX + panelPadding, cursorY, infoScale, muted, value);
  cursorY += lineHeight;

  std::snprintf(value, sizeof(value), "GESTURE %s", gestureName);
  renderer_.DrawText(panelX + panelPadding, cursorY, infoScale, accent, value);
  cursorY += lineHeight;

  std::snprintf(value, sizeof(value), "CONF %.2f", hand.confidence);
  renderer_.DrawText(panelX + panelPadding, cursorY, infoScale, muted, value);
  cursorY += lineHeight;

  if (debugView_) {
    std::snprintf(value, sizeof(value), "SHAPE %s", shapeEffect_.LastShapeName());
    renderer_.DrawText(panelX + panelPadding, cursorY, infoScale, muted, value);
  }

  if (showHelp_) {
    const float age = static_cast<float>(now - helpStartTime_);
    float alpha = 1.0f;
    if (helpDismissed_ && age > 6.0f) {
      alpha = Clamp(1.0f - (age - 6.0f) / 2.0f, 0.0f, 1.0f);
    }
    if (alpha > 0.01f) {
      const float helpW = 400.0f;
      const float helpH = 108.0f;
      const float helpX = 16.0f;
      const float helpY = windowHeight_ - helpH - 18.0f;
      renderer_.DrawSolidRect(helpX, helpY, helpW, helpH, Color{theme.panel.r, theme.panel.g, theme.panel.b, 0.78f * alpha});
      renderer_.DrawSolidRect(helpX, helpY, helpW, 2.0f, Color{accent.r, accent.g, accent.b, 0.9f * alpha});
      renderer_.DrawText(helpX + 12.0f, helpY + 10.0f, 1.3f, Color{text.r, text.g, text.b, alpha},
                         "Pinch to draw / select");
      renderer_.DrawText(helpX + 12.0f, helpY + 32.0f, 1.2f, Color{muted.r, muted.g, muted.b, alpha},
                         "Swipe left/right = undo/redo");
      renderer_.DrawText(helpX + 12.0f, helpY + 52.0f, 1.2f, Color{muted.r, muted.g, muted.b, alpha},
                         "Fist open = eraser");
      renderer_.DrawText(helpX + 12.0f, helpY + 72.0f, 1.2f, Color{muted.r, muted.g, muted.b, alpha},
                         "Use SET for settings");
    }
  }

  (void)dt;
}

void App::Run() {
  double lastTime = NowSeconds();
  float fps = 0.0f;
  float renderMs = 0.0f;

  cv::Mat cameraFrame;
  double cameraTs = 0.0;

  while (running_.load()) {
    mouseClick_ = false;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        running_.store(false);
      } else if (event.type == SDL_MOUSEMOTION) {
        mousePos_.x = static_cast<float>(event.motion.x);
        mousePos_.y = static_cast<float>(event.motion.y);
      } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        mouseDown_ = true;
        mouseClick_ = true;
        mousePos_.x = static_cast<float>(event.button.x);
        mousePos_.y = static_cast<float>(event.button.y);
      } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
        mouseDown_ = false;
        mousePos_.x = static_cast<float>(event.button.x);
        mousePos_.y = static_cast<float>(event.button.y);
      } else if (event.type == SDL_KEYDOWN) {
        const SDL_Keycode key = event.key.keysym.sym;
        if (key == SDLK_ESCAPE) {
          running_.store(false);
        } else if (key == SDLK_g) {
          debugView_ = !debugView_;
        } else if (key == SDLK_h) {
          showHelp_ = !showHelp_;
          helpDismissed_ = true;
        } else if (key == SDLK_TAB) {
          showSettings_ = !showSettings_;
        } else if (key == SDLK_p) {
          perfMode_.store(!perfMode_.load());
        } else if (key == SDLK_s) {
          screenshotRequested_ = true;
          helpDismissed_ = true;
        } else if (key == SDLK_c) {
          for (auto& layer : layers_) {
            layer.strokes.clear();
            layer.redo.clear();
          }
        } else if (key == SDLK_r) {
          for (auto* effect : effects_) {
            effect->reset();
          }
        } else if (key == SDLK_1) {
          activeEffect_ = 0;
        } else if (key == SDLK_2) {
          activeEffect_ = 1;
        } else if (key == SDLK_3) {
          activeEffect_ = 2;
        } else if (key == SDLK_4) {
          activeEffect_ = 3;
        }
      }
    }

    HandState hand;
    HandState secondaryHand;
    GestureState gesture;
    {
      std::lock_guard<std::mutex> lock(stateMutex_);
      hand = latestHand_;
      secondaryHand = latestHandSecondary_;
      gesture = latestGesture_;
    }

    if (gesture.swipeLeft) {
      activeEffect_ = (activeEffect_ + 3) % 4;
    } else if (gesture.swipeRight) {
      activeEffect_ = (activeEffect_ + 1) % 4;
    }

    const double now = NowSeconds();
    const float dt = static_cast<float>(now - lastTime);
    lastTime = now;
    const float instantFps = (dt > 1e-6f) ? (1.0f / dt) : 0.0f;
    fps = fps * 0.9f + instantFps * 0.1f;

    const double commandCooldown = 0.45;
    if ((now - lastCommandTime_) > commandCooldown) {
      if (gesture.handUp) {
        ClearCanvas(layers_);
        lastCommandTime_ = now;
      } else if (gesture.swipeLeft) {
        if (UndoLayer(layers_[activeLayer_])) {
          lastCommandTime_ = now;
        }
      } else if (gesture.swipeRight) {
        if (RedoLayer(layers_[activeLayer_])) {
          lastCommandTime_ = now;
        }
      } else if (gesture.fistOpen) {
        eraserOn_ = !eraserOn_;
        blurOn_ = false;
        lastCommandTime_ = now;
      }
    }

    camera_.GetLatestFrame(cameraFrame, cameraTs);

    SDL_GetWindowSize(window_, &windowWidth_, &windowHeight_);

    bool hasCameraPreview = false;
    Rect cameraRect = ComputeCameraRect(cameraFrame, windowWidth_, windowHeight_, hasCameraPreview);
    const int themeClamped = ClampIndex(themeIndex_, static_cast<int>(kThemes.size()) - 1);
    const auto& palette = kThemes[static_cast<size_t>(themeClamped)].palette;
    ToolbarLayout toolbar = ComputeToolbarLayout(windowWidth_, cameraRect, hasCameraPreview,
                                                 palette.size(), kBrushLabels.size());
    Rect settingsPanelRect{};
    if (showSettings_) {
      settingsPanelRect = ComputeSettingsPanelRect(toolbar);
    }

    const bool pointerIsMouse = mouseDown_ || mouseClick_;
    const bool hasPointer = pointerIsMouse || hand.detected;
    const float pointerX = hasPointer ? (pointerIsMouse ? mousePos_.x : hand.indexTip.x * windowWidth_) : -1000.0f;
    const float pointerY = hasPointer ? (pointerIsMouse ? mousePos_.y : hand.indexTip.y * windowHeight_) : -1000.0f;
    const bool pointerOnUi = hasPointer &&
                             (InRect(toolbar.toolbarRect, pointerX, pointerY) ||
                              (showSettings_ && InRect(settingsPanelRect, pointerX, pointerY)) ||
                              (hasCameraPreview && InRect(cameraRect, pointerX, pointerY)));

    const bool mouseDraw = mouseDown_ && !pointerOnUi;
    const bool handDraw = hand.detected && gesture.pinchActive && !pointerOnUi;
    const bool drawActive = mouseDraw || handDraw;
    Vec2 drawPos = hand.indexTip;
    if (mouseDraw) {
      drawPos = {
          Clamp(pointerX / static_cast<float>(windowWidth_), 0.0f, 1.0f),
          Clamp(pointerY / static_cast<float>(windowHeight_), 0.0f, 1.0f)
      };
    }

    if (drawActive) {
      if (!drawingStroke_) {
        currentStroke_.points.clear();
        const int colorIndex = ClampIndex(selectedColorIndex_, static_cast<int>(palette.size()) - 1);
        currentStroke_.color = palette[static_cast<size_t>(colorIndex)];
        currentStroke_.thickness = brushSize_;
        currentStroke_.opacity = brushOpacity_;
        currentStroke_.style = selectedBrush_;
        currentStroke_.eraser = eraserOn_;
        currentStroke_.blur = blurOn_;
        currentStroke_.points.push_back(drawPos);
        drawingStroke_ = true;
      } else {
        const float minSpacing = 0.0015f + brushSize_ * 0.0002f;
        const Vec2 last = currentStroke_.points.back();
        if (Length(drawPos - last) > minSpacing) {
          currentStroke_.points.push_back(drawPos);
        }
      }
    } else if (drawingStroke_) {
      if (currentStroke_.points.size() >= 2) {
        layers_[activeLayer_].strokes.push_back(currentStroke_);
        layers_[activeLayer_].redo.clear();
      }
      currentStroke_.points.clear();
      drawingStroke_ = false;
    }

    UpdateEffects(dt, hand, gesture);

    const auto renderStart = std::chrono::steady_clock::now();
    renderer_.BeginFrame(windowWidth_, windowHeight_);
    RenderFrame(dt, hand, secondaryHand, gesture, cameraFrame, fps, renderMs);
    renderer_.EndFrame();
    if (screenshotRequested_ || recording_) {
      cv::Mat capture;
      if (CaptureFrameBgr(capture, windowWidth_, windowHeight_)) {
        if (screenshotRequested_) {
          const std::string path = MakeExportPath("snapshot", "png");
          if (!cv::imwrite(path, capture)) {
            LOG_WARN("Failed to write screenshot to %s", path.c_str());
          }
          screenshotRequested_ = false;
        }
        if (recording_) {
          if (!recorder_.isOpened()) {
            recordingPath_ = MakeExportPath("recording", "avi");
            const int fourcc = cv::VideoWriter::fourcc('M', 'J', 'P', 'G');
            if (!recorder_.open(recordingPath_, fourcc, static_cast<double>(config_.fps),
                                cv::Size(windowWidth_, windowHeight_), true)) {
              LOG_WARN("Failed to start recording to %s", recordingPath_.c_str());
              recording_ = false;
            }
          }
          if (recorder_.isOpened()) {
            recorder_.write(capture);
          }
        }
      } else if (screenshotRequested_) {
        screenshotRequested_ = false;
      }
    }
    if (!recording_ && recorder_.isOpened()) {
      recorder_.release();
    }
    SDL_GL_SwapWindow(window_);
    const auto renderEnd = std::chrono::steady_clock::now();
    renderMs = std::chrono::duration<float, std::milli>(renderEnd - renderStart).count();
  }
}
