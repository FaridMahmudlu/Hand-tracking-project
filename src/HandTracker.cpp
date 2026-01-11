#include "HandTracker.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

#include "Log.h"

#include "mediapipe/framework/formats/classification.pb.h"
#include "mediapipe/framework/formats/image.h"
#include "mediapipe/framework/formats/image_frame.h"
#include "mediapipe/framework/formats/landmark.pb.h"
#include "mediapipe/tasks/cc/core/base_options.h"
#include "mediapipe/tasks/cc/vision/core/running_mode.h"
#include "mediapipe/tasks/cc/vision/hand_landmarker/hand_landmarker.h"

using mediapipe::tasks::core::BaseOptions;
using mediapipe::tasks::vision::core::RunningMode;
using mediapipe::tasks::vision::hand_landmarker::HandLandmarker;
using mediapipe::tasks::vision::hand_landmarker::HandLandmarkerOptions;

namespace {

HandState BuildState(const mediapipe::tasks::vision::hand_landmarker::HandLandmarkerResult& result,
                     size_t index, float score, double timestampSec) {
  HandState state;
  state.timestamp = timestampSec;

  if (index >= result.hand_landmarks.size()) {
    return state;
  }

  const auto& landmarks = result.hand_landmarks[index].landmarks;
  if (landmarks.size() < 21) {
    return state;
  }

  state.detected = true;
  state.confidence = (score > 0.0f) ? score : 1.0f;
  for (int i = 0; i < 21; ++i) {
    const auto& lm = landmarks[static_cast<size_t>(i)];
    state.landmarks2D[i] = Vec2{lm.x, lm.y};
  }

  if (index < result.handedness.size() && !result.handedness[index].categories.empty()) {
    const auto& cls = result.handedness[index].categories[0];
    const std::string* label = nullptr;
    if (cls.category_name.has_value()) {
      label = &cls.category_name.value();
    } else if (cls.display_name.has_value()) {
      label = &cls.display_name.value();
    }
    if (label) {
      if (*label == "Left") {
        state.handedness = Handedness::Left;
      } else if (*label == "Right") {
        state.handedness = Handedness::Right;
      }
    }
  }

  return state;
}

}

HandTracker::~HandTracker() = default;

bool HandTracker::Init(const Config& config) {
  auto options = std::make_unique<HandLandmarkerOptions>();
  options->base_options.model_asset_path = config.modelPath;
  #if defined(USE_MEDIAPIPE_GPU)
  options->base_options.delegate = config.useGpu ? BaseOptions::Delegate::GPU : BaseOptions::Delegate::CPU;
  #else
  if (config.useGpu) {
    LOG_WARN("GPU delegate requested but USE_MEDIAPIPE_GPU is not enabled. Falling back to CPU.");
  }
  options->base_options.delegate = BaseOptions::Delegate::CPU;
  #endif
  options->running_mode = RunningMode::VIDEO;
  options->num_hands = config.maxHands;
  options->min_hand_detection_confidence = config.minDetectionConfidence;
  options->min_hand_presence_confidence = config.minPresenceConfidence;
  options->min_tracking_confidence = config.minTrackingConfidence;

  auto status_or_landmarker = HandLandmarker::Create(std::move(options));
  if (!status_or_landmarker.ok()) {
    LOG_ERROR("Failed to create HandLandmarker: %s", status_or_landmarker.status().ToString().c_str());
    return false;
  }

  landmarker_ = std::move(status_or_landmarker.value());
  return true;
}

bool HandTracker::IsInitialized() const {
  return landmarker_ != nullptr;
}

HandState HandTracker::Process(const cv::Mat& bgrFrame, double timestampSec, HandState* secondary) {
  HandState primary;
  primary.timestamp = timestampSec;
  if (secondary) {
    *secondary = HandState{};
    secondary->timestamp = timestampSec;
  }

  if (!landmarker_ || bgrFrame.empty()) {
    return primary;
  }

  if (rgb_.empty() || rgb_.size() != bgrFrame.size()) {
    rgb_.create(bgrFrame.size(), bgrFrame.type());
  }
  cv::cvtColor(bgrFrame, rgb_, cv::COLOR_BGR2RGB);

  auto frame = std::make_unique<mediapipe::ImageFrame>(
      mediapipe::ImageFormat::SRGB, rgb_.cols, rgb_.rows,
      mediapipe::ImageFrame::kDefaultAlignmentBoundary);

  std::memcpy(frame->MutablePixelData(), rgb_.data, rgb_.total() * rgb_.elemSize());
  mediapipe::Image image(std::move(frame));

  const int64_t timestampMs = static_cast<int64_t>(timestampSec * 1000.0);
  auto result_or = landmarker_->DetectForVideo(image, timestampMs);
  if (!result_or.ok()) {
    LOG_WARN("HandLandmarker failed: %s", result_or.status().ToString().c_str());
    return primary;
  }

  const auto& result = result_or.value();
  if (result.hand_landmarks.empty()) {
    return primary;
  }

  struct Candidate {
    size_t index = 0;
    float score = 0.0f;
  };

  constexpr size_t kInvalidIndex = std::numeric_limits<size_t>::max();
  size_t leftIndex = kInvalidIndex;
  float leftScore = -1.0f;
  size_t rightIndex = kInvalidIndex;
  float rightScore = -1.0f;

  std::vector<Candidate> candidates;
  candidates.reserve(result.hand_landmarks.size());
  for (size_t i = 0; i < result.hand_landmarks.size(); ++i) {
    float score = 0.0f;
    const std::string* label = nullptr;
    if (i < result.handedness.size() && !result.handedness[i].categories.empty()) {
      const auto& cls = result.handedness[i].categories[0];
      score = cls.score;
      if (cls.category_name.has_value()) {
        label = &cls.category_name.value();
      } else if (cls.display_name.has_value()) {
        label = &cls.display_name.value();
      }
    }

    if (label) {
      if (*label == "Left" && score > leftScore) {
        leftScore = score;
        leftIndex = i;
      } else if (*label == "Right" && score > rightScore) {
        rightScore = score;
        rightIndex = i;
      }
    }

    candidates.push_back({i, score});
  }

  std::sort(candidates.begin(), candidates.end(),
            [](const Candidate& a, const Candidate& b) { return a.score > b.score; });

  size_t primaryIndex = kInvalidIndex;
  float primaryScore = 0.0f;
  if (leftIndex != kInvalidIndex) {
    primaryIndex = leftIndex;
    primaryScore = leftScore;
  } else if (rightIndex != kInvalidIndex) {
    primaryIndex = rightIndex;
    primaryScore = rightScore;
  } else if (!candidates.empty()) {
    primaryIndex = candidates[0].index;
    primaryScore = candidates[0].score;
  }

  if (primaryIndex != kInvalidIndex) {
    primary = BuildState(result, primaryIndex, primaryScore, timestampSec);
  }

  if (secondary) {
    size_t secondaryIndex = kInvalidIndex;
    float secondaryScore = 0.0f;
    if (primaryIndex != rightIndex && rightIndex != kInvalidIndex) {
      secondaryIndex = rightIndex;
      secondaryScore = rightScore;
    } else if (primaryIndex != leftIndex && leftIndex != kInvalidIndex) {
      secondaryIndex = leftIndex;
      secondaryScore = leftScore;
    } else {
      for (const auto& candidate : candidates) {
        if (candidate.index != primaryIndex) {
          secondaryIndex = candidate.index;
          secondaryScore = candidate.score;
          break;
        }
      }
    }

    if (secondaryIndex != kInvalidIndex) {
      *secondary = BuildState(result, secondaryIndex, secondaryScore, timestampSec);
    }
  }

  return primary;
}
