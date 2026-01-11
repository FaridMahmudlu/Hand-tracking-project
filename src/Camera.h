#pragma once

#include <atomic>
#include <mutex>
#include <thread>

#include <opencv2/opencv.hpp>

class Camera {
public:
  Camera();
  ~Camera();

  bool Start(int index, int width, int height, int fps);
  void Stop();

  bool GetLatestFrame(cv::Mat& outBgr, double& timestampSec);
  bool IsRunning() const;

private:
  void CaptureLoop();

  std::atomic<bool> running_{};
  std::thread thread_;
  cv::VideoCapture cap_;
  std::mutex mutex_;
  cv::Mat latestFrame_;
  double latestTimestamp_ = 0.0;
};