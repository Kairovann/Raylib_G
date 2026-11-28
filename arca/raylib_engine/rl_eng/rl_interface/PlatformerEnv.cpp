#include "PlatformerEnv.h"
#include <algorithm>
#include <cmath>

using namespace envutil;

namespace {
const float T = 40.0f;
const int COLS = 120;
const int ROWS = 18;

const float PW = 28.0f;
const float PH = 36.0f;
const float MAX_RUN = 280.0f;
const float GRAVITY = 1700.0f;
const float JUMP_VEL = -660.0f;
const float MAX_FALL = 900.0f;
const float STOMP_VEL = -420.0f;

const float EW = 32.0f;
const float EH = 32.0f;
const float ENEMY_SPEED = 60.0f;

const int VIEW_C0 = -2, VIEW_C1 = 9;
const int VIEW_R0 = -4, VIEW_R1 = 3;
const int VIEW_W = VIEW_C1 - VIEW_C0 + 1;
const int VIEW_H = VIEW_R1 - VIEW_R0 + 1;
const int VIEW_N = VIEW_W * VIEW_H;
}

PlatformerEnv::PlatformerEnv(int maxSteps_) : maxSteps(maxSteps_) { Reset(0); }

int PlatformerEnv::ObsDim() const { return 4 + 3 * VIEW_N; }

char PlatformerEnv::Tile(int c, int r) const {
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) return '.';
    return grid[r][c];
}

bool PlatformerEnv::Solid(int c, int r) const {
    if (c < 0 || c >= COLS) return true;
    return Tile(c, r) == '#';
}

Rect PlatformerEnv::PlayerRect() const { return {px, py, PW, PH}; }

void PlatformerEnv::BuildLevel() {
    grid.assign(ROWS, std::string(COLS, '.'));
    auto fill = [&](int c0, int r0, int c1, int r1, char ch) {
        for (int r = r0; r <= r1; r++)
            for (int c = c0; c <= c1; c++) grid[r][c] = ch;
    };

    fill(0, 15, COLS - 1, 17, '#');

    const int pits[][2] = {{22, 25}, {44, 47}, {70, 73}, {96, 99}};
    for (const auto& p : pits) fill(p[0], 15, p[1], 17, '.');

    fill(10, 13, 13, 13, '#');
    fill(30, 13, 33, 13, '#');
    fill(36, 11, 39, 11, '#');
    fill(52, 13, 55, 13, '#');
    fill(58, 11, 61, 11, '#');
    fill(78, 13, 81, 13, '#');

    fill(64, 13, 65, 14, '#');
    fill(104, 14, 104, 14, '#');
    fill(105, 13, 105, 14, '#');
    fill(106, 12, 106, 14, '#');

    fill(15, 14, 16, 14, '^');
    fill(40, 14, 41, 14, '^');
    fill(84, 14, 85, 14, '^');
    fill(90, 14, 91, 14, '^');

    const int cs[][2] = {
        {5, 14}, {6, 14}, {7, 14},
        {11, 12}, {12, 12},
        {15, 12}, {16, 12},
        {23, 12}, {24, 12},
        {31, 12}, {32, 12},
        {37, 10}, {38, 10},
        {45, 12}, {46, 12},
        {53, 12}, {54, 12},
        {59, 10}, {60, 10},
        {71, 12}, {72, 12},
        {79, 12}, {80, 12},
        {97, 12}, {98, 12},
        {108, 14}, {109, 14}, {110, 14},
    };
    coins.clear();
    for (const auto& c : cs) coins.push_back({c[0] * T + T * 0.5f, c[1] * T + T * 0.5f, false});

    const int es[] = {28, 50, 76, 93, 102, 114};
    enemies.clear();
    for (int c : es) enemies.push_back({c * T + 4.0f, 15 * T - EH, -1.0f, true});

    goal = {112 * T, 15 * T - 120.0f, T, 120.0f};
}

std::vector<float> PlatformerEnv::Reset(unsigned /*seed*/) {
    // The level is fixed and the dynamics are deterministic, so the seed has no effect here.
    BuildLevel();
    steps = 0;
    px = 2 * T;
    py = 15 * T - PH;
    vx = vy = 0.0f;
    onGround = false;
    prevJump = false;
    coyote = jumpBuf = 0.0f;
    bestX = px;
    coinsTaken = 0;
    return Observe();
}

void PlatformerEnv::MoveX(float dx) {
    px += dx;
    int c0 = (int)std::floor(px / T);
    int c1 = (int)std::floor((px + PW - 0.01f) / T);
    int r0 = (int)std::floor(py / T);
    int r1 = (int)std::floor((py + PH - 0.01f) / T);
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (!Solid(c, r)) continue;
            if (dx > 0.0f) px = c * T - PW;
            else if (dx < 0.0f) px = (c + 1) * T;
            vx = 0.0f;
            return;
        }
    }
}

void PlatformerEnv::MoveY(float dy) {
    py += dy;
    int c0 = (int)std::floor(px / T);
    int c1 = (int)std::floor((px + PW - 0.01f) / T);
    int r0 = (int)std::floor(py / T);
    int r1 = (int)std::floor((py + PH - 0.01f) / T);
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (!Solid(c, r)) continue;
            if (dy > 0.0f) {
                py = r * T - PH;
                onGround = true;
            } else if (dy < 0.0f) {
                py = (r + 1) * T;
            }
            vy = 0.0f;
            return;
        }
    }
}

bool PlatformerEnv::TouchingSpikes() const {
    Rect pr = PlayerRect();
    int c0 = (int)std::floor(pr.x / T);
    int c1 = (int)std::floor((pr.x + pr.w) / T);
    int r0 = (int)std::floor(pr.y / T);
    int r1 = (int)std::floor((pr.y + pr.h) / T);
    for (int r = r0; r <= r1; r++) {
        for (int c = c0; c <= c1; c++) {
            if (Tile(c, r) != '^') continue;
            Rect sp = {c * T + 6.0f, r * T + T * 0.45f, T - 12.0f, T * 0.55f};
            if (Overlap(pr, sp)) return true;
        }
    }
    return false;
}

int PlatformerEnv::UpdateEnemies(float dt, bool& dead) {
    int stomps = 0;
    for (auto& e : enemies) {
        if (!e.alive) continue;

        float nx = e.x + e.dir * ENEMY_SPEED * dt;
        float leadX = (e.dir > 0.0f) ? nx + EW : nx;
        int col = (int)std::floor(leadX / T);
        int rowMid = (int)std::floor((e.y + EH * 0.5f) / T);
        int rowBelow = (int)std::floor((e.y + EH + 1.0f) / T);
        if (Solid(col, rowMid) || !Solid(col, rowBelow)) e.dir = -e.dir;
        else e.x = nx;

        Rect er = {e.x, e.y, EW, EH};
        if (Overlap(PlayerRect(), er)) {
            if (vy > 0.0f && (py + PH) - e.y < 22.0f) {
                e.alive = false;
                vy = STOMP_VEL;
                stomps++;
            } else {
                dead = true;
                return stomps;
            }
        }
    }
    return stomps;
}

std::vector<float> PlatformerEnv::Observe() const {
    std::vector<float> o(ObsDim(), 0.0f);
    o[0] = Clip1(vx / MAX_RUN);
    o[1] = Clip1(vy / MAX_FALL);
    o[2] = onGround ? 1.0f : 0.0f;
    o[3] = Clip1(px / (COLS * T) * 2.0f - 1.0f);

    int pc = (int)std::floor((px + PW * 0.5f) / T);
    int pr = (int)std::floor((py + PH * 0.5f) / T);
    float* solid = &o[4];
    float* hazard = &o[4 + VIEW_N];
    float* coin = &o[4 + 2 * VIEW_N];

    for (int dr = VIEW_R0; dr <= VIEW_R1; dr++) {
        for (int dc = VIEW_C0; dc <= VIEW_C1; dc++) {
            int idx = (dr - VIEW_R0) * VIEW_W + (dc - VIEW_C0);
            int c = pc + dc, r = pr + dr;
            if (Solid(c, r)) solid[idx] = 1.0f;
            if (Tile(c, r) == '^') hazard[idx] = 1.0f;
        }
    }
    for (const auto& e : enemies) {
        if (!e.alive) continue;
        int dc = (int)std::floor((e.x + EW * 0.5f) / T) - pc;
        int dr = (int)std::floor((e.y + EH * 0.5f) / T) - pr;
        if (dc < VIEW_C0 || dc > VIEW_C1 || dr < VIEW_R0 || dr > VIEW_R1) continue;
        hazard[(dr - VIEW_R0) * VIEW_W + (dc - VIEW_C0)] = 1.0f;
    }
    for (const auto& c : coins) {
        if (c.taken) continue;
        int dc = (int)std::floor(c.x / T) - pc;
        int dr = (int)std::floor(c.y / T) - pr;
        if (dc < VIEW_C0 || dc > VIEW_C1 || dr < VIEW_R0 || dr > VIEW_R1) continue;
        coin[(dr - VIEW_R0) * VIEW_W + (dc - VIEW_C0)] = 1.0f;
    }
    return o;
}

StepResult PlatformerEnv::Step(const std::vector<float>& action) {
    StepResult res;
    steps++;
    const float dt = ENV_DT;

    float move = ActionAt(action, 0);
    if (std::fabs(move) < 0.1f) move = 0.0f;
    bool jumpDown = ActionAt(action, 1) > 0.0f;
    bool jumpPressed = jumpDown && !prevJump;
    prevJump = jumpDown;

    float reward = -0.002f;
    bool dead = false;
    bool won = false;

    float target = move * MAX_RUN;
    float accel = (move != 0.0f) ? (onGround ? 2600.0f : 1800.0f) : (onGround ? 3200.0f : 600.0f);
    if (vx < target) vx = std::min(vx + accel * dt, target);
    else if (vx > target) vx = std::max(vx - accel * dt, target);

    jumpBuf = jumpPressed ? 0.12f : std::max(0.0f, jumpBuf - dt);
    coyote = onGround ? 0.10f : std::max(0.0f, coyote - dt);
    if (jumpBuf > 0.0f && coyote > 0.0f) {
        vy = JUMP_VEL;
        jumpBuf = 0.0f;
        coyote = 0.0f;
    }

    float g = GRAVITY;
    if (vy < 0.0f && !jumpDown) g *= 2.2f;
    vy = std::min(vy + g * dt, MAX_FALL);

    onGround = false;
    MoveX(vx * dt);
    MoveY(vy * dt);

    if (py > ROWS * T + 60.0f) dead = true;
    else if (TouchingSpikes()) dead = true;
    else {
        int stomps = UpdateEnemies(dt, dead);
        reward += 0.3f * stomps;
    }

    if (!dead) {
        Rect pr = PlayerRect();
        for (auto& c : coins) {
            if (!c.taken && CircleRect(c.x, c.y, 12.0f, pr)) {
                c.taken = true;
                coinsTaken++;
                reward += 0.3f;
            }
        }
        if (Overlap(pr, goal)) won = true;

        float prevBest = bestX;
        bestX = std::max(bestX, px);
        reward += (bestX - prevBest) / T * 0.1f;
    }

    if (dead) reward -= 2.0f;
    if (won) reward += 10.0f;

    res.reward = reward;
    res.terminated = dead || won;
    res.truncated = !res.terminated && steps >= maxSteps;
    res.success = won;
    res.score = (float)coinsTaken + (bestX / T);
    res.obs = Observe();
    return res;
}
