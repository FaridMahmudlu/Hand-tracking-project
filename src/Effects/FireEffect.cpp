#include "Effects/FireEffect.h"

#include <algorithm>
#include <cmath>

FireEffect::FireEffect()
    : particles_(6000) {
  particles_.SetGravity(Vec2{0.0f, 0.3f});
  particles_.SetDrag(0.4f);
}

void FireEffect::setIntensity(float intensity) {
  baseIntensity_ = Clamp(intensity, 0.0f, 1.0f);
}

void FireEffect::reset() {
  particles_.Reset();
  intensity_ = 0.0f;
  emissionAccumulator_ = 0.0f;
}

void FireEffect::update(float dt, const HandState& hand, const GestureState& gesture) {
  const float trigger = gesture.handUp ? 1.0f : 0.0f;
  float target = std::max(baseIntensity_, trigger);
  if (!hand.detected) {
    target = 0.0f;
  }
  target = Clamp(target + gesture.pinchStrength * 0.5f, 0.0f, 1.0f);

  const float response = 6.0f;
  intensity_ = intensity_ + (target - intensity_) * std::min(1.0f, dt * response);

  particles_.Update(dt);

  if (intensity_ <= 0.001f || !hand.detected) {
    return;
  }

  Vec2 dir = Normalize(hand.palmVelocity);
  if (Length(dir) < 0.01f) {
    dir = Vec2{0.0f, -1.0f};
  }
  const float speedBase = 0.3f + Length(hand.palmVelocity) * 1.5f;
  const Vec2 emitPos = hand.palmCenter + dir * 0.05f;

  emissionAccumulator_ += emissionRate_ * intensity_ * dt;
  int spawnCount = static_cast<int>(emissionAccumulator_);
  emissionAccumulator_ -= static_cast<float>(spawnCount);

  for (int i = 0; i < spawnCount; ++i) {
    Particle* p = particles_.Spawn();
    if (!p) {
      break;
    }

    const float angle = rng_.Range(-0.6f, 0.6f);
    const float cosA = std::cos(angle);
    const float sinA = std::sin(angle);
    Vec2 spread{dir.x * cosA - dir.y * sinA, dir.x * sinA + dir.y * cosA};

    p->position = emitPos + Vec2{rng_.Range(-0.01f, 0.01f), rng_.Range(-0.01f, 0.01f)};
    p->velocity = spread * (speedBase + rng_.Range(0.0f, 0.6f)) + Vec2{rng_.Range(-0.08f, 0.08f), rng_.Range(-0.05f, 0.05f)};
    p->maxLife = rng_.Range(0.4f, 0.9f);
    p->life = p->maxLife;
    p->size = rng_.Range(10.0f, 22.0f);
    p->color = Color{1.0f, rng_.Range(0.35f, 0.6f), 0.1f, 0.85f};
  }
}

void FireEffect::render(Renderer& renderer) {
  particles_.Render(renderer);
}
