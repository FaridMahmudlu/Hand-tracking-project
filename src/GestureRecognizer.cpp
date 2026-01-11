#include "GestureRecognizer.h"

#include <algorithm>
#include <cmath>

namespace {

float Distance(const Vec2& a, const Vec2& b) {
  return Length(a - b);
}

float FingerExtension(const std::array<Vec2, 21>& lm, int tip, int mcp, float palmSize) {
  const float d = Distance(lm[tip], lm[mcp]);
  return (palmSize > 1e-5f) ? d / palmSize : 0.0f;
}

}

GestureRecognizer::GestureRecognizer() = default;

void GestureRecognizer::Reset() {
  openness_ = 0.0f;
  lastOpenness_ = 0.0f;
  wasFist_ = false;
  pinchActive_ = false;
  lastUpdateTime_ = 0.0;
  lastFistTime_ = 0.0;
  lastFistTrigger_ = 0.0;
  lastSwipeTime_ = 0.0;
  lastHandUpTime_ = 0.0;
}

GestureState GestureRecognizer::Update(const HandState& hand, double timestampSec) {
  GestureState state;

  if (!hand.detected) {
    lastUpdateTime_ = timestampSec;
    pinchActive_ = false;
    wasFist_ = false;
    return state;
  }

  const auto& lm = hand.landmarks2D;
  const float palmSize = std::max(Length(lm[0] - lm[9]), 1e-4f);
  const float indexExt = FingerExtension(lm, 8, 5, palmSize);
  const float middleExt = FingerExtension(lm, 12, 9, palmSize);
  const float ringExt = FingerExtension(lm, 16, 13, palmSize);
  const float pinkyExt = FingerExtension(lm, 20, 17, palmSize);

  const float opennessRaw = (indexExt + middleExt + ringExt + pinkyExt) * 0.25f;
  const float alpha = 0.2f;
  openness_ = openness_ + (opennessRaw - openness_) * alpha;

  const double dt = (lastUpdateTime_ > 0.0) ? (timestampSec - lastUpdateTime_) : 0.0;
  const float opennessVelocity = (dt > 1e-6) ? (openness_ - lastOpenness_) / static_cast<float>(dt) : 0.0f;
  lastOpenness_ = openness_;
  lastUpdateTime_ = timestampSec;

  const float fistThreshold = 0.55f;
  const float openThreshold = 0.85f;
  const bool isFist = openness_ < fistThreshold;
  const bool isOpen = openness_ > openThreshold;

  if (isFist && !wasFist_) {
    wasFist_ = true;
    lastFistTime_ = timestampSec;
  }

  const double fistWindow = 0.35;
  const double fistCooldown = 0.5;
  if (wasFist_ && isOpen && opennessVelocity > 1.5f && (timestampSec - lastFistTime_ <= fistWindow) &&
      (timestampSec - lastFistTrigger_ > fistCooldown)) {
    state.fistOpen = true;
    state.triggeredName = "FistOpen";
    lastFistTrigger_ = timestampSec;
    wasFist_ = false;
  }

  if (!isFist && isOpen) {
    wasFist_ = false;
  }

  const float pinchDist = Distance(lm[4], lm[8]) / palmSize;
  const float pinchMax = 0.6f;
  const float pinchStrength = 1.0f - Clamp(pinchDist / pinchMax, 0.0f, 1.0f);
  state.pinchStrength = pinchStrength;

  const float pinchOn = 0.65f;
  const float pinchOff = 0.35f;
  if (!pinchActive_ && pinchStrength > pinchOn) {
    pinchActive_ = true;
  } else if (pinchActive_ && pinchStrength < pinchOff) {
    pinchActive_ = false;
    state.pinchReleased = true;
  }
  state.pinchActive = pinchActive_;

  const bool indexUp = indexExt > 0.75f;
  const bool middleUp = middleExt > 0.75f;
  const bool ringDown = ringExt < 0.6f;
  const bool pinkyDown = pinkyExt < 0.6f;
  state.drawActive = indexUp && middleUp && ringDown && pinkyDown;

  const float speed = Length(hand.palmVelocity);
  const float handUpSpeed = 0.9f;
  const float handUpVel = -0.9f;
  const double handUpCooldown = 0.4;
  if (hand.palmVelocity.y < handUpVel && speed > handUpSpeed && (timestampSec - lastHandUpTime_ > handUpCooldown)) {
    state.handUp = true;
    state.triggeredName = "HandUp";
    lastHandUpTime_ = timestampSec;
  }

  const float swipeSpeed = 1.0f;
  const float swipeVel = 1.0f;
  const double swipeCooldown = 0.5;
  if (std::abs(hand.palmVelocity.x) > swipeVel && speed > swipeSpeed && (timestampSec - lastSwipeTime_ > swipeCooldown)) {
    state.swipeLeft = hand.palmVelocity.x < 0.0f;
    state.swipeRight = hand.palmVelocity.x > 0.0f;
    state.triggeredName = state.swipeLeft ? "SwipeLeft" : "SwipeRight";
    lastSwipeTime_ = timestampSec;
  }

  if (state.drawActive) {
    state.activeName = "TwoFingerDraw";
  } else if (state.pinchActive) {
    state.activeName = "Pinch";
  } else {
    state.activeName = "None";
  }

  return state;
}
