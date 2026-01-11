#pragma once

#include <vector>

#include "Effects/EffectBase.h"
#include "GestureRecognizer.h"

class ShapeDrawEffect : public EffectBase {
public:
  ShapeDrawEffect();

  void update(float dt, const HandState& hand, const GestureState& gesture) override;
  void render(Renderer& renderer) override;
  void reset() override;
  void setIntensity(float intensity) override;

  const char* LastShapeName() const { return lastShapeName_; }

private:
  enum class ShapeType {
    None,
    Circle,
    Triangle,
    Rectangle
  };

  ShapeType AnalyzeShape(const std::vector<Vec2>& points) const;
  int CountCorners(const std::vector<Vec2>& points) const;

  std::vector<Vec2> current_;
  std::vector<Vec2> completed_;
  float completedAge_ = 0.0f;
  bool drawing_ = false;
  float intensity_ = 0.0f;
  const char* lastShapeName_ = "None";
};