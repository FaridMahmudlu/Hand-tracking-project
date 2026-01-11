#include "Effects/ShapeDrawEffect.h"

#include <algorithm>
#include <cmath>

#include "Render/Renderer.h"

ShapeDrawEffect::ShapeDrawEffect() {
  current_.reserve(2048);
  completed_.reserve(2048);
}

void ShapeDrawEffect::setIntensity(float intensity) {
  intensity_ = Clamp(intensity, 0.0f, 1.0f);
}

void ShapeDrawEffect::reset() {
  current_.clear();
  completed_.clear();
  completedAge_ = 0.0f;
  drawing_ = false;
  lastShapeName_ = "None";
}

static float DistanceSq(const Vec2& a, const Vec2& b) {
  const Vec2 d = a - b;
  return Dot(d, d);
}

void ShapeDrawEffect::update(float dt, const HandState& hand, const GestureState& gesture) {
  if (intensity_ <= 0.01f) {
    drawing_ = false;
    current_.clear();
    completed_.clear();
    completedAge_ = 0.0f;
    lastShapeName_ = "None";
    return;
  }

  const float fadeTime = 2.0f;
  completedAge_ += dt;
  if (completedAge_ > fadeTime) {
    completed_.clear();
  }

  const bool shouldDraw = gesture.drawActive && hand.detected;
  if (shouldDraw) {
    if (!drawing_) {
      current_.clear();
      drawing_ = true;
    }
    const Vec2 pos = (hand.landmarks2D[8] + hand.landmarks2D[12]) * 0.5f;
    const float minSpacing = 0.0035f;
    if (current_.empty() || Length(pos - current_.back()) > minSpacing) {
      if (current_.size() < current_.capacity()) {
        current_.push_back(pos);
      }
    }
  } else if (drawing_) {
    drawing_ = false;
    completed_ = current_;
    completedAge_ = 0.0f;
    const ShapeType type = AnalyzeShape(current_);
    switch (type) {
      case ShapeType::Circle: lastShapeName_ = "Circle"; break;
      case ShapeType::Triangle: lastShapeName_ = "Triangle"; break;
      case ShapeType::Rectangle: lastShapeName_ = "Rectangle"; break;
      default: lastShapeName_ = "None"; break;
    }
    current_.clear();
  }
}

ShapeDrawEffect::ShapeType ShapeDrawEffect::AnalyzeShape(const std::vector<Vec2>& points) const {
  if (points.size() < 16) {
    return ShapeType::None;
  }
  const float closeThreshold = 0.02f;
  if (Length(points.front() - points.back()) > closeThreshold) {
    return ShapeType::None;
  }

  Vec2 center{};
  for (const auto& p : points) {
    center = center + p;
  }
  center = center * (1.0f / static_cast<float>(points.size()));

  float mean = 0.0f;
  for (const auto& p : points) {
    mean += std::sqrt(DistanceSq(p, center));
  }
  mean /= static_cast<float>(points.size());

  float var = 0.0f;
  for (const auto& p : points) {
    const float d = std::sqrt(DistanceSq(p, center));
    const float diff = d - mean;
    var += diff * diff;
  }
  var /= static_cast<float>(points.size());

  if (mean > 1e-4f && (var / (mean * mean)) < 0.08f) {
    return ShapeType::Circle;
  }

  const int corners = CountCorners(points);
  if (corners == 3) {
    return ShapeType::Triangle;
  }
  if (corners == 4) {
    return ShapeType::Rectangle;
  }

  return ShapeType::None;
}

int ShapeDrawEffect::CountCorners(const std::vector<Vec2>& points) const {
  const float angleThreshold = 0.6f;
  int corners = 0;
  int lastCorner = -8;

  for (size_t i = 2; i + 2 < points.size(); ++i) {
    const Vec2 a = Normalize(points[i] - points[i - 2]);
    const Vec2 b = Normalize(points[i + 2] - points[i]);
    const float dot = Clamp(Dot(a, b), -1.0f, 1.0f);
    const float angle = std::acos(dot);
    if (angle > angleThreshold && static_cast<int>(i) - lastCorner > 6) {
      ++corners;
      lastCorner = static_cast<int>(i);
    }
  }

  return corners;
}

void ShapeDrawEffect::render(Renderer& renderer) {
  if (intensity_ <= 0.01f) {
    return;
  }

  const float activeScale = drawing_ ? 1.0f : intensity_;
  if (drawing_ && current_.size() > 1) {
    renderer.DrawPolyline(current_.data(), static_cast<int>(current_.size()), Color{0.2f, 1.0f, 0.4f, 0.8f * activeScale}, 2.0f, false);
  }

  if (!completed_.empty() && completedAge_ < 2.0f) {
    const float alpha = std::max(0.0f, 1.0f - completedAge_ / 2.0f);
    renderer.DrawPolyline(completed_.data(), static_cast<int>(completed_.size()), Color{0.2f, 0.7f, 1.0f, alpha * intensity_}, 2.0f, false);
  }
}
