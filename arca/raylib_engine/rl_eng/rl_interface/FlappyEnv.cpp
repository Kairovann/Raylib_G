#include "FlappyEnv.h"
#include <algorithm>

using namespace envutil;

namespace {
const float SW = 1280.0f;
const float SH = 720.0f;
const float GRAVITY = 1500.0f;
const float FLAP_VEL = -450.0f;
const float MAX_FALL = 900.0f;
const float BIRD_X = 320.0f;
const float BIRD_R = 16.0f;
const float PIPE_W = 84.0f;
const float PIPE_GAP = 190.0f;
const float PIPE_SPEED = 210.0f;
const float PIPE_SPACING = 360.0f;
const float GROUND_Y = SH - 70.0f;
const float START_Y = SH * 0.45f;
}

FlappyEnv::FlappyEnv(int maxSteps_) : maxSteps(maxSteps_) { rng.seed(0); Reset(0); }

std::vector<float> FlappyEnv::Reset(unsigned seed) {
    rng.seed(seed);
    steps = 0;
    score = 0;
    birdY = START_Y;
    birdVY = 0.0f;
    pipes.clear();
    return Observe();
}

std::vector<float> FlappyEnv::Observe() const {
    const Pipe* p1 = nullptr;
    const Pipe* p2 = nullptr;
    for (const auto& p : pipes) {
        if (p.x + PIPE_W >= BIRD_X - BIRD_R) {      // not passed yet
            if (!p1) p1 = &p;
            else { p2 = &p; break; }
        }
    }
    std::vector<float> o(6);
    o[0] = Clip1(birdY / SH * 2.0f - 1.0f);
    o[1] = Clip1(birdVY / MAX_FALL);
    o[2] = p1 ? Clip1((p1->x - BIRD_X) / SW) : 1.0f;
    o[3] = p1 ? Clip1((p1->gapY - birdY) / SH * 2.0f) : 0.0f;
    o[4] = p2 ? Clip1((p2->x - BIRD_X) / SW) : 1.0f;
    o[5] = p2 ? Clip1((p2->gapY - birdY) / SH * 2.0f) : 0.0f;
    return o;
}

StepResult FlappyEnv::Step(const std::vector<float>& action) {
    StepResult r;
    steps++;

    if (ActionAt(action, 0) > 0.0f) birdVY = FLAP_VEL;
    birdVY = std::min(birdVY + GRAVITY * ENV_DT, MAX_FALL);
    birdY += birdVY * ENV_DT;
    if (birdY - BIRD_R < 0.0f) { birdY = BIRD_R; birdVY = 0.0f; }

    for (auto& p : pipes) p.x -= PIPE_SPEED * ENV_DT;
    if (!pipes.empty() && pipes.front().x + PIPE_W < -10.0f) pipes.erase(pipes.begin());
    if (pipes.empty() || pipes.back().x <= SW - PIPE_SPACING) {
        std::uniform_int_distribution<int> d(150, (int)(GROUND_Y - 150.0f));
        pipes.push_back({SW + 20.0f, (float)d(rng), false});
    }

    float reward = 0.01f;
    for (auto& p : pipes) {
        if (!p.scored && p.x + PIPE_W < BIRD_X - BIRD_R) {
            p.scored = true;
            score++;
            reward += 1.0f;
        }
    }

    bool dead = false;
    if (birdY + BIRD_R >= GROUND_Y) {
        birdY = GROUND_Y - BIRD_R;
        dead = true;
    } else {
        for (const auto& p : pipes) {
            float topH = p.gapY - PIPE_GAP * 0.5f;
            float botY = p.gapY + PIPE_GAP * 0.5f;
            Rect top = {p.x, 0.0f, PIPE_W, topH};
            Rect bottom = {p.x, botY, PIPE_W, GROUND_Y - botY};
            if (CircleRect(BIRD_X, birdY, BIRD_R, top) || CircleRect(BIRD_X, birdY, BIRD_R, bottom)) {
                dead = true;
                break;
            }
        }
    }

    if (dead) reward = -1.0f;
    r.reward = reward;
    r.terminated = dead;
    r.truncated = !dead && steps >= maxSteps;
    r.score = (float)score;
    r.obs = Observe();
    return r;
}
