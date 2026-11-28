#pragma once
#include "raylib.h"

enum class MenuAction { None, Flappy, Platformer, Racer, Traffic, Exit };

class Menu {
public:
    MenuAction Update();
    void Draw() const;

private:
    enum class Screen { Main, Select, Controls };

    Screen screen = Screen::Main;
    int selected = 0;

    int ItemCount() const;  // It returns a rectangle
    const char* ItemLabel(int i) const;
    Rectangle ItemRect(int i) const;
    MenuAction Activate(int i);
    void GoTo(Screen s, int sel);
};
