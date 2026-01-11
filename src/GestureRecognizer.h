#pragma once

#include "HandState.h"

struct GestureState {
  bool handUp = false;
  bool fistOpen = false;
  bool pinchActive = false;
  bool pinchReleased = false;
  bool drawActive = false;
  bool swipeLeft = false;
  bool swipeRight = false;
  float pinchStrength = 0.0f;
  const char* activeName = "None";
  const char* triggeredName = "None";
};

class GestureRecognizer {
public:
  GestureRecognizer();

  GestureState Update(const HandState& hand, double timestampSec);
  void Reset();

private:
  float openness_ = 0.0f;
  float lastOpenness_ = 0.0f;
  bool wasFist_ = false;
  bool pinchActive_ = false;
  double lastUpdateTime_ = 0.0;
  double lastFistTime_ = 0.0;
  double lastFistTrigger_ = 0.0;
  double lastSwipeTime_ = 0.0;
  double lastHandUpTime_ = 0.0;
};
