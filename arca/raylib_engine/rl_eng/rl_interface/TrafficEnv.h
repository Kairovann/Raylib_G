#pragma once
#include "Env.h"
#include <random>
#include <vector>

// Headless Traffic Dodge. Same road, speeds and spawn rules as games/TrafficGame.cpp.
//
// action[0] : target lane, < -1/3 = left lane, > 1/3 = right lane, otherwise middle
// action[1] : speed control, > 0 boost, < 0 brake
// obs (14)  : lane one-hot (3), player x, speed, then per lane: gap to nearest car,
//             gap to second nearest car, nearest-is-truck flag
//             (gap = free space between that car and the player, 1 = nothing in sight)
// reward    : distance travelled / 400 per step, -5 on crash
class TrafficEnv : public Env {
public:
    explicit TrafficEnv(int maxSteps = 5000);
    std::string Name() const override { return "traffic"; }
    int ObsDim() const override { return 14; }
    int ActionDim() const override { return 2; }
    std::vector<float> Reset(unsigned seed) override;
    StepResult Step(const std::vector<float>& action) override;

private:
    struct Car { int lane; float y; bool truck; };

    int maxSteps;
    int steps = 0;
    std::vector<Car> cars;
    int lane = 1;
    float playerX = 0.0f;
    float baseSpeed = 0.0f;
    float speed = 0.0f;
    float distance = 0.0f;
    float spawnDist = 0.0f;
    std::mt19937 rng;

    bool TrySpawn();
    std::vector<float> Observe() const;
};
