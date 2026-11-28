
#include "FlappyGame.h"
#include "UI.h"

#include <algorithm>
#include <cmath>

namespace {

// Game physics
const float GRAVITY = 1500.0f;
const float FLAP_VEL = -450.0f;
const float MAX_FALL = 900.0f;

// Bird settings
const float BIRD_X = 320.0f;
const float BIRD_R = 16.0f;

// Pipe settings
const float PIPE_W = 84.0f;
const float PIPE_GAP = 190.0f;
const float PIPE_SPEED = 210.0f;
const float PIPE_SPACING = 360.0f;

// Ground settings
const float GROUND_H = 70.0f;
const float GROUND_Y = SCREEN_H - GROUND_H;

// Starting position of the bird
const float START_Y = SCREEN_H * 0.45f;

}

// Constructor: Initialize the game.
FlappyGame::FlappyGame() {

    Reset();
}

// Check whether the player has pressed a button to flap.
bool FlappyGame::FlapPressed() {

    if (IsKeyPressed(KEY_SPACE) ||
        IsKeyPressed(KEY_UP) ||
        IsKeyPressed(KEY_W) ||
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {

        return true;
    }

    return false;
}

// Reset the game to its starting state.
void FlappyGame::Reset() {

    state = State::Ready;

    birdY = START_Y;
    birdVY = 0.0f;

    score = 0;

    time = 0.0f;
    deadTimer = 0.0f;

    pipes.clear();
}

// Handle the bird's death.
void FlappyGame::Die() {

    state = State::Dead;

    deadTimer = 0.0f;
    birdVY = 0.0f;

    // Update the best score if the current score is higher.
    best = std::max(best, score);
}

// Update the game logic.
void FlappyGame::Update(float dt) {

    // Keep track of the total game time.
    time += dt;

    // --------------------------------
    // READY STATE
    // --------------------------------

    if (state == State::Ready) {

        // Make the bird move up and down slightly.
        birdY = START_Y + std::sin(time * 4.0f) * 8.0f;

        // Start the game when the player presses a button.
        if (FlapPressed()) {

            state = State::Playing;

            birdVY = FLAP_VEL;
        }

        return;
    }

    // --------------------------------
    // DEAD STATE
    // --------------------------------

    if (state == State::Dead) {

        deadTimer += dt;

        // Make the bird fall towards the ground after dying.
        if (birdY < GROUND_Y - BIRD_R) {

            birdVY = std::min(birdVY + GRAVITY * dt, MAX_FALL);

            birdY = std::min(
                birdY + birdVY * dt,
                GROUND_Y - BIRD_R
            );
        }

        // Allow the player to restart after a short delay.
        if (deadTimer > 0.5f) {

            if (FlapPressed() ||
                IsKeyPressed(KEY_R) ||
                IsKeyPressed(KEY_ENTER)) {

                Reset();
            }
        }

        return;
    }

    // --------------------------------
    // PLAYING STATE
    // --------------------------------

    // Make the bird flap when the player presses a button.
    if (FlapPressed()) {

        birdVY = FLAP_VEL;
    }

    // Apply gravity to the bird.
    birdVY = std::min(birdVY + GRAVITY * dt, MAX_FALL);

    // Update the bird's vertical position.
    birdY += birdVY * dt;

    // Prevent the bird from going above the screen.
    if (birdY - BIRD_R < 0.0f) {

        birdY = BIRD_R;
        birdVY = 0.0f;
    }

    // Move the ground pattern.
    groundScroll += PIPE_SPEED * dt;

    // Move all pipes towards the left.
    for (auto& p : pipes) {

        p.x -= PIPE_SPEED * dt;
    }

    // Remove pipes that have completely left the screen.
    if (!pipes.empty()) {

        if (pipes.front().x + PIPE_W < -10.0f) {

            pipes.erase(pipes.begin());
        }
    }

    // Create new pipes when needed.
    if (pipes.empty() || pipes.back().x <= SCREEN_W - PIPE_SPACING) {

        int lo = 150;
        int hi = (int)(GROUND_Y - 150.0f);

        float gapY = (float)GetRandomValue(lo, hi);

        pipes.push_back({
            SCREEN_W + 20.0f,
            gapY,
            false
        });
    }

    // Check whether the bird has passed any pipes.
    for (auto& p : pipes) {

        if (!p.scored && p.x + PIPE_W < BIRD_X - BIRD_R) {

            p.scored = true;

            score++;

            // Update the best score.
            best = std::max(best, score);
        }
    }

    // Check whether the bird has touched the ground.
    if (birdY + BIRD_R >= GROUND_Y) {

        birdY = GROUND_Y - BIRD_R;

        Die();

        return;
    }

    // Get the bird's center position.
    Vector2 c = {
        BIRD_X,
        birdY
    };

    // Check collision with every pipe.
    for (const auto& p : pipes) {

        // Calculate the height of the top pipe.
        float topH = p.gapY - PIPE_GAP * 0.5f;

        // Calculate the starting position of the bottom pipe.
        float botY = p.gapY + PIPE_GAP * 0.5f;

        // Create the top pipe rectangle.
        Rectangle top = {
            p.x,
            0.0f,
            PIPE_W,
            topH
        };

        // Create the bottom pipe rectangle.
        Rectangle bottom = {
            p.x,
            botY,
            PIPE_W,
            GROUND_Y - botY
        };

        // Check whether the bird collides with either pipe.
        if (CheckCollisionCircleRec(c, BIRD_R, top) ||
            CheckCollisionCircleRec(c, BIRD_R, bottom)) {

            Die();

            return;
        }
    }
}

// Draw everything on the screen.
void FlappyGame::Draw() {

    // --------------------------------
    // BACKGROUND
    // --------------------------------

    // Draw the sky with a vertical gradient.
    DrawRectangleGradientV(
        0,
        0,
        SCREEN_W,
        (int)GROUND_Y,
        Color{110, 190, 240, 255},
        Color{200, 232, 250, 255}
    );

    // --------------------------------
    // CLOUDS
    // --------------------------------

    // Draw moving clouds in the background.
    for (int k = 0; k < 5; k++) {

        float cx = std::fmod(
            1000000.0f + k * 330.0f - time * 25.0f,
            SCREEN_W + 240.0f
        ) - 120.0f;

        float cy = 90.0f + (k % 3) * 70.0f;

        Color w = {
            255, 255, 255, 200
        };

        // Draw three circles to create a cloud shape.
        DrawCircle((int)cx, (int)cy, 26, w);

        DrawCircle((int)cx + 28, (int)cy + 6, 22, w);

        DrawCircle((int)cx - 28, (int)cy + 8, 20, w);
    }

    // --------------------------------
    // PIPES
    // --------------------------------

    Color pipeFill = {
        90, 190, 70, 255
    };

    Color pipeEdge = {
        40, 110, 40, 255
    };

    // Draw all pipes.
    for (const auto& p : pipes) {

        float topH = p.gapY - PIPE_GAP * 0.5f;

        float botY = p.gapY + PIPE_GAP * 0.5f;

        // Top pipe.
        Rectangle top = {
            p.x,
            0.0f,
            PIPE_W,
            topH
        };

        // Top pipe cap.
        Rectangle topCap = {
            p.x - 6.0f,
            topH - 28.0f,
            PIPE_W + 12.0f,
            28.0f
        };

        // Bottom pipe.
        Rectangle bot = {
            p.x,
            botY,
            PIPE_W,
            GROUND_Y - botY
        };

        // Bottom pipe cap.
        Rectangle botCap = {
            p.x - 6.0f,
            botY,
            PIPE_W + 12.0f,
            28.0f
        };

        // Draw the pipe bodies.
        DrawRectangleRec(top, pipeFill);
        DrawRectangleRec(bot, pipeFill);

        // Draw the pipe caps.
        DrawRectangleRec(topCap, pipeFill);
        DrawRectangleRec(botCap, pipeFill);

        // Draw outlines around the pipes.
        DrawRectangleLinesEx(top, 3.0f, pipeEdge);
        DrawRectangleLinesEx(bot, 3.0f, pipeEdge);

        DrawRectangleLinesEx(topCap, 3.0f, pipeEdge);
        DrawRectangleLinesEx(botCap, 3.0f, pipeEdge);
    }

    // --------------------------------
    // GROUND
    // --------------------------------

    // Draw the ground.
    DrawRectangle(
        0,
        (int)GROUND_Y,
        SCREEN_W,
        (int)GROUND_H,
        Color{222, 205, 140, 255}
    );

    // Draw the green grass at the top of the ground.
    DrawRectangle(
        0,
        (int)GROUND_Y,
        SCREEN_W,
        14,
        Color{110, 180, 60, 255}
    );

    // Draw moving ground patterns.
    for (float x = -std::fmod(groundScroll, 48.0f);
         x < SCREEN_W;
         x += 48.0f) {

        DrawRectangle(
            (int)x,
            (int)GROUND_Y + 28,
            24,
            8,
            Color{200, 180, 110, 255}
        );
    }

    // --------------------------------
    // BIRD
    // --------------------------------

    // Get the center position of the bird.
    Vector2 bc = {
        BIRD_X,
        birdY
    };

    // Draw the bird's body.
    DrawCircleV(
        bc,
        BIRD_R,
        Color{255, 220, 40, 255}
    );

    // Draw the outline of the bird.
    DrawCircleLines(
        (int)BIRD_X,
        (int)birdY,
        BIRD_R,
        Color{170, 120, 0, 255}
    );

    // Draw the bird's eye.
    DrawCircle(
        (int)BIRD_X + 7,
        (int)birdY - 5,
        5,
        WHITE
    );

    // Draw the bird's pupil.
    DrawCircle(
        (int)BIRD_X + 9,
        (int)birdY - 5,
        2,
        BLACK
    );

    // Draw the bird's beak.
    DrawTriangle(
        {BIRD_X + 12.0f, birdY - 4.0f},
        {BIRD_X + 12.0f, birdY + 6.0f},
        {BIRD_X + 26.0f, birdY + 1.0f},
        Color{255, 140, 30, 255}
    );

    // --------------------------------
    // HUD (HEADS-UP DISPLAY)
    // --------------------------------

    // Show the option to return to the main menu.
    UI::Text(
        "ESC: menu",
        14.0f,
        10.0f,
        18.0f,
        Color{20, 30, 50, 255}
    );

    // Display the current score after the game starts.
    if (state != State::Ready) {

        UI::TextShadow(
            TextFormat("%d", score),
            SCREEN_W * 0.5f,
            40.0f,
            72.0f,
            WHITE
        );
    }

    // Display the best score.
    UI::Text(
        TextFormat("Best: %d", best),
        SCREEN_W - 160.0f,
        10.0f,
        20.0f,
        Color{20, 30, 50, 255}
    );

    // --------------------------------
    // READY SCREEN
    // --------------------------------

    if (state == State::Ready) {

        UI::TextShadow(
            "FLAPPY BIRD",
            SCREEN_W * 0.5f,
            150.0f,
            64.0f,
            WHITE
        );

        UI::TextShadow(
            "Press SPACE / UP / CLICK to flap",
            SCREEN_W * 0.5f,
            520.0f,
            28.0f,
            WHITE
        );
    }

    // --------------------------------
    // GAME OVER SCREEN
    // --------------------------------

    else if (state == State::Dead) {

        // Draw a transparent black overlay.
        DrawRectangle(
            0,
            0,
            SCREEN_W,
            SCREEN_H,
            Color{0, 0, 0, 90}
        );

        // Display the game over message.
        UI::TextShadow(
            "GAME OVER",
            SCREEN_W * 0.5f,
            220.0f,
            72.0f,
            Color{255, 90, 80, 255}
        );

        // Display the current score and best score.
        UI::TextShadow(
            TextFormat("Score %d    Best %d", score, best),
            SCREEN_W * 0.5f,
            320.0f,
            36.0f,
            WHITE
        );

        // Show the restart instruction after a short delay.
        if (deadTimer > 0.5f) {

            UI::TextShadow(
                "SPACE / R to retry",
                SCREEN_W * 0.5f,
                400.0f,
                28.0f,
                WHITE
            );
        }
    }
}

