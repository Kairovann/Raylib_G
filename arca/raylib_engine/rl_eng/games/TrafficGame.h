#pragma once
#include "Game.h"
#include <vector>

// 1990s style top-down road: three lanes, dodge the traffic.
class TrafficGame : public Game {
public:
    TrafficGame();
    void Reset() override;
    void Update(float dt) override;
    void Draw() override;

private:
    enum class State { Ready, Playing, Dead };
    struct Car {
        int lane;
        float y;       // top edge
        bool truck;
        Color color;
    };

    State state = State::Ready;
    std::vector<Car> cars;

    int lane = 1;
    float playerX = 0.0f;
    float roadScroll = 0.0f;
    float baseSpeed = 0.0f;
    float speed = 0.0f;
    float distance = 0.0f;
    float spawnDist = 0.0f;
    float deadTimer = 0.0f;
    static inline int best = 0;

    bool TrySpawn();
    void Die();
    int Score() const;
};
