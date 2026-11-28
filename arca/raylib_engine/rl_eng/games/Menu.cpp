
#include "Menu.h"
#include "Game.h"
#include "UI.h"

namespace {

// Button sizes and spacing
const float BTN_W = 380.0f;
const float BTN_H = 56.0f;
const float BTN_GAP = 16.0f;

// Menu item names
const char* MAIN_ITEMS[] = {
    "Enter Game",
    "Controls",
    "Exit Game"
};

const char* SELECT_ITEMS[] = {
    "Flappy Bird",
    "Platformer",
    "Track Racer",
    "Traffic Dodge",
    "Back"
};

const char* CONTROLS_ITEMS[] = {
    "Back"
};

}

// Get the number of items in the current menu.
int Menu::ItemCount() const {

    switch (screen) {

        case Screen::Main:
            return 3;

        case Screen::Select:
            return 5;

        case Screen::Controls:
            return 1;
    }

    return 0;
}

// Get the name of a menu item.
const char* Menu::ItemLabel(int i) const {

    switch (screen) {

        case Screen::Main:
            return MAIN_ITEMS[i];

        case Screen::Select:
            return SELECT_ITEMS[i];

        case Screen::Controls:
            return CONTROLS_ITEMS[i];
    }

    return "";
}

// Calculate the position and size of a menu button.
Rectangle Menu::ItemRect(int i) const {

    float startY = 270.0f;

    if (screen == Screen::Controls) {
        startY = 590.0f;
    }

    float x = (SCREEN_W - BTN_W) * 0.5f;
    float y = startY + i * (BTN_H + BTN_GAP);

    return {x, y, BTN_W, BTN_H};
}

// Change the current screen and selected menu item.
void Menu::GoTo(Screen s, int sel) {

    screen = s;
    selected = sel;
}

// Perform an action when a menu item is selected.
MenuAction Menu::Activate(int i) {

    switch (screen) {

        case Screen::Main:

            if (i == 0) {
                GoTo(Screen::Select, 0);
            }
            else if (i == 1) {
                GoTo(Screen::Controls, 0);
            }
            else {
                return MenuAction::Exit;
            }

            break;

        case Screen::Select:

            switch (i) {

                case 0:
                    return MenuAction::Flappy;

                case 1:
                    return MenuAction::Platformer;

                case 2:
                    return MenuAction::Racer;

                case 3:
                    return MenuAction::Traffic;

                default:
                    GoTo(Screen::Main, 0);
                    break;
            }

            break;

        case Screen::Controls:

            GoTo(Screen::Main, 1);
            break;
    }

    return MenuAction::None;
}

// Handle keyboard and mouse input.
MenuAction Menu::Update() {

    // Press ESC to return to the main menu.
    if (IsKeyPressed(KEY_ESCAPE) && screen != Screen::Main) {

        if (screen == Screen::Controls) {
            GoTo(Screen::Main, 1);
        }
        else {
            GoTo(Screen::Main, 0);
        }

        return MenuAction::None;
    }

    int n = ItemCount();

    // Move selection down.
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        selected = (selected + 1) % n;
    }

    // Move selection up.
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        selected = (selected + n - 1) % n;
    }

    // Get the current mouse position and movement.
    Vector2 m = GetMousePosition();
    Vector2 d = GetMouseDelta();

    bool moved = false;

    if (d.x != 0.0f || d.y != 0.0f) {
        moved = true;
    }

    // Check whether the mouse is over any menu button.
    for (int i = 0; i < n; i++) {

        Rectangle button = ItemRect(i);

        if (!CheckCollisionPointRec(m, button)) {
            continue;
        }

        // Change the selected item when the mouse moves over it.
        if (moved) {
            selected = i;
        }

        // Activate the button when the left mouse button is clicked.
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {

            selected = i;

            return Activate(i);
        }
    }

    // Activate the selected item using the keyboard.
    if (IsKeyPressed(KEY_ENTER) ||
        IsKeyPressed(KEY_KP_ENTER) ||
        IsKeyPressed(KEY_SPACE)) {

        return Activate(selected);
    }

    return MenuAction::None;
}

// Draw the menu and its buttons.
void Menu::Draw() const {

    // Draw the background gradient.
    DrawRectangleGradientV(
        0, 0,
        SCREEN_W, SCREEN_H,
        Color{18, 22, 40, 255},
        Color{48, 30, 72, 255}
    );

    // Draw a decorative road strip behind the title.
    DrawRectangle(
        0, 205,
        SCREEN_W, 6,
        Color{255, 200, 60, 255}
    );

    // Get the horizontal center of the screen.
    const float cx = SCREEN_W * 0.5f;

    // Draw the game title.
    UI::TextShadow("ARCADE", cx, 80.0f, 84.0f, RAYWHITE);

    // Set the subtitle according to the current screen.
    const char* sub = "Main Menu";

    if (screen == Screen::Select) {
        sub = "Select Game";
    }

    if (screen == Screen::Controls) {
        sub = "Controls";
    }

    UI::TextCentered(
        sub,
        cx,
        215.0f,
        26.0f,
        Color{170, 180, 210, 255}
    );

    // Display the controls when the controls screen is open.
    if (screen == Screen::Controls) {

        const float x0 = 130.0f;
        const float x1 = 380.0f;

        float y = 290.0f;

        const float step = 46.0f;

        const char* names[] = {
            "Flappy Bird",
            "Platformer",
            "Track Racer",
            "Traffic Dodge",
            "All games"
        };

        const char* keys[] = {
            "SPACE / UP / CLICK : flap",
            "A D / LEFT RIGHT : move   SPACE / W / UP : jump   R : restart",
            "UP DOWN : throttle   LEFT RIGHT : steer   CLICK : pick track   R : reset",
            "LEFT RIGHT / A D : change lane   UP : boost   DOWN : brake",
            "ESC : back to menu"
        };

        // Draw each game's name and its controls.
        for (int i = 0; i < 5; i++) {

            UI::Text(
                names[i],
                x0,
                y,
                22.0f,
                Color{255, 200, 60, 255}
            );

            UI::Text(
                keys[i],
                x1,
                y,
                20.0f,
                RAYWHITE
            );

            y += step;
        }
    }

    // Get the number of buttons in the current menu.
    int n = ItemCount();

    // Draw all menu buttons.
    for (int i = 0; i < n; i++) {

        Rectangle r = ItemRect(i);

        bool sel = false;

        if (i == selected) {
            sel = true;
        }

        // Create a slightly larger rectangle for the button border.
        Rectangle border = {
            r.x - 3.0f,
            r.y - 3.0f,
            r.width + 6.0f,
            r.height + 6.0f
        };

        // Draw the button border.
        if (sel) {
            DrawRectangleRounded(
                border,
                0.3f,
                8,
                Color{180, 220, 255, 255}
            );
        }
        else {
            DrawRectangleRounded(
                border,
                0.3f,
                8,
                Color{90, 96, 130, 255}
            );
        }

        // Draw the button background.
        if (sel) {
            DrawRectangleRounded(
                r,
                0.3f,
                8,
                Color{70, 130, 200, 255}
            );
        }
        else {
            DrawRectangleRounded(
                r,
                0.3f,
                8,
                Color{40, 44, 70, 255}
            );
        }

        // Draw the button text in the center.
        UI::TextCentered(
            ItemLabel(i),
            r.x + r.width * 0.5f,
            r.y + (r.height - 26.0f) * 0.5f,
            26.0f,
            RAYWHITE
        );
    }

    // Display instructions at the bottom of the screen.
    UI::TextCentered(
        "UP / DOWN + ENTER, or mouse",
        cx,
        SCREEN_H - 40.0f,
        18.0f,
        Color{140, 150, 180, 255}
    );
}

