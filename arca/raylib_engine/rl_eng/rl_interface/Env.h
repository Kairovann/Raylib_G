#pragma once
// Common interface for every headless (no raylib) RL environment.
// Fixed timestep, seedable resets, observations clipped to [-1, 1],
// actions are always a continuous vector in [-1, 1].
#include <cmath>
#include <string>
#include <vector>

constexpr float ENV_DT = 1.0f / 60.0f;

struct StepResult {
    std::vector<float> obs;
    float reward = 0.0f;
    bool terminated = false;   // real end of episode: crash, death, goal reached
    bool truncated = false;    // time limit hit (not a real end, do not bootstrap as terminal)
    float score = 0.0f;        // game specific: pipes / coins+distance / lap fraction
    bool success = false;      // goal reached (track lap, platformer flag)
};

class Env {
public:
    virtual ~Env() = default;
    virtual std::string Name() const = 0;
    virtual int ObsDim() const = 0;
    virtual int ActionDim() const = 0;
    virtual std::vector<float> Reset(unsigned seed) = 0;
    virtual StepResult Step(const std::vector<float>& action) = 0;
};

namespace envutil {

inline float Clip(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float Clip1(float v) { return Clip(v, -1.0f, 1.0f); }

// action[i] clipped to [-1, 1]; missing entries and NaN become 0
inline float ActionAt(const std::vector<float>& a, size_t i) {
    if (i >= a.size()) return 0.0f;
    float v = a[i];
    if (!(v == v)) return 0.0f;
    return Clip1(v);
}

inline float WrapAngle(float a) { return std::remainder(a, 6.2831853f); }

struct Rect { float x, y, w, h; };

inline bool Overlap(const Rect& a, const Rect& b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

inline bool CircleRect(float cx, float cy, float r, const Rect& q) {
    float nx = Clip(cx, q.x, q.x + q.w);
    float ny = Clip(cy, q.y, q.y + q.h);
    float dx = cx - nx, dy = cy - ny;
    return dx * dx + dy * dy <= r * r;
}

} // namespace envutil
