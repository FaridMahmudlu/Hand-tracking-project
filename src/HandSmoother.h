#pragma once

#include <array>

#include "HandState.h"

class HandSmoother {
public:
  HandSmoother();

  HandState Update(const HandState& raw, double timestampSec);
  void Reset();

  void SetParams(float minCutoff, float beta, float dCutoff);

private:
  struct OneEuroFilter {
    bool initialized = false;
    float prevValue = 0.0f;
    float prevDerivative = 0.0f;
    double prevTime = 0.0;

    float Filter(float value, double timestamp, float minCutoff, float beta, float dCutoff);
  };

  float minCutoff_ = 1.0f;
  float beta_ = 0.02f;
  float dCutoff_ = 1.0f;

  std::array<OneEuroFilter, 42> filters_{};
  bool hasLast_ = false;
  HandState lastSmoothed_{};
  HandState lastValid_{};
  double lastTimestamp_ = 0.0;
  double lastSeenTime_ = 0.0;
  Vec2 lastPalm_{};
};