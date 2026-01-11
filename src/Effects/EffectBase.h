#pragma once

class Renderer;
struct HandState;
struct GestureState;

class EffectBase {
public:
  virtual ~EffectBase() = default;
  virtual void update(float dt, const HandState& hand, const GestureState& gesture) = 0;
  virtual void render(Renderer& renderer) = 0;
  virtual void reset() = 0;
  virtual void setIntensity(float intensity) = 0;
};