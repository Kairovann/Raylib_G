// Pure C++ smoke test: random policy on every env, determinism check, steps per second.
// Build: cmake --build build55 --target EnvBench   Run: ./build55/EnvBench
#include "FlappyEnv.h"
#include "PlatformerEnv.h"
#include "TrafficEnv.h"
#include "TrackEnv.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <random>

static float Checksum(Env& e, unsigned seed, int steps) {
    std::mt19937 rng(123);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    float sum = 0.0f;
    auto obs = e.Reset(seed);
    for (float v : obs) sum += v;
    for (int i = 0; i < steps; i++) {
        std::vector<float> a(e.ActionDim());
        for (auto& x : a) x = u(rng);
        StepResult r = e.Step(a);
        sum += r.reward;
        for (float v : r.obs) sum += v;
        if (r.terminated || r.truncated) {
            obs = e.Reset(seed + i);
            for (float v : obs) sum += v;
        }
    }
    return sum;
}

static void Bench(Env& e) {
    std::mt19937 rng(1);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    e.Reset(0);
    int episodes = 0, steps = 0;
    const int N = 200000;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; i++) {
        std::vector<float> a(e.ActionDim());
        for (auto& x : a) x = u(rng);
        StepResult r = e.Step(a);
        steps++;
        if (r.terminated || r.truncated) { episodes++; e.Reset(i); }
    }
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%-11s obs=%3d act=%d  %9.0f steps/s  %5d random episodes (avg len %.0f)\n",
                e.Name().c_str(), e.ObsDim(), e.ActionDim(), steps / sec, episodes,
                episodes ? (double)steps / episodes : 0.0);
}

int main() {
    std::vector<std::unique_ptr<Env>> envs;
    envs.emplace_back(new FlappyEnv());
    envs.emplace_back(new PlatformerEnv());
    envs.emplace_back(new TrafficEnv());
    envs.emplace_back(new TrackEnv());

    int bad = 0;
    for (auto& e : envs) {
        float a = Checksum(*e, 7, 5000);
        float b = Checksum(*e, 7, 5000);
        bool same = (a == b);
        std::printf("determinism %-11s %s\n", e->Name().c_str(), same ? "OK" : "FAILED");
        if (!same) bad++;
    }
    for (auto& e : envs) Bench(*e);
    return bad;
}
