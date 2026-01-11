#pragma once

#include <array>
#include <cmath>
#include <cstdint>

struct Vec2 {
  float x = 0.0f;
  float y = 0.0f;
};

inline Vec2 operator+(const Vec2& a, const Vec2& b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(const Vec2& a, const Vec2& b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(const Vec2& v, float s) { return {v.x * s, v.y * s}; }
inline Vec2 operator/(const Vec2& v, float s) { return {v.x / s, v.y / s}; }

inline float Dot(const Vec2& a, const Vec2& b) { return a.x * b.x + a.y * b.y; }
inline float Length(const Vec2& v) { return std::sqrt(Dot(v, v)); }
inline Vec2 Normalize(const Vec2& v) {
  const float len = Length(v);
  return (len > 1e-6f) ? (v / len) : Vec2{0.0f, 0.0f};
}
inline Vec2 Lerp(const Vec2& a, const Vec2& b, float t) {
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}
inline float Clamp(float v, float lo, float hi) {
  return (v < lo) ? lo : (v > hi ? hi : v);
}

enum class Handedness : uint8_t {
  Unknown = 0,
  Left,
  Right
};

struct HandState {
  bool detected = false;
  float confidence = 0.0f;
  std::array<Vec2, 21> landmarks2D{};
  Vec2 palmCenter{};
  Vec2 wrist{};
  Vec2 palmVelocity{};
  Vec2 indexTip{};
  Vec2 thumbTip{};
  Handedness handedness = Handedness::Unknown;
  double timestamp = 0.0;
};