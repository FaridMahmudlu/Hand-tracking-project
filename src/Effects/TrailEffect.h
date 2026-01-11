#pragma once

#include <array>

#include "Effects/EffectBase.h"
#include "GestureRecognizer.h"
#include "Render/Renderer.h"

class TrailEffect : public EffectBase {
public:
  TrailEffect();

  enum class BrushStyle {
    Ink = 0,
    Glow,
    Dots
  };

  void update(float dt, const HandState& hand, const GestureState& gesture) override;
  void render(Renderer& renderer) override;
  void reset() override;
  void setIntensity(float intensity) override;
  void SetBrushColor(const Color& color);
  void SetBrushStyle(BrushStyle style);

private:
  struct TrailPoint {
    Vec2 pos{};
    float age = 0.0f;
    float thickness = 1.0f;
  };

  void AddPoint(const Vec2& pos, float thickness);

  static constexpr int kMaxPoints = 1024;
  std::array<TrailPoint, kMaxPoints> points_{};
  int head_ = 0;
  int count_ = 0;
  float intensity_ = 0.0f;
  Color brushColor_{0.2f, 0.85f, 1.0f, 0.9f};
  BrushStyle brushStyle_ = BrushStyle::Ink;
  Vec2 lastPos_{};
  bool hasLast_ = false;
};
