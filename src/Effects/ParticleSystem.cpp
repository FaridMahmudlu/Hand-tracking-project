#include "Effects/ParticleSystem.h"

#include <algorithm>

ParticleSystem::ParticleSystem(size_t capacity) {
  particles_.resize(capacity);
  renderVertices_.resize(capacity);
}

void ParticleSystem::Reset() {
  aliveCount_ = 0;
}

Particle* ParticleSystem::Spawn() {
  if (aliveCount_ >= particles_.size()) {
    return nullptr;
  }
  return &particles_[aliveCount_++];
}

void ParticleSystem::Update(float dt) {
  for (size_t i = 0; i < aliveCount_;) {
    Particle& p = particles_[i];
    p.life -= dt;
    if (p.life <= 0.0f) {
      particles_[i] = particles_[aliveCount_ - 1];
      --aliveCount_;
      continue;
    }

    p.velocity = p.velocity + gravity_ * dt;
    const float dragFactor = std::max(0.0f, 1.0f - drag_ * dt);
    p.velocity = p.velocity * dragFactor;
    p.position = p.position + p.velocity * dt;
    ++i;
  }
}

void ParticleSystem::Render(Renderer& renderer) const {
  if (aliveCount_ == 0) {
    return;
  }

  for (size_t i = 0; i < aliveCount_; ++i) {
    const Particle& p = particles_[i];
    const float t = (p.maxLife > 1e-6f) ? (p.life / p.maxLife) : 0.0f;
    ParticleVertex& v = renderVertices_[i];
    v.x = p.position.x;
    v.y = p.position.y;
    v.size = p.size;
    v.r = p.color.r;
    v.g = p.color.g;
    v.b = p.color.b;
    v.a = p.color.a * t;
  }

  renderer.DrawParticles(renderVertices_.data(), aliveCount_);
}
