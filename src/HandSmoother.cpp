#include "HandSmoother.h"

#include <algorithm>
#include <cmath>

namespace {

float Alpha(float cutoff, double dt) {
  const float tau = 1.0f / (2.0f * 3.1415926f * cutoff);
  return 1.0f / (1.0f + static_cast<float>(tau / dt));
}

Vec2 PalmCenterFromLandmarks(const std::array<Vec2, 21>& lm) {
  Vec2 sum{};
  sum = sum + lm[0];
  sum = sum + lm[5];
  sum = sum + lm[9];
  sum = sum + lm[13];
  sum = sum + lm[17];
  return sum * (1.0f / 5.0f);
}

}

HandSmoother::HandSmoother() = default;

void HandSmoother::SetParams(float minCutoff, float beta, float dCutoff) {
  minCutoff_ = minCutoff;
  beta_ = beta;
  dCutoff_ = dCutoff;
}

void HandSmoother::Reset() {
  for (auto& filter : filters_) {
    filter.initialized = false;
    filter.prevValue = 0.0f;
    filter.prevDerivative = 0.0f;
    filter.prevTime = 0.0;
  }
  hasLast_ = false;
  lastTimestamp_ = 0.0;
  lastSeenTime_ = 0.0;
}

float HandSmoother::OneEuroFilter::Filter(float value, double timestamp, float minCutoff, float beta, float dCutoff) {
  if (!initialized) {
    initialized = true;
    prevValue = value;
    prevDerivative = 0.0f;
    prevTime = timestamp;
    return value;
  }

  const double dt = std::max(1e-6, timestamp - prevTime);
  const float derivative = (value - prevValue) / static_cast<float>(dt);
  const float edx = prevDerivative + (derivative - prevDerivative) * Alpha(dCutoff, dt);
  const float cutoff = minCutoff + beta * std::abs(edx);
  const float filtered = prevValue + (value - prevValue) * Alpha(cutoff, dt);

  prevValue = filtered;
  prevDerivative = edx;
  prevTime = timestamp;
  return filtered;
}

HandState HandSmoother::Update(const HandState& raw, double timestampSec) {
  HandState out = raw;
  out.timestamp = timestampSec;

  if (!raw.detected) {
    if (hasLast_) {
      const double since = timestampSec - lastSeenTime_;
      const double fadeOut = 0.4;
      if (since < fadeOut) {
        out = lastValid_;
        out.confidence = static_cast<float>(std::max(0.0, 1.0 - since / fadeOut)) * lastValid_.confidence;
        out.detected = true;
        out.timestamp = timestampSec;
        return out;
      }
    }
    out.detected = false;
    out.confidence = 0.0f;
    return out;
  }

  const float lowConf = 0.3f;
  const float highConf = 0.7f;
  float blend = 1.0f;
  if (hasLast_ && raw.confidence < highConf) {
    blend = Clamp((raw.confidence - lowConf) / (highConf - lowConf), 0.0f, 1.0f);
  }

  for (size_t i = 0; i < raw.landmarks2D.size(); ++i) {
    const float fx = filters_[i * 2 + 0].Filter(raw.landmarks2D[i].x, timestampSec, minCutoff_, beta_, dCutoff_);
    const float fy = filters_[i * 2 + 1].Filter(raw.landmarks2D[i].y, timestampSec, minCutoff_, beta_, dCutoff_);
    Vec2 filtered{fx, fy};
    if (hasLast_) {
      filtered = Lerp(lastValid_.landmarks2D[i], filtered, blend);
    }
    out.landmarks2D[i] = filtered;
  }

  out.wrist = out.landmarks2D[0];
  out.indexTip = out.landmarks2D[8];
  out.thumbTip = out.landmarks2D[4];
  out.palmCenter = PalmCenterFromLandmarks(out.landmarks2D);

  if (hasLast_) {
    const double dt = std::max(1e-6, timestampSec - lastTimestamp_);
    const Vec2 vel = (out.palmCenter - lastPalm_) * static_cast<float>(1.0 / dt);
    out.palmVelocity = Lerp(lastSmoothed_.palmVelocity, vel, 0.5f);
  } else {
    out.palmVelocity = Vec2{0.0f, 0.0f};
  }

  out.detected = true;
  out.confidence = raw.confidence;

  lastSmoothed_ = out;
  lastValid_ = out;
  lastPalm_ = out.palmCenter;
  lastTimestamp_ = timestampSec;
  lastSeenTime_ = timestampSec;
  hasLast_ = true;

  return out;
}
