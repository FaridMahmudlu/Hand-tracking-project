#pragma once

#include "Effects/EffectBase.h"
#include "Effects/ParticleSystem.h"
#include "GestureRecognizer.h"

class FireEffect : public EffectBase {
public:
  FireEffect();

  void update(float dt, const HandState& hand, const GestureState& gesture) override;
  void render(Renderer& renderer) override;
  void reset() override;
  void setIntensity(float intensity) override;

private:
  ParticleSystem particles_;
  FastRng rng_;
  float intensity_ = 0.0f;
  float baseIntensity_ = 0.0f;
  float emissionRate_ = 800.0f;
  float emissionAccumulator_ = 0.0f;
};