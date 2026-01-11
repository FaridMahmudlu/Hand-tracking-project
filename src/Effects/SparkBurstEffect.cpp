#include "Effects/SparkBurstEffect.h"

#include <algorithm>
#include <cmath>

SparkBurstEffect::SparkBurstEffect()
    : particles_(3000) {
  particles_.SetGravity(Vec2{0.0f, 0.8f});
  particles_.SetDrag(0.2f);
}

void SparkBurstEffect::setIntensity(float intensity) {
  baseIntensity_ = Clamp(intensity, 0.0f, 2.0f);
}

void SparkBurstEffect::reset() {
  particles_.Reset();
  lastBurstTime_ = 0.0;
}

void SparkBurstEffect::TriggerBurst(const Vec2& position, float intensity) {
  const int count = static_cast<int>(180 * intensity);
  for (int i = 0; i < count; ++i) {
    Particle* p = particles_.Spawn();
    if (!p) {
      break;
    }
    const float angle = rng_.Range(0.0f, 6.2831853f);
    const float speed = rng_.Range(0.6f, 1.6f) * intensity;
    Vec2 dir{std::cos(angle), std::sin(angle)};
    p->position = position + Vec2{rng_.Range(-0.01f, 0.01f), rng_.Range(-0.01f, 0.01f)};
    p->velocity = dir * speed;
    p->maxLife = rng_.Range(0.6f, 1.2f);
    p->life = p->maxLife;
    p->size = rng_.Range(4.0f, 10.0f);
    p->color = Color{1.0f, rng_.Range(0.7f, 1.0f), 0.2f, 0.9f};
  }
}

void SparkBurstEffect::update(float dt, const HandState& hand, const GestureState& gesture) {
  particles_.Update(dt);

  if (!hand.detected || baseIntensity_ <= 0.01f) {
    return;
  }

  const double now = hand.timestamp;
  const double cooldown = 0.2;
  const bool trigger = gesture.drawActive;
  if (trigger && (now - lastBurstTime_ > cooldown)) {
    Vec2 dir = Normalize(hand.palmVelocity);
    if (Length(dir) < 0.01f) {
      dir = Vec2{0.0f, -1.0f};
    }
    const Vec2 origin = hand.palmCenter + dir * 0.05f;
    TriggerBurst(origin, baseIntensity_);
    lastBurstTime_ = now;
  }
}

void SparkBurstEffect::render(Renderer& renderer) {
  particles_.Render(renderer);
}
