#include "Effects/TrailEffect.h"

#include <algorithm>

#include "Render/Renderer.h"

TrailEffect::TrailEffect() = default;

void TrailEffect::setIntensity(float intensity) {
  intensity_ = Clamp(intensity, 0.0f, 1.0f);
}

void TrailEffect::SetBrushColor(const Color& color) {
  brushColor_ = color;
}

void TrailEffect::SetBrushStyle(BrushStyle style) {
  brushStyle_ = style;
}

void TrailEffect::reset() {
  head_ = 0;
  count_ = 0;
  hasLast_ = false;
}

void TrailEffect::AddPoint(const Vec2& pos, float thickness) {
  int index = (head_ + count_) % kMaxPoints;
  points_[index].pos = pos;
  points_[index].age = 0.0f;
  points_[index].thickness = thickness;

  if (count_ < kMaxPoints) {
    ++count_;
  } else {
    head_ = (head_ + 1) % kMaxPoints;
  }
}

void TrailEffect::update(float dt, const HandState& hand, const GestureState& gesture) {
  (void)gesture;
  const float lifetime = 1.2f;

  for (int i = 0; i < count_; ++i) {
    int idx = (head_ + i) % kMaxPoints;
    points_[idx].age += dt;
  }

  while (count_ > 0 && points_[head_].age > lifetime) {
    head_ = (head_ + 1) % kMaxPoints;
    --count_;
  }

  if (!hand.detected || intensity_ <= 0.01f) {
    hasLast_ = false;
    return;
  }

  const Vec2 pos = hand.indexTip;
  if (!hasLast_) {
    AddPoint(pos, 3.0f);
    lastPos_ = pos;
    hasLast_ = true;
    return;
  }

  const float dist = Length(pos - lastPos_);
  const float minSpacing = 0.004f;
  if (dist >= minSpacing) {
    const float speed = dist / std::max(dt, 1e-5f);
    float baseThickness = 2.2f;
    if (brushStyle_ == BrushStyle::Glow) {
      baseThickness = 2.8f;
    } else if (brushStyle_ == BrushStyle::Dots) {
      baseThickness = 3.6f;
    }
    const float thickness = baseThickness + Clamp(speed * 7.0f, 0.0f, 6.0f);
    const int steps = std::min(4, static_cast<int>(dist / minSpacing));
    for (int i = 1; i <= steps; ++i) {
      const float t = static_cast<float>(i) / static_cast<float>(steps + 1);
      AddPoint(Lerp(lastPos_, pos, t), thickness);
    }
    AddPoint(pos, thickness);
    lastPos_ = pos;
  }
}

void TrailEffect::render(Renderer& renderer) {
  if (count_ < 2) {
    return;
  }

  const float lifetime = 1.2f;
  if (brushStyle_ == BrushStyle::Dots) {
    for (int i = 0; i < count_; ++i) {
      const int idx = (head_ + i) % kMaxPoints;
      const TrailPoint& p = points_[idx];
      const float alpha = std::max(0.0f, 1.0f - p.age / lifetime);
      Color color{brushColor_.r, brushColor_.g, brushColor_.b, alpha * brushColor_.a};
      renderer.DrawPoints(&p.pos, 1, color, p.thickness * 1.4f);
    }
    return;
  }

  for (int i = 0; i < count_ - 1; ++i) {
    const int idx0 = (head_ + i) % kMaxPoints;
    const int idx1 = (head_ + i + 1) % kMaxPoints;
    const TrailPoint& p0 = points_[idx0];
    const TrailPoint& p1 = points_[idx1];
    const float alpha = std::max(0.0f, 1.0f - p0.age / lifetime);
    Color color{brushColor_.r, brushColor_.g, brushColor_.b, alpha * brushColor_.a};
    if (brushStyle_ == BrushStyle::Glow) {
      Color glow{brushColor_.r, brushColor_.g, brushColor_.b, alpha * brushColor_.a * 0.35f};
      renderer.DrawLineSegment(p0.pos, p1.pos, glow, p0.thickness * 2.2f);
    }
    renderer.DrawLineSegment(p0.pos, p1.pos, color, p0.thickness);
  }
}
