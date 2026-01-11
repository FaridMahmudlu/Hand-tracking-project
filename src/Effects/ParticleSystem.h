#pragma once

#include <cstdint>
#include <vector>

#include "HandState.h"
#include "Render/Renderer.h"

struct Particle {
  Vec2 position{};
  Vec2 velocity{};
  float life = 0.0f;
  float maxLife = 1.0f;
  float size = 1.0f;
  Color color{};
};

struct FastRng {
  uint32_t state = 0x12345678u;

  uint32_t NextU32() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
  }

  float NextFloat() {
    return static_cast<float>(NextU32() & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
  }

  float Range(float minValue, float maxValue) {
    return minValue + (maxValue - minValue) * NextFloat();
  }
};

class ParticleSystem {
public:
  explicit ParticleSystem(size_t capacity);

  void Reset();
  void Update(float dt);
  void Render(Renderer& renderer) const;

  Particle* Spawn();

  void SetGravity(const Vec2& g) { gravity_ = g; }
  void SetDrag(float d) { drag_ = d; }

  size_t AliveCount() const { return aliveCount_; }
  size_t Capacity() const { return particles_.size(); }

private:
  std::vector<Particle> particles_;
  size_t aliveCount_ = 0;
  Vec2 gravity_{};
  float drag_ = 0.0f;
  mutable std::vector<ParticleVertex> renderVertices_;
};
