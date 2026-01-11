#include "Render/Renderer.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <iterator>

#include "Log.h"

namespace {

const char* kLineVertex = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
uniform vec4 uColor;
out vec4 vColor;
void main() {
  vec2 ndc = vec2(aPos.x * 2.0 - 1.0, 1.0 - aPos.y * 2.0);
  gl_Position = vec4(ndc, 0.0, 1.0);
  vColor = uColor;
}
)";

const char* kLineFragment = R"(
#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() {
  FragColor = vColor;
}
)";

const char* kParticleVertex = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in float aSize;
layout(location = 2) in vec4 aColor;
out vec4 vColor;
void main() {
  vec2 ndc = vec2(aPos.x * 2.0 - 1.0, 1.0 - aPos.y * 2.0);
  gl_Position = vec4(ndc, 0.0, 1.0);
  gl_PointSize = aSize;
  vColor = aColor;
}
)";

const char* kParticleFragment = R"(
#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() {
  vec2 coord = gl_PointCoord * 2.0 - 1.0;
  float d = dot(coord, coord);
  if (d > 1.0) {
    discard;
  }
  float alpha = smoothstep(1.0, 0.0, d);
  FragColor = vec4(vColor.rgb, vColor.a * alpha);
}
)";

const char* kTextVertex = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;
out vec4 vColor;
void main() {
  vec2 ndc = vec2(aPos.x * 2.0 - 1.0, 1.0 - aPos.y * 2.0);
  gl_Position = vec4(ndc, 0.0, 1.0);
  vColor = aColor;
}
)";

const char* kTextFragment = R"(
#version 330 core
in vec4 vColor;
out vec4 FragColor;
void main() {
  FragColor = vColor;
}
)";

const char* kCameraVertex = R"(
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
out vec2 vUV;
out vec2 vPos;
void main() {
  vec2 ndc = vec2(aPos.x * 2.0 - 1.0, 1.0 - aPos.y * 2.0);
  gl_Position = vec4(ndc, 0.0, 1.0);
  vUV = aUV;
  vPos = aPos;
}
)";

const char* kCameraFragment = R"(
#version 330 core
in vec2 vUV;
in vec2 vPos;
out vec4 FragColor;
uniform sampler2D uTex;
uniform vec2 uViewport;
uniform vec2 uRectMin;
uniform vec2 uRectSize;
uniform float uCornerRadius;
void main() {
  vec2 uv = vec2(1.0 - vUV.x, 1.0 - vUV.y);
  vec4 color = texture(uTex, uv);
  if (uCornerRadius > 0.0) {
    vec2 posPx = vPos * uViewport;
    vec2 rectMinPx = uRectMin * uViewport;
    vec2 rectSizePx = uRectSize * uViewport;
    vec2 halfSize = rectSizePx * 0.5;
    vec2 center = rectMinPx + halfSize;
    vec2 p = posPx - center;
    vec2 q = abs(p) - (halfSize - vec2(uCornerRadius));
    float dist = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - uCornerRadius;
    float aa = fwidth(dist);
    float mask = 1.0 - smoothstep(0.0, aa, dist);
    if (mask <= 0.0) {
      discard;
    }
    color.a *= mask;
  }
  FragColor = color;
}
)";

struct Glyph {
  char c;
  std::array<uint8_t, 7> rows;
};

const std::array<Glyph, 40> kGlyphs = {{
  {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
  {':', {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}},
  {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x06}},
  {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
  {'0', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
  {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
  {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
  {'3', {0x0E, 0x11, 0x01, 0x06, 0x01, 0x11, 0x0E}},
  {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
  {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
  {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
  {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
  {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
  {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x1C}},
  {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
  {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
  {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
  {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
  {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
  {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
  {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E}},
  {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
  {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
  {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
  {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
  {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
  {'M', {0x11, 0x1B, 0x15, 0x11, 0x11, 0x11, 0x11}},
  {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
  {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
  {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
  {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
  {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
  {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
  {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
  {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
  {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
  {'W', {0x11, 0x11, 0x11, 0x11, 0x15, 0x1B, 0x11}},
  {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
  {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
  {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}}
}};

const std::array<uint8_t, 7> kBlank = {0, 0, 0, 0, 0, 0, 0};

const std::array<uint8_t, 7>& FindGlyph(char c) {
  for (const auto& glyph : kGlyphs) {
    if (glyph.c == c) {
      return glyph.rows;
    }
  }
  return kBlank;
}

}

Renderer::Renderer() = default;

Renderer::~Renderer() {
  Shutdown();
}

bool Renderer::Init(int width, int height) {
  UpdateViewport(width, height);

  if (!lineShader_.Load(kLineVertex, kLineFragment, "line")) {
    return false;
  }
  if (!particleShader_.Load(kParticleVertex, kParticleFragment, "particle")) {
    return false;
  }
  if (!textShader_.Load(kTextVertex, kTextFragment, "text")) {
    return false;
  }
  if (!cameraShader_.Load(kCameraVertex, kCameraFragment, "camera")) {
    return false;
  }

  glGenVertexArrays(1, &lineVao_);
  glGenBuffers(1, &lineVbo_);
  glBindVertexArray(lineVao_);
  glBindBuffer(GL_ARRAY_BUFFER, lineVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(Vec2) * 128, nullptr, GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vec2), reinterpret_cast<void*>(0));
  glBindVertexArray(0);

  glGenVertexArrays(1, &particleVao_);
  glGenBuffers(1, &particleVbo_);
  glBindVertexArray(particleVao_);
  glBindBuffer(GL_ARRAY_BUFFER, particleVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(ParticleVertex) * 4096, nullptr, GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex), reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex), reinterpret_cast<void*>(sizeof(float) * 2));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleVertex), reinterpret_cast<void*>(sizeof(float) * 3));
  glBindVertexArray(0);

  glGenVertexArrays(1, &textVao_);
  glGenBuffers(1, &textVbo_);
  glBindVertexArray(textVao_);
  glBindBuffer(GL_ARRAY_BUFFER, textVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 6 * 1024, nullptr, GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 6, reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(float) * 6, reinterpret_cast<void*>(sizeof(float) * 2));
  glBindVertexArray(0);

  glGenVertexArrays(1, &cameraVao_);
  glGenBuffers(1, &cameraVbo_);
  glBindVertexArray(cameraVao_);
  glBindBuffer(GL_ARRAY_BUFFER, cameraVbo_);
  const float quad[] = {
    0.0f, 0.0f, 0.0f, 1.0f,
    1.0f, 0.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f
  };
  glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, reinterpret_cast<void*>(sizeof(float) * 2));
  glBindVertexArray(0);

  textVertices_.reserve(6 * 6 * 1024);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  return true;
}

void Renderer::Shutdown() {
  lineShader_.Destroy();
  particleShader_.Destroy();
  textShader_.Destroy();
  cameraShader_.Destroy();

  if (lineVbo_ != 0) glDeleteBuffers(1, &lineVbo_);
  if (lineVao_ != 0) glDeleteVertexArrays(1, &lineVao_);
  if (particleVbo_ != 0) glDeleteBuffers(1, &particleVbo_);
  if (particleVao_ != 0) glDeleteVertexArrays(1, &particleVao_);
  if (textVbo_ != 0) glDeleteBuffers(1, &textVbo_);
  if (textVao_ != 0) glDeleteVertexArrays(1, &textVao_);
  if (cameraVbo_ != 0) glDeleteBuffers(1, &cameraVbo_);
  if (cameraVao_ != 0) glDeleteVertexArrays(1, &cameraVao_);
  if (cameraTexture_ != 0) glDeleteTextures(1, &cameraTexture_);

  lineVbo_ = 0;
  lineVao_ = 0;
  particleVbo_ = 0;
  particleVao_ = 0;
  textVbo_ = 0;
  textVao_ = 0;
  cameraVbo_ = 0;
  cameraVao_ = 0;
  cameraTexture_ = 0;
}

void Renderer::UpdateViewport(int width, int height) {
  width_ = std::max(1, width);
  height_ = std::max(1, height);
  glViewport(0, 0, width_, height_);
}

void Renderer::BeginFrame(int width, int height) {
  if (width != width_ || height != height_) {
    UpdateViewport(width, height);
  }
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::EndFrame() {
}

void Renderer::DrawPolyline(const Vec2* points, int count, const Color& color, float thickness, bool closed) {
  if (count < 2 || points == nullptr) {
    return;
  }

  lineShader_.Use();
  glBindVertexArray(lineVao_);
  glBindBuffer(GL_ARRAY_BUFFER, lineVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(Vec2) * count, points, GL_DYNAMIC_DRAW);

  const GLint colorLoc = lineShader_.GetUniform("uColor");
  glUniform4f(colorLoc, color.r, color.g, color.b, color.a);
  glLineWidth(thickness);

  glDrawArrays(closed ? GL_LINE_LOOP : GL_LINE_STRIP, 0, count);
  glBindVertexArray(0);
}

void Renderer::DrawLineSegment(const Vec2& a, const Vec2& b, const Color& color, float thickness) {
  const Vec2 points[2] = {a, b};
  DrawPolyline(points, 2, color, thickness, false);
}

void Renderer::DrawPoints(const Vec2* points, int count, const Color& color, float size) {
  if (count <= 0 || points == nullptr) {
    return;
  }

  lineShader_.Use();
  glBindVertexArray(lineVao_);
  glBindBuffer(GL_ARRAY_BUFFER, lineVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(Vec2) * count, points, GL_DYNAMIC_DRAW);

  const GLint colorLoc = lineShader_.GetUniform("uColor");
  glUniform4f(colorLoc, color.r, color.g, color.b, color.a);
  glPointSize(size);
  glDrawArrays(GL_POINTS, 0, count);
  glBindVertexArray(0);
}

void Renderer::DrawParticles(const ParticleVertex* vertices, size_t count) {
  if (count == 0 || vertices == nullptr) {
    return;
  }

  particleShader_.Use();
  glBindVertexArray(particleVao_);
  glBindBuffer(GL_ARRAY_BUFFER, particleVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(ParticleVertex) * count, vertices, GL_DYNAMIC_DRAW);
  glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(count));
  glBindVertexArray(0);
}

void Renderer::DrawText(float xPixels, float yPixels, float scale, const Color& color, const char* text) {
  if (text == nullptr || scale <= 0.0f) {
    return;
  }

  textVertices_.clear();

  float x = xPixels;
  float y = yPixels;

  const float pixelW = scale;
  const float pixelH = scale;
  const float advance = 6.0f * scale;
  const float lineHeight = 8.0f * scale;

  for (const char* p = text; *p != '\0'; ++p) {
    char c = *p;
    if (c == '\n') {
      x = xPixels;
      y += lineHeight;
      continue;
    }
    if (c >= 'a' && c <= 'z') {
      c = static_cast<char>(c - 32);
    }

    const auto& glyph = FindGlyph(c);
    for (int row = 0; row < 7; ++row) {
      const uint8_t bits = glyph[static_cast<size_t>(row)];
      for (int col = 0; col < 5; ++col) {
        if ((bits & (1 << (4 - col))) == 0) {
          continue;
        }
        const float px = x + col * pixelW;
        const float py = y + row * pixelH;

        const float x0 = px / static_cast<float>(width_);
        const float y0 = py / static_cast<float>(height_);
        const float x1 = (px + pixelW) / static_cast<float>(width_);
        const float y1 = (py + pixelH) / static_cast<float>(height_);

        const float verts[] = {
          x0, y0, color.r, color.g, color.b, color.a,
          x1, y0, color.r, color.g, color.b, color.a,
          x1, y1, color.r, color.g, color.b, color.a,
          x0, y0, color.r, color.g, color.b, color.a,
          x1, y1, color.r, color.g, color.b, color.a,
          x0, y1, color.r, color.g, color.b, color.a
        };
        textVertices_.insert(textVertices_.end(), std::begin(verts), std::end(verts));
      }
    }

    x += advance;
  }

  if (textVertices_.empty()) {
    return;
  }

  textShader_.Use();
  glBindVertexArray(textVao_);
  glBindBuffer(GL_ARRAY_BUFFER, textVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(float) * textVertices_.size(), textVertices_.data(), GL_DYNAMIC_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(textVertices_.size() / 6));
  glBindVertexArray(0);
}

void Renderer::DrawSolidRect(float xPixels, float yPixels, float widthPixels, float heightPixels, const Color& color) {
  if (widthPixels <= 0.0f || heightPixels <= 0.0f) {
    return;
  }

  const float x0 = xPixels / static_cast<float>(width_);
  const float y0 = yPixels / static_cast<float>(height_);
  const float x1 = (xPixels + widthPixels) / static_cast<float>(width_);
  const float y1 = (yPixels + heightPixels) / static_cast<float>(height_);

  const Vec2 verts[6] = {
    {x0, y0}, {x1, y0}, {x1, y1},
    {x0, y0}, {x1, y1}, {x0, y1}
  };

  lineShader_.Use();
  glBindVertexArray(lineVao_);
  glBindBuffer(GL_ARRAY_BUFFER, lineVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_DYNAMIC_DRAW);

  const GLint colorLoc = lineShader_.GetUniform("uColor");
  glUniform4f(colorLoc, color.r, color.g, color.b, color.a);
  glDrawArrays(GL_TRIANGLES, 0, 6);
  glBindVertexArray(0);
}

void Renderer::EnsureCameraTexture(int width, int height) {
  if (cameraTexture_ == 0) {
    glGenTextures(1, &cameraTexture_);
    glBindTexture(GL_TEXTURE_2D, cameraTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, nullptr);
    return;
  }

  glBindTexture(GL_TEXTURE_2D, cameraTexture_);
  GLint texWidth = 0;
  GLint texHeight = 0;
  glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &texWidth);
  glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &texHeight);
  if (texWidth != width || texHeight != height) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, nullptr);
  }
}

void Renderer::DrawCameraFrame(const cv::Mat& bgrFrame, float xPixels, float yPixels, float widthPixels,
                               float heightPixels, float cornerRadiusPixels) {
  if (bgrFrame.empty()) {
    return;
  }

  EnsureCameraTexture(bgrFrame.cols, bgrFrame.rows);

  glBindTexture(GL_TEXTURE_2D, cameraTexture_);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, bgrFrame.cols, bgrFrame.rows, GL_BGR, GL_UNSIGNED_BYTE, bgrFrame.data);

  const float x0 = xPixels / static_cast<float>(width_);
  const float y0 = yPixels / static_cast<float>(height_);
  const float x1 = (xPixels + widthPixels) / static_cast<float>(width_);
  const float y1 = (yPixels + heightPixels) / static_cast<float>(height_);
  const float quad[] = {
    x0, y0, 0.0f, 1.0f,
    x1, y0, 1.0f, 1.0f,
    x1, y1, 1.0f, 0.0f,
    x0, y0, 0.0f, 1.0f,
    x1, y1, 1.0f, 0.0f,
    x0, y1, 0.0f, 0.0f
  };

  glBindVertexArray(cameraVao_);
  glBindBuffer(GL_ARRAY_BUFFER, cameraVbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_DYNAMIC_DRAW);

  cameraShader_.Use();
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, cameraTexture_);
  glUniform1i(cameraShader_.GetUniform("uTex"), 0);
  glUniform2f(cameraShader_.GetUniform("uViewport"), static_cast<float>(width_), static_cast<float>(height_));
  glUniform2f(cameraShader_.GetUniform("uRectMin"), x0, y0);
  glUniform2f(cameraShader_.GetUniform("uRectSize"), x1 - x0, y1 - y0);
  glUniform1f(cameraShader_.GetUniform("uCornerRadius"), cornerRadiusPixels);

  glDrawArrays(GL_TRIANGLES, 0, 6);
  glBindVertexArray(0);
}
