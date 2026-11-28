#include "TrafficEnv.h"
#include <algorithm>

using namespace envutil;

namespace {
const float SW = 1280.0f;
const float SH = 720.0f;
const int LANES = 3;
const float LANE_W = 140.0f;
const float ROAD_W = LANE_W * LANES;
const float ROAD_X = (SW - ROAD_W) * 0.5f;
const float CAR_W = 64.0f;
const float CAR_H = 112.0f;
const float TRUCK_H = 190.0f;
const float PLAYER_Y = SH - 170.0f;

const float BASE_START = 330.0f;
const float BASE_MAX = 820.0f;
const float BASE_ACCEL = 6.0f;
const float BOOST = 160.0f;
const float BRAKE = 110.0f;
const float MIN_SPEED = 180.0f;
const float LANE_SWITCH_SPEED = 1100.0f;
const float SPAWN_BAND = 320.0f;

float LaneCenter(int l) { return ROAD_X + LANE_W * (l + 0.5f); }
}

TrafficEnv::TrafficEnv(int maxSteps_) : maxSteps(maxSteps_) { Reset(0); }

std::vector<float> TrafficEnv::Reset(unsigned seed) {
    rng.seed(seed);
    steps = 0;
    cars.clear();
    lane = 1;
    playerX = LaneCenter(lane);
    baseSpeed = BASE_START;
    speed = BASE_START;
    distance = 0.0f;
    spawnDist = 250.0f;
    return Observe();
}

bool TrafficEnv::TrySpawn() {
    bool busy[LANES] = {false, false, false};
    int busyCount = 0;
    for (const auto& c : cars) {
        if (c.y < SPAWN_BAND && !busy[c.lane]) {
            busy[c.lane] = true;
            busyCount++;
        }
    }
    if (busyCount >= 2) return false;               // never close all three lanes

    int l = std::uniform_int_distribution<int>(0, LANES - 1)(rng);
    if (busy[l]) return false;

    bool truck = std::uniform_int_distribution<int>(0, 99)(rng) < 15;
    cars.push_back({l, -(truck ? TRUCK_H : CAR_H), truck});
    return true;
}

std::vector<float> TrafficEnv::Observe() const {
    std::vector<float> o(14, 0.0f);
    o[lane] = 1.0f;
    o[3] = Clip1((playerX - ROAD_X) / ROAD_W * 2.0f - 1.0f);
    o[4] = Clip1((speed - MIN_SPEED) / (BASE_MAX + BOOST - MIN_SPEED) * 2.0f - 1.0f);

    for (int l = 0; l < LANES; l++) {
        float g1 = 1.0f, g2 = 1.0f;
        bool truck1 = false;
        for (const auto& c : cars) {
            if (c.lane != l) continue;
            if (c.y > PLAYER_Y + CAR_H) continue;       // already behind the player
            float h = c.truck ? TRUCK_H : CAR_H;
            float gap = Clip((PLAYER_Y - (c.y + h)) / SH, -1.0f, 1.0f);
            if (gap < g1) { g2 = g1; g1 = gap; truck1 = c.truck; }
            else if (gap < g2) g2 = gap;
        }
        o[5 + l * 3 + 0] = g1;
        o[5 + l * 3 + 1] = g2;
        o[5 + l * 3 + 2] = truck1 ? 1.0f : 0.0f;
    }
    return o;
}

StepResult TrafficEnv::Step(const std::vector<float>& action) {
    StepResult r;
    steps++;
    const float dt = ENV_DT;

    float laneCmd = ActionAt(action, 0);
    float spd = ActionAt(action, 1);
    lane = (laneCmd < -1.0f / 3.0f) ? 0 : ((laneCmd > 1.0f / 3.0f) ? 2 : 1);
    float mod = (spd > 0.0f) ? spd * BOOST : spd * BRAKE;

    baseSpeed = std::min(BASE_MAX, baseSpeed + BASE_ACCEL * dt);
    speed = std::max(MIN_SPEED, baseSpeed + mod);
    float moved = speed * dt;
    distance += moved;

    float step = LANE_SWITCH_SPEED * dt;
    playerX += Clip(LaneCenter(lane) - playerX, -step, step);

    for (auto& c : cars) c.y += moved;
    cars.erase(std::remove_if(cars.begin(), cars.end(), [](const Car& c) { return c.y > SH + 10.0f; }),
               cars.end());

    spawnDist -= moved;
    if (spawnDist <= 0.0f && TrySpawn()) {
        spawnDist = (float)std::uniform_int_distribution<int>(300, 460)(rng);
    }

    bool crashed = false;
    Rect pr = {playerX - CAR_W * 0.5f + 6.0f, PLAYER_Y + 8.0f, CAR_W - 12.0f, CAR_H - 16.0f};
    for (const auto& c : cars) {
        float h = c.truck ? TRUCK_H : CAR_H;
        Rect cr = {LaneCenter(c.lane) - CAR_W * 0.5f + 6.0f, c.y + 8.0f, CAR_W - 12.0f, h - 16.0f};
        if (Overlap(pr, cr)) { crashed = true; break; }
    }

    r.reward = crashed ? -5.0f : moved / 400.0f;
    r.terminated = crashed;
    r.truncated = !crashed && steps >= maxSteps;
    r.score = distance / 40.0f;
    r.obs = Observe();
    return r;
}
