#pragma once
#include "Game.h"
#include <vector>

class FlappyGame : public Game {
public:
    FlappyGame();
    void Reset() override;
    void Update(float dt) override;
    void Draw() override;

private:
    enum class State { Ready, Playing, Dead };
    struct Pipe {
        float x;
        float gapY;   // vertical centre of the gap
        bool scored;
    };

    State state = State::Ready;
    float birdY = 0.0f;
    float birdVY = 0.0f;
    float time = 0.0f;
    float deadTimer = 0.0f;
    float groundScroll = 0.0f;
    int score = 0;
    std::vector<Pipe> pipes;
    static inline int best = 0;

    static bool FlapPressed();
    void Die();
};
