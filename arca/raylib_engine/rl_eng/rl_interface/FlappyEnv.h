#pragma once
#include "Env.h"
#include <random>

// Headless Flappy Bird. Same physics constants as games/FlappyGame.cpp.
//
// action[0] > 0  : flap
// obs (6): bird y, bird vy, then for the next two pipes: dx to pipe, gap centre minus bird y
// reward : +0.01 per step alive, +1 per pipe passed, -1 on death
class FlappyEnv : public Env {
public:
    explicit FlappyEnv(int maxSteps = 5000);
    std::string Name() const override { return "flappy"; }
    int ObsDim() const override { return 6; }
    int ActionDim() const override { return 1; }
    std::vector<float> Reset(unsigned seed) override;
    StepResult Step(const std::vector<float>& action) override;

private:
    struct Pipe { float x; float gapY; bool scored; };

    int maxSteps;
    int steps = 0;
    int score = 0;
    float birdY = 0.0f;
    float birdVY = 0.0f;
    std::vector<Pipe> pipes;
    std::mt19937 rng;

    std::vector<float> Observe() const;
};
