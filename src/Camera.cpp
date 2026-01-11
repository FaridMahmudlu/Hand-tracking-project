#include "Camera.h"

#include <chrono>

#include "Log.h"

namespace {

double NowSeconds() {
  using clock = std::chrono::steady_clock;
  return std::chrono::duration<double>(clock::now().time_since_epoch()).count();
}

}

Camera::Camera() = default;

Camera::~Camera() {
  Stop();
}

bool Camera::Start(int index, int width, int height, int fps) {
  if (running_.load()) {
    return true;
  }

  if (!cap_.open(index, cv::CAP_DSHOW)) {
    if (!cap_.open(index, cv::CAP_ANY)) {
      LOG_ERROR("Failed to open camera index %d", index);
      return false;
    }
  }

  cap_.set(cv::CAP_PROP_FRAME_WIDTH, width);
  cap_.set(cv::CAP_PROP_FRAME_HEIGHT, height);
  cap_.set(cv::CAP_PROP_FPS, fps);
  cap_.set(cv::CAP_PROP_BUFFERSIZE, 1);

  running_.store(true);
  thread_ = std::thread(&Camera::CaptureLoop, this);
  return true;
}

void Camera::Stop() {
  if (!running_.load()) {
    return;
  }
  running_.store(false);
  if (thread_.joinable()) {
    thread_.join();
  }
  if (cap_.isOpened()) {
    cap_.release();
  }
}

bool Camera::IsRunning() const {
  return running_.load();
}

bool Camera::GetLatestFrame(cv::Mat& outBgr, double& timestampSec) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (latestFrame_.empty()) {
    return false;
  }
  if (outBgr.empty() || outBgr.size() != latestFrame_.size() || outBgr.type() != latestFrame_.type()) {
    outBgr.create(latestFrame_.size(), latestFrame_.type());
  }
  latestFrame_.copyTo(outBgr);
  timestampSec = latestTimestamp_;
  return true;
}

void Camera::CaptureLoop() {
  cv::Mat frame;
  while (running_.load()) {
    if (!cap_.read(frame)) {
      LOG_WARN("Camera frame read failed");
      continue;
    }

    const double ts = NowSeconds();
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (latestFrame_.empty() || latestFrame_.size() != frame.size() || latestFrame_.type() != frame.type()) {
        latestFrame_.create(frame.size(), frame.type());
      }
      frame.copyTo(latestFrame_);
      latestTimestamp_ = ts;
    }
  }
}
