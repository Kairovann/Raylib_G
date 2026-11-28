#include "TrackEnv.h"
#include "../engine/TrackPresets.h"
#include <algorithm>

using namespace envutil;

namespace {

struct TrackEntry {
    const char* name;
    Track (*fn)();
};

const TrackEntry TRACKS[] = {
    {"Circle",            TrackPresets::Circle},
    {"Oval",              TrackPresets::Oval},
    {"Rounded square",    TrackPresets::RoundedSquare},
    {"Wavy loop",         TrackPresets::WavyLoop},
    {"Hexagon",           TrackPresets::Hexagon},
    {"Teardrop",          TrackPresets::Teardrop},
    {"Narrow serpentine", TrackPresets::NarrowSerpentine},
    {"Gentle star",       TrackPresets::GentleStar},
    {"Kidney",            TrackPresets::Kidney},
    {"Peanut",            TrackPresets::Peanut},
    {"Cross",             TrackPresets::Cross},
    {"Tri-lobe",          TrackPresets::TriLobe},
    {"Pentagon",          TrackPresets::Pentagon},
    {"Octagon",           TrackPresets::Octagon},
    {"Diamond",           TrackPresets::Diamond},
    {"Four-lobe clover",  TrackPresets::FourLobeClover},
    {"Zig-zag loop",      TrackPresets::ZigZagLoop},
    {"Asymmetric egg",    TrackPresets::AsymmetricEgg},
    {"Double bump",       TrackPresets::DoubleBump},
    {"Triple wave",       TrackPresets::TripleWave},
    {"Blob",              TrackPresets::Blob},
    {"Spiky safe",        TrackPresets::SpikySafe},
    {"Chicane wide",      TrackPresets::ChicaneWide},
    {"Dumbbell",          TrackPresets::Dumbbell},
    {"Amoeba",            TrackPresets::Amoeba},
};
const int TRACK_N = (int)(sizeof(TRACKS) / sizeof(TRACKS[0]));
const float LOOK_SCALE = 300.0f;
}

int TrackEnv::TrackCount() { return TRACK_N; }

const char* TrackEnv::TrackName(int index) {
    if (index < 0 || index >= TRACK_N) return "";
    return TRACKS[index].name;
}

TrackEnv::TrackEnv(const TrackEnvConfig& c) : cfg(c) {
    cfg.trackIndex = std::max(0, std::min(cfg.trackIndex, TRACK_N - 1));
    cfg.lookahead = std::max(0, std::min(cfg.lookahead, 8));
    LoadTrack();
    Reset(0);
}

void TrackEnv::LoadTrack() {
    track = TRACKS[cfg.trackIndex].fn();
    bounds = track.GetBounds(80.0f);

    size_t n = track.waypoints.size();
    segLen.assign(n, 0.0f);
    segStart.assign(n, 0.0f);
    float acc = 0.0f;
    for (size_t i = 0; i < n; i++) {
        segStart[i] = acc;
        segLen[i] = Distance(track.waypoints[i].pos, track.waypoints[(i + 1) % n].pos);
        acc += segLen[i];
    }
    totalLength = acc;
}

float TrackEnv::HalfWidthAt(int seg, float t) const {
    size_t n = track.waypoints.size();
    const Waypoint& a = track.waypoints[seg];
    const Waypoint& b = track.waypoints[(seg + 1) % n];
    return 0.5f * (a.width + (b.width - a.width) * t);
}

Vec2 TrackEnv::PointAtArc(float s) const {
    s = std::fmod(s, totalLength);
    if (s < 0.0f) s += totalLength;
    size_t n = segLen.size();
    for (size_t i = 0; i < n; i++) {
        if (s <= segStart[i] + segLen[i] || i == n - 1) {
            float t = segLen[i] > 1e-6f ? (s - segStart[i]) / segLen[i] : 0.0f;
            t = Clip(t, 0.0f, 1.0f);
            return Lerp(track.waypoints[i].pos, track.waypoints[(i + 1) % n].pos, t);
        }
    }
    return track.waypoints[0].pos;
}

std::vector<float> TrackEnv::Reset(unsigned seed) {
    rng.seed(seed);
    steps = 0;
    lapProgress = 0.0f;

    agent = Agent();
    agent.config.friction *= cfg.frictionScale;
    agent.config.drag *= cfg.dragScale;

    size_t n = track.waypoints.size();
    int seg = 0;
    float t = 0.0f;
    if (cfg.randomStart) {
        seg = std::uniform_int_distribution<int>(0, (int)n - 1)(rng);
        t = std::uniform_real_distribution<float>(0.0f, 1.0f)(rng);
    }
    Vec2 a = track.waypoints[seg].pos;
    Vec2 b = track.waypoints[(seg + 1) % n].pos;
    agent.position = Lerp(a, b, t);
    Vec2 d = track.GetSegmentDirection(seg);
    agent.heading = std::atan2(d.y, d.x);
    if (cfg.randomStart) {
        agent.heading = WrapAngle(agent.heading + std::normal_distribution<float>(0.0f, 0.1f)(rng));
        agent.speed = std::uniform_real_distribution<float>(0.0f, 0.5f * agent.config.maxSpeed)(rng);
    }

    info = track.GetOffTrackInfo(agent.position);
    lastProgress = track.GetArcLengthProgress(info.segmentIndex, info.segmentT);
    return Observe();
}

std::vector<float> TrackEnv::Observe() {
    std::vector<float> o(ObsDim(), 0.0f);

    Vec2 tangent = track.GetSegmentDirection(info.segmentIndex);
    Vec2 a = track.waypoints[info.segmentIndex].pos;
    Vec2 b = track.waypoints[(info.segmentIndex + 1) % track.waypoints.size()].pos;
    Vec2 closest = Lerp(a, b, info.segmentT);
    float halfW = std::max(1.0f, HalfWidthAt(info.segmentIndex, info.segmentT));

    Vec2 tright = {-tangent.y, tangent.x};
    float signedOffset = Dot(agent.position - closest, tright);
    float tangentAngle = std::atan2(tangent.y, tangent.x);
    float headingErr = WrapAngle(agent.heading - tangentAngle);

    o[0] = cfg.hideSpeed ? 0.0f : Clip1(agent.speed / agent.config.maxSpeed);
    o[1] = Clip1(signedOffset / (2.0f * halfW));
    o[2] = Clip1(headingErr / 3.14159265f);

    Vec2 fwd = {std::cos(agent.heading), std::sin(agent.heading)};
    Vec2 right = {-std::sin(agent.heading), std::cos(agent.heading)};
    float s0 = track.GetArcLengthProgress(info.segmentIndex, info.segmentT);
    for (int k = 0; k < cfg.lookahead; k++) {
        Vec2 p = PointAtArc(s0 + cfg.lookaheadStep * (k + 1));
        Vec2 d = p - agent.position;
        o[3 + 2 * k] = Clip1(Dot(d, fwd) / LOOK_SCALE);
        o[4 + 2 * k] = Clip1(Dot(d, right) / LOOK_SCALE);
    }

    if (cfg.obsNoise > 0.0f) {
        std::normal_distribution<float> g(0.0f, cfg.obsNoise);
        for (auto& v : o) v = Clip1(v + g(rng));
    }
    return o;
}

StepResult TrackEnv::Step(const std::vector<float>& action) {
    StepResult r;
    steps++;

    float steer = ActionAt(action, 0);
    float throttle = ActionAt(action, 1);
    agent.Update(ENV_DT, steer, throttle);
    if (cfg.disturbance > 0.0f) {
        float kick = std::normal_distribution<float>(0.0f, cfg.disturbance)(rng) * ENV_DT;
        agent.heading = WrapAngle(agent.heading + kick);
    }

    bool outOfBounds = false;
    if (agent.position.x < bounds.min.x) { agent.position.x = bounds.min.x; outOfBounds = true; }
    if (agent.position.x > bounds.max.x) { agent.position.x = bounds.max.x; outOfBounds = true; }
    if (agent.position.y < bounds.min.y) { agent.position.y = bounds.min.y; outOfBounds = true; }
    if (agent.position.y > bounds.max.y) { agent.position.y = bounds.max.y; outOfBounds = true; }

    info = track.GetOffTrackInfo(agent.position);
    float progress = track.GetArcLengthProgress(info.segmentIndex, info.segmentT);
    float delta = progress - lastProgress;
    if (delta < -totalLength * 0.5f) delta += totalLength;     // crossed the start line forward
    if (delta > totalLength * 0.5f) delta -= totalLength;      // crossed it backward
    lastProgress = progress;
    lapProgress += delta;

    float halfW = std::max(1.0f, HalfWidthAt(info.segmentIndex, info.segmentT));
    float reward = cfg.progressWeight * delta / (agent.config.maxSpeed * ENV_DT)
                 - cfg.penaltyWeight * (info.penalty / halfW);

    bool offTrack = info.distance > cfg.offTrackLimit * halfW;
    bool lap = lapProgress >= totalLength;
    bool crashed = offTrack || outOfBounds;

    if (crashed) reward -= cfg.crashPenalty;
    else if (lap) reward += cfg.lapBonus;

    r.reward = reward;
    r.terminated = crashed || lap;
    r.success = lap && !crashed;
    r.truncated = !r.terminated && steps >= cfg.maxSteps;
    r.score = std::max(0.0f, lapProgress / totalLength);
    r.obs = Observe();
    return r;
}
