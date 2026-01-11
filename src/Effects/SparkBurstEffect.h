#pragma once

#include "Effects/EffectBase.h"
#include "Effects/ParticleSystem.h"
#include "GestureRecognizer.h"

class SparkBurstEffect : public EffectBase {
public:
  SparkBurstEffect();

  void update(float dt, const HandState& hand, const GestureState& gesture) override;
  void render(Renderer& renderer) override;
  void reset() override;
  void setIntensity(float intensity) override;

private:
  void TriggerBurst(const Vec2& position, float intensity);

  ParticleSystem particles_;
  FastRng rng_;
  float baseIntensity_ = 1.0f;
  double lastBurstTime_ = 0.0;
};