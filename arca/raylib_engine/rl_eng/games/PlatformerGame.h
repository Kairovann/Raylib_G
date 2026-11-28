#pragma once
#include "Game.h"
#include <string>
#include <vector>

class PlatformerGame : public Game {
public:
    PlatformerGame();
    void Reset() override;
    void Update(float dt) override;
    void Draw() override;

private:
    enum class State { Playing, Dead, Won };
    struct Coin  { Vector2 pos; bool taken; };
    struct Enemy { float x, y, dir; bool alive; };

    State state = State::Playing;

    std::vector<std::string> grid;   // ROWS strings of COLS chars: '#' solid, '^' spikes, '.' empty
    std::vector<Coin> coins;
    std::vector<Enemy> enemies;
    Rectangle goal = {0, 0, 0, 0};

    float px = 0, py = 0, vx = 0, vy = 0;
    bool onGround = false;
    float coyote = 0.0f, jumpBuf = 0.0f;
    float facing = 1.0f;
    float camX = 0.0f;
    float timer = 0.0f, deathTimer = 0.0f;
    int coinsTaken = 0;

    void BuildLevel();
    char Tile(int c, int r) const;
    bool Solid(int c, int r) const;
    Rectangle PlayerRect() const;
    void MoveX(float dx);
    void MoveY(float dy);
    bool TouchingSpikes() const;
    void UpdateEnemies(float dt);
    void Die();
};
