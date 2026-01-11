#pragma once

#include <vector>

#include <GL/glew.h>
#include <opencv2/opencv.hpp>

#include "HandState.h"
#include "Render/Shader.h"

struct Color {
  float r = 1.0f;
  float g = 1.0f;
  float b = 1.0f;
  float a = 1.0f;
};

struct ParticleVertex {
  float x = 0.0f;
  float y = 0.0f;
  float size = 1.0f;
  float r = 1.0f;
  float g = 1.0f;
  float b = 1.0f;
  float a = 1.0f;
};

class Renderer {
public:
  Renderer();
  ~Renderer();

  bool Init(int width, int height);
  void Shutdown();

  void BeginFrame(int width, int height);
  void EndFrame();

  void DrawPolyline(const Vec2* points, int count, const Color& color, float thickness, bool closed);
  void DrawLineSegment(const Vec2& a, const Vec2& b, const Color& color, float thickness);
  void DrawPoints(const Vec2* points, int count, const Color& color, float size);
  void DrawParticles(const ParticleVertex* vertices, size_t count);
  void DrawText(float xPixels, float yPixels, float scale, const Color& color, const char* text);
  void DrawSolidRect(float xPixels, float yPixels, float widthPixels, float heightPixels, const Color& color);
  void DrawCameraFrame(const cv::Mat& bgrFrame, float xPixels, float yPixels, float widthPixels, float heightPixels,
                       float cornerRadiusPixels);

  int Width() const { return width_; }
  int Height() const { return height_; }

private:
  void EnsureCameraTexture(int width, int height);
  void UpdateViewport(int width, int height);

  int width_ = 1;
  int height_ = 1;

  Shader lineShader_{};
  Shader particleShader_{};
  Shader textShader_{};
  Shader cameraShader_{};

  GLuint lineVao_ = 0;
  GLuint lineVbo_ = 0;
  GLuint particleVao_ = 0;
  GLuint particleVbo_ = 0;
  GLuint textVao_ = 0;
  GLuint textVbo_ = 0;
  GLuint cameraVao_ = 0;
  GLuint cameraVbo_ = 0;
  GLuint cameraTexture_ = 0;

  std::vector<float> textVertices_;
};
