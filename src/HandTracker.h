#pragma once

#include <memory>
#include <string>

#include <opencv2/opencv.hpp>

#include "HandState.h"

#include "mediapipe/tasks/cc/vision/hand_landmarker/hand_landmarker.h"

class HandTracker {
public:
  ~HandTracker();

  struct Config {
    std::string modelPath;
    bool useGpu = false;
    int maxHands = 1;
    float minDetectionConfidence = 0.5f;
    float minPresenceConfidence = 0.5f;
    float minTrackingConfidence = 0.5f;
  };

  bool Init(const Config& config);
  bool IsInitialized() const;

  HandState Process(const cv::Mat& bgrFrame, double timestampSec, HandState* secondary = nullptr);

private:
  std::unique_ptr<mediapipe::tasks::vision::hand_landmarker::HandLandmarker> landmarker_;
  cv::Mat rgb_;
};
