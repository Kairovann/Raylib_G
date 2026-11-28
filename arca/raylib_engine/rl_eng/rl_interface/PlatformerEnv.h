#pragma once
#include "Env.h"
#include <string>
#include <vector>

// Headless platformer. Same level and physics as games/PlatformerGame.cpp.
//
// action[0] : move, -1..1 (|a| < 0.1 = stand still)
// action[1] : jump held when > 0 (press edge starts the jump, release cuts it short)
// obs (292): vx, vy, on-ground, x progress, then three 12x8 tile windows around the player
//            (columns -2..+9, rows -4..+3): solid, hazard (spikes + enemies), coins
// reward : +0.1 per tile of new forward progress, +0.3 coin, +0.3 stomp,
//          -0.002 per step, -2 death, +10 reaching the flag
class PlatformerEnv : public Env {
public:
    explicit PlatformerEnv(int maxSteps = 3000);
    std::string Name() const override { return "platformer"; }
    int ObsDim() const override;
    int ActionDim() const override { return 2; }
    std::vector<float> Reset(unsigned seed) override;
    StepResult Step(const std::vector<float>& action) override;

private:
    struct Coin  { float x, y; bool taken; };
    struct Enemy { float x, y, dir; bool alive; };

    int maxSteps;
    int steps = 0;
    std::vector<std::string> grid;
    std::vector<Coin> coins;
    std::vector<Enemy> enemies;
    envutil::Rect goal{0, 0, 0, 0};

    float px = 0, py = 0, vx = 0, vy = 0;
    bool onGround = false;
    bool prevJump = false;
    float coyote = 0.0f, jumpBuf = 0.0f;
    float bestX = 0.0f;
    int coinsTaken = 0;

    void BuildLevel();
    char Tile(int c, int r) const;
    bool Solid(int c, int r) const;
    envutil::Rect PlayerRect() const;
    void MoveX(float dx);
    void MoveY(float dy);
    bool TouchingSpikes() const;
    int UpdateEnemies(float dt, bool& dead);   // returns number of stomped enemies
    std::vector<float> Observe() const;
};
