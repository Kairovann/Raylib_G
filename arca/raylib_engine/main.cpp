
// Arcade launcher: Main menu and four games.
// Available games: Flappy Bird, Platformer, Track Racer and Traffic Dodge.
// Press ESC inside a game to return to the main menu.

#include "raylib.h"

#include <algorithm>
#include <memory>

#include "rl_eng/games/Game.h"
#include "rl_eng/games/UI.h"
#include "rl_eng/games/Menu.h"
#include "rl_eng/games/FlappyGame.h"
#include "rl_eng/games/PlatformerGame.h"
#include "rl_eng/games/TrackGame.h"
#include "rl_eng/games/TrafficGame.h"

int main() {

    // Set window options before creating the window.
    // SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);

    // Create the game window.
    InitWindow(SCREEN_W, SCREEN_H, "Arcade");

    // Disable the default ESC key exit behavior.
    // We use ESC to return to the main menu instead.
    SetExitKey(KEY_NULL);

    // Set the game to run at 60 frames per second.
    SetTargetFPS(60);

    // Initialize the shared text system.
    UI::Init();

    // Create the main menu.
    Menu menu;

    // Store the currently running game.
    std::unique_ptr<Game> game;

    // This variable controls when the main loop should stop.
    bool quit = false;

    // Main game loop.
    while (quit == false && WindowShouldClose() == false) {

        // Get the time taken by the previous frame.
        // Limit the maximum delta time to avoid large game updates.
        float dt = std::min(GetFrameTime(), 1.0f / 30.0f);

        // If no game is running, show and update the main menu.
        if (!game) {

            // Check which menu option the player selected.
            switch (menu.Update()) {

                case MenuAction::Flappy:
                    game = std::make_unique<FlappyGame>();
                    break;

                case MenuAction::Platformer:
                    game = std::make_unique<PlatformerGame>();
                    break;

                case MenuAction::Racer:
                    game = std::make_unique<TrackGame>();
                    break;

                case MenuAction::Traffic:
                    game = std::make_unique<TrafficGame>();
                    break;

                case MenuAction::Exit:
                    quit = true;
                    break;

                case MenuAction::None:
                    // No menu action was selected.
                    break;
            }
        }

        // If a game is running and the player presses ESC,
        // close the current game and return to the main menu.
        else if (IsKeyPressed(KEY_ESCAPE)) {

            game.reset();
        }

        // If a game is running, update its logic.
        else {

            game->Update(dt);
        }

        // Start drawing the current frame.
        BeginDrawing();

        // Clear the screen with a black background.
        ClearBackground(BLACK);

        // Draw the running game or the main menu.
        if (game) {
            game->Draw();
        }
        else {
            menu.Draw();
        }

        // Finish drawing the current frame.
        EndDrawing();
    }

    // Close the current game if one is still running.
    game.reset();

    // Unload shared font resources.
    UI::Shutdown();

    // Close the game window.
    CloseWindow();

    return 0;
}

