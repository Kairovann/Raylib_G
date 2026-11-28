#pragma once
#include "raylib.h"

// Fixed logical window size shared by every screen.
constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 720;

// Every playable screen implements this. ESC (back to menu) is handled by main.cpp.
class Game {
public:
    virtual ~Game() = default;
    virtual void Reset() = 0;
    virtual void Update(float dt) = 0;
    virtual void Draw() = 0;
};
