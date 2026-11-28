#pragma once
#include "Env.h"
#include "../engine/Track.h"
#include "../engine/Agent.h"
#include <random>
#include <vector>

// Configuration for the research environment. Every field is one experiment knob.
struct TrackEnvConfig {
    int   trackIndex   = 3;        // 0..24, see TrackEnv::TrackName
    int   maxSteps     = 2000;     // episode time limit (2000 steps = 33 s)

    // observation / difficulty
    int   lookahead    = 4;        // centreline points shown ahead of the agent (0..8)
    float lookaheadStep = 70.0f;   // arc distance between those points (px)
    bool  hideSpeed    = false;    // partial observation: speed set to 0
    float obsNoise     = 0.0f;     // gaussian noise std added to every observation entry

    // physics
    float frictionScale = 1.0f;    // multiplies AgentConfig::friction
    float dragScale     = 1.0f;    // multiplies AgentConfig::drag
    float disturbance   = 0.0f;    // random heading kick, std in rad/s

    // episode
    bool  randomStart  = false;    // start at a random place on the track (seeded)
    float offTrackLimit = 1.5f;    // episode ends when distance > limit * half width

    // reward
    float progressWeight = 1.0f;   // progress / (maxSpeed * dt): about 1 per step at top speed
    float penaltyWeight  = 2.0f;   // times (off-track distance / half width)
    float crashPenalty   = 5.0f;
    float lapBonus       = 10.0f;
};

// action[0] steer (-1 left .. 1 right), action[1] throttle (-1 reverse .. 1 forward)
// obs (3 + 2 * lookahead), agent frame, everything clipped to [-1, 1]:
//   speed / maxSpeed
//   signed lateral offset from centreline / (2 * half width)     (+ = right of travel direction)
//   heading error relative to track tangent / pi                 (+ = pointing right of tangent)
//   per lookahead point: (forward, right) distance to a centreline point, / 300
class TrackEnv : public Env {
public:
    explicit TrackEnv(const TrackEnvConfig& cfg = TrackEnvConfig());
    std::string Name() const override { return "track"; }
    int ObsDim() const override { return 3 + 2 * cfg.lookahead; }
    int ActionDim() const override { return 2; }
    std::vector<float> Reset(unsigned seed) override;
    StepResult Step(const std::vector<float>& action) override;

    static int TrackCount();
    static const char* TrackName(int index);

    // for debugging and baselines
    float TotalLength() const { return totalLength; }
    Vec2 AgentPosition() const { return agent.position; }

private:
    TrackEnvConfig cfg;
    Track track;
    Bounds bounds;
    Agent agent;
    std::mt19937 rng;

    std::vector<float> segLen;
    std::vector<float> segStart;
    float totalLength = 0.0f;

    int steps = 0;
    float lastProgress = 0.0f;
    float lapProgress = 0.0f;
    OffTrackResult info;

    void LoadTrack();
    float HalfWidthAt(int seg, float t) const;
    Vec2 PointAtArc(float s) const;
    std::vector<float> Observe();
};
