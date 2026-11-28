
#include "PlatformerGame.h"
#include "UI.h"

#include <algorithm>
#include <cmath>

namespace {

// --------------------------------
// LEVEL SETTINGS
// --------------------------------

// Size of each tile in the level.
const float T = 40.0f;

// Number of columns and rows in the level.
const int COLS = 120;
const int ROWS = 18;

// --------------------------------
// PLAYER SETTINGS
// --------------------------------

const float PW = 28.0f;
const float PH = 36.0f;

const float MAX_RUN = 280.0f;
const float GRAVITY = 1700.0f;
const float JUMP_VEL = -660.0f;
const float MAX_FALL = 900.0f;
const float STOMP_VEL = -420.0f;

// --------------------------------
// ENEMY SETTINGS
// --------------------------------

const float EW = 32.0f;
const float EH = 32.0f;

const float ENEMY_SPEED = 60.0f;

// --------------------------------
// GROUND SETTINGS
// --------------------------------

// The level has 18 rows.
// Each row is 40 pixels high.
// Total level height = 720 pixels.

}

// Constructor: Initialize the platformer game.
PlatformerGame::PlatformerGame() {

    Reset();
}

// Get the tile at a particular column and row.
char PlatformerGame::Tile(int c, int r) const {

    // Return an empty tile if the position is outside the level.
    if (c < 0 || c >= COLS || r < 0 || r >= ROWS) {
        return '.';
    }

    return grid[r][c];
}

// Check whether a tile is solid.
bool PlatformerGame::Solid(int c, int r) const {

    // Create invisible walls at both ends of the level.
    if (c < 0 || c >= COLS) {
        return true;
    }

    return Tile(c, r) == '#';
}

// Get the player's collision rectangle.
Rectangle PlatformerGame::PlayerRect() const {

    return {
        px,
        py,
        PW,
        PH
    };
}

// --------------------------------
// BUILD LEVEL
// --------------------------------

// Create the level layout, coins, enemies and goal.
void PlatformerGame::BuildLevel() {

    // Fill the entire level with empty spaces.
    grid.assign(ROWS, std::string(COLS, '.'));

    // Helper function to fill a rectangular area with a tile.
    auto fill = [&](int c0, int r0, int c1, int r1, char ch) {

        for (int r = r0; r <= r1; r++) {

            for (int c = c0; c <= c1; c++) {

                grid[r][c] = ch;
            }
        }
    };

    // Create the ground.
    // The ground starts at row 15.
    fill(0, 15, COLS - 1, 17, '#');

    // --------------------------------
    // PITS
    // --------------------------------

    // These areas remove parts of the ground.
    const int pits[][2] = {
        {22, 25},
        {44, 47},
        {70, 73},
        {96, 99}
    };

    for (const auto& p : pits) {

        fill(p[0], 15, p[1], 17, '.');
    }

    // --------------------------------
    // FLOATING PLATFORMS
    // --------------------------------

    fill(10, 13, 13, 13, '#');

    fill(30, 13, 33, 13, '#');

    fill(36, 11, 39, 11, '#');

    fill(52, 13, 55, 13, '#');

    fill(58, 11, 61, 11, '#');

    fill(78, 13, 81, 13, '#');

    // --------------------------------
    // WALLS AND STAIRS
    // --------------------------------

    // Create a wall.
    fill(64, 13, 65, 14, '#');

    // Create stairs.
    fill(104, 14, 104, 14, '#');

    fill(105, 13, 105, 14, '#');

    fill(106, 12, 106, 14, '#');

    // --------------------------------
    // SPIKES
    // --------------------------------

    // Place spikes on the ground.
    fill(15, 14, 16, 14, '^');

    fill(40, 14, 41, 14, '^');

    fill(84, 14, 85, 14, '^');

    fill(90, 14, 91, 14, '^');

    // --------------------------------
    // COINS
    // --------------------------------

    // Coin positions are stored as column and row values.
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

        {108, 14}, {109, 14}, {110, 14}
    };

    // Remove old coins.
    coins.clear();

    // Create coins at the positions listed above.
    for (const auto& c : cs) {

        float coinX = c[0] * T + T * 0.5f;
        float coinY = c[1] * T + T * 0.5f;

        coins.push_back({
            {coinX, coinY},
            false
        });
    }

    // --------------------------------
    // ENEMIES
    // --------------------------------

    // Starting column positions of enemies.
    const int es[] = {
        28, 50, 76, 93, 102, 114
    };

    // Remove old enemies.
    enemies.clear();

    // Create enemies at their starting positions.
    for (int c : es) {

        enemies.push_back({
            c * T + 4.0f,
            15 * T - EH,
            -1.0f,
            true
        });
    }

    // --------------------------------
    // GOAL
    // --------------------------------

    // Create the finish flag at the end of the level.
    goal = {
        112 * T,
        15 * T - 120.0f,
        T,
        120.0f
    };
}

// --------------------------------
// RESET GAME
// --------------------------------

// Reset the player and rebuild the level.
void PlatformerGame::Reset() {

    BuildLevel();

    state = State::Playing;

    // Set the player's starting position.
    px = 2 * T;
    py = 15 * T - PH;

    // Reset player movement.
    vx = 0.0f;
    vy = 0.0f;

    onGround = false;

    // Reset jump timing.
    coyote = 0.0f;
    jumpBuf = 0.0f;

    // Player initially faces right.
    facing = 1.0f;

    // Reset timers and collected coins.
    timer = 0.0f;
    deathTimer = 0.0f;
    coinsTaken = 0;

    // Set the camera to the player's starting position.
    camX = std::clamp(
        px,
        SCREEN_W * 0.5f,
        COLS * T - SCREEN_W * 0.5f
    );
}

// Handle the player's death.
void PlatformerGame::Die() {

    state = State::Dead;

    deathTimer = 0.0f;
}

// --------------------------------
// PLAYER MOVEMENT
// --------------------------------

// Move the player horizontally and check for collisions.
void PlatformerGame::MoveX(float dx) {

    px += dx;

    // Find the tiles occupied by the player.
    int c0 = (int)std::floor(px / T);

    int c1 = (int)std::floor((px + PW - 0.01f) / T);

    int r0 = (int)std::floor(py / T);

    int r1 = (int)std::floor((py + PH - 0.01f) / T);

    // Check every tile the player is touching.
    for (int r = r0; r <= r1; r++) {

        for (int c = c0; c <= c1; c++) {

            if (!Solid(c, r)) {
                continue;
            }

            // If moving right, place the player beside the tile.
            if (dx > 0.0f) {

                px = c * T - PW;
            }

            // If moving left, place the player beside the tile.
            else if (dx < 0.0f) {

                px = (c + 1) * T;
            }

            // Stop horizontal movement after collision.
            vx = 0.0f;

            return;
        }
    }
}

// Move the player vertically and check for collisions.
void PlatformerGame::MoveY(float dy) {

    py += dy;

    // Find the tiles occupied by the player.
    int c0 = (int)std::floor(px / T);

    int c1 = (int)std::floor((px + PW - 0.01f) / T);

    int r0 = (int)std::floor(py / T);

    int r1 = (int)std::floor((py + PH - 0.01f) / T);

    // Check every tile the player is touching.
    for (int r = r0; r <= r1; r++) {

        for (int c = c0; c <= c1; c++) {

            if (!Solid(c, r)) {
                continue;
            }

            // If the player is falling, land on the tile.
            if (dy > 0.0f) {

                py = r * T - PH;

                onGround = true;
            }

            // If the player is jumping, stop at the bottom of the tile.
            else if (dy < 0.0f) {

                py = (r + 1) * T;
            }

            // Stop vertical movement after collision.
            vy = 0.0f;

            return;
        }
    }
}

// --------------------------------
// SPIKE COLLISION
// --------------------------------

// Check whether the player is touching any spikes.
bool PlatformerGame::TouchingSpikes() const {

    Rectangle pr = PlayerRect();

    // Find the tiles occupied by the player.
    int c0 = (int)std::floor(pr.x / T);

    int c1 = (int)std::floor((pr.x + pr.width) / T);

    int r0 = (int)std::floor(pr.y / T);

    int r1 = (int)std::floor((pr.y + pr.height) / T);

    // Check all nearby tiles.
    for (int r = r0; r <= r1; r++) {

        for (int c = c0; c <= c1; c++) {

            // Continue if the tile is not a spike.
            if (Tile(c, r) != '^') {
                continue;
            }

            // Create a collision rectangle for the spike.
            Rectangle sp = {
                c * T + 6.0f,
                r * T + T * 0.45f,
                T - 12.0f,
                T * 0.55f
            };

            // Check whether the player touches the spike.
            if (CheckCollisionRecs(pr, sp)) {

                return true;
            }
        }
    }

    return false;
}

// --------------------------------
// ENEMY UPDATE
// --------------------------------

// Move enemies and check for collisions with the player.
void PlatformerGame::UpdateEnemies(float dt) {

    for (auto& e : enemies) {

        // Skip enemies that are already defeated.
        if (!e.alive) {
            continue;
        }

        // Calculate the enemy's next horizontal position.
        float nx = e.x + e.dir * ENEMY_SPEED * dt;

        float leadX = nx;

        // Find the front side of the enemy.
        if (e.dir > 0.0f) {

            leadX = nx + EW;
        }

        // Find the tile in front of the enemy.
        int col = (int)std::floor(leadX / T);

        int rowMid = (int)std::floor((e.y + EH * 0.5f) / T);

        int rowBelow = (int)std::floor((e.y + EH + 1.0f) / T);

        // Turn around if there is a wall or no ground ahead.
        if (Solid(col, rowMid) || !Solid(col, rowBelow)) {

            e.dir = -e.dir;
        }

        else {

            e.x = nx;
        }

        // Create the enemy's collision rectangle.
        Rectangle er = {
            e.x,
            e.y,
            EW,
            EH
        };

        // Check collision between the player and enemy.
        if (CheckCollisionRecs(PlayerRect(), er)) {

            // The player can defeat an enemy by jumping on it.
            if (vy > 0.0f && (py + PH) - e.y < 22.0f) {

                e.alive = false;

                // Bounce the player upwards.
                vy = STOMP_VEL;
            }

            // Otherwise, the player dies.
            else {

                Die();

                return;
            }
        }
    }
}

// --------------------------------
// GAME UPDATE
// --------------------------------

// Update the player, enemies, coins and camera.
void PlatformerGame::Update(float dt) {

    // Press R to restart the level.
    if (IsKeyPressed(KEY_R)) {

        Reset();

        return;
    }

    // --------------------------------
    // DEAD STATE
    // --------------------------------

    if (state == State::Dead) {

        deathTimer += dt;

        // Restart after the player presses SPACE or ENTER.
        if (deathTimer > 0.4f) {

            if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {

                Reset();
            }
        }

        return;
    }

    // --------------------------------
    // WON STATE
    // --------------------------------

    if (state == State::Won) {

        // Restart the level when the player presses SPACE or ENTER.
        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {

            Reset();
        }

        return;
    }

    // Update the game timer.
    timer += dt;

    // --------------------------------
    // HORIZONTAL MOVEMENT
    // --------------------------------

    float dir = 0.0f;

    // Move left.
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {

        dir -= 1.0f;
    }

    // Move right.
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {

        dir += 1.0f;
    }

    // Update the direction the player is facing.
    if (dir != 0.0f) {

        facing = dir;
    }

    // Calculate the target movement speed.
    float target = dir * MAX_RUN;

    // Calculate acceleration based on movement and ground contact.
    float accel = 0.0f;

    if (dir != 0.0f) {

        if (onGround) {
            accel = 2600.0f;
        }
        else {
            accel = 1800.0f;
        }
    }

    // Calculate how quickly the player slows down.
    else {

        if (onGround) {
            accel = 3200.0f;
        }
        else {
            accel = 600.0f;
        }
    }

    // Increase horizontal speed if below the target speed.
    if (vx < target) {

        vx = std::min(vx + accel * dt, target);
    }

    // Decrease horizontal speed if above the target speed.
    else if (vx > target) {

        vx = std::max(vx - accel * dt, target);
    }

    // --------------------------------
    // JUMPING
    // --------------------------------

    // Check whether the player has just pressed a jump button.
    bool jumpPressed = false;

    if (IsKeyPressed(KEY_SPACE) ||
        IsKeyPressed(KEY_UP) ||
        IsKeyPressed(KEY_W)) {

        jumpPressed = true;
    }

    // Check whether the player is currently holding a jump button.
    bool jumpDown = false;

    if (IsKeyDown(KEY_SPACE) ||
        IsKeyDown(KEY_UP) ||
        IsKeyDown(KEY_W)) {

        jumpDown = true;
    }

    // Jump buffer:
    // Remember a jump button press for a short time.
    if (jumpPressed) {

        jumpBuf = 0.12f;
    }
    else {

        jumpBuf = std::max(0.0f, jumpBuf - dt);
    }

    // Coyote time:
    // Allow jumping for a short time after leaving a platform.
    if (onGround) {

        coyote = 0.10f;
    }
    else {

        coyote = std::max(0.0f, coyote - dt);
    }

    // Jump if both jump buffer and coyote time are active.
    if (jumpBuf > 0.0f && coyote > 0.0f) {

        vy = JUMP_VEL;

        jumpBuf = 0.0f;

        coyote = 0.0f;
    }

    // --------------------------------
    // GRAVITY
    // --------------------------------

    float g = GRAVITY;

    // Increase gravity when the player releases the jump button
    // while moving upwards. This allows variable jump height.
    if (vy < 0.0f && !jumpDown) {

        g *= 2.2f;
    }

    // Apply gravity and limit falling speed.
    vy = std::min(vy + g * dt, MAX_FALL);

    // --------------------------------
    // APPLY MOVEMENT
    // --------------------------------

    onGround = false;

    // Move the player horizontally.
    MoveX(vx * dt);

    // Move the player vertically.
    MoveY(vy * dt);

    // --------------------------------
    // HAZARDS
    // --------------------------------

    // Check whether the player has fallen below the level.
    if (py > ROWS * T + 60.0f) {

        Die();

        return;
    }

    // Check whether the player touches spikes.
    if (TouchingSpikes()) {

        Die();

        return;
    }

    // Update enemies and check for collisions.
    UpdateEnemies(dt);

    // Stop updating if the player died.
    if (state == State::Dead) {

        return;
    }

    // --------------------------------
    // COIN COLLECTION
    // --------------------------------

    Rectangle pr = PlayerRect();

    for (auto& c : coins) {

        // Skip coins that have already been collected.
        if (c.taken) {
            continue;
        }

        // Check whether the player touches the coin.
        if (CheckCollisionCircleRec(c.pos, 12.0f, pr)) {

            c.taken = true;

            coinsTaken++;
        }
    }

    // --------------------------------
    // LEVEL COMPLETION
    // --------------------------------

    // Check whether the player has reached the goal.
    if (CheckCollisionRecs(pr, goal)) {

        state = State::Won;
    }

    // --------------------------------
    // CAMERA MOVEMENT
    // --------------------------------

    // Calculate the camera's target position.
    float tx = std::clamp(
        px + PW * 0.5f,
        SCREEN_W * 0.5f,
        COLS * T - SCREEN_W * 0.5f
    );

    // Smoothly move the camera towards the target position.
    camX += (tx - camX) * std::min(1.0f, 8.0f * dt);
}

// --------------------------------
// DRAW GAME
// --------------------------------

// Draw the level, player, enemies and HUD.
void PlatformerGame::Draw() {

    // --------------------------------
    // BACKGROUND
    // --------------------------------

    // Draw the sky background.
    DrawRectangleGradientV(
        0,
        0,
        SCREEN_W,
        SCREEN_H,
        Color{90, 150, 230, 255},
        Color{200, 225, 250, 255}
    );

    // --------------------------------
    // CAMERA
    // --------------------------------

    Camera2D cam{};

    cam.target = {
        camX,
        SCREEN_H * 0.5f
    };

    cam.offset = {
        SCREEN_W * 0.5f,
        SCREEN_H * 0.5f
    };

    cam.rotation = 0.0f;

    cam.zoom = 1.0f;

    // Start drawing objects using the camera.
    BeginMode2D(cam);

    // Find which columns are currently visible.
    int c0 = std::max(
        0,
        (int)((camX - SCREEN_W * 0.5f) / T) - 1
    );

    int c1 = std::min(
        COLS - 1,
        (int)((camX + SCREEN_W * 0.5f) / T) + 1
    );

    // --------------------------------
    // DRAW LEVEL TILES
    // --------------------------------

    for (int r = 0; r < ROWS; r++) {

        for (int c = c0; c <= c1; c++) {

            char t = grid[r][c];

            float x = c * T;
            float y = r * T;

            // Draw solid ground and platforms.
            if (t == '#') {

                DrawRectangle(
                    (int)x,
                    (int)y,
                    (int)T,
                    (int)T,
                    Color{120, 80, 50, 255}
                );

                // Draw the outline of the tile.
                DrawRectangleLines(
                    (int)x,
                    (int)y,
                    (int)T,
                    (int)T,
                    Color{90, 58, 36, 255}
                );

                // Draw grass on top of solid tiles.
                if (Tile(c, r - 1) != '#') {

                    DrawRectangle(
                        (int)x,
                        (int)y,
                        (int)T,
                        9,
                        Color{90, 190, 70, 255}
                    );
                }
            }

            // Draw spikes.
            else if (t == '^') {

                DrawTriangle(
                    {x + T * 0.5f, y + 14.0f},
                    {x + 2.0f, y + T},
                    {x + T - 2.0f, y + T},
                    Color{210, 215, 225, 255}
                );

                // Draw the outline of the spikes.
                DrawTriangleLines(
                    {x + T * 0.5f, y + 14.0f},
                    {x + 2.0f, y + T},
                    {x + T - 2.0f, y + T},
                    Color{70, 70, 90, 255}
                );
            }
        }
    }

    // --------------------------------
    // GOAL FLAG
    // --------------------------------

    // Draw the flag pole.
    DrawRectangle(
        (int)goal.x + 16,
        (int)goal.y,
        6,
        (int)goal.height,
        Color{220, 220, 225, 255}
    );

    // Draw the green flag.
    DrawTriangle(
        {goal.x + 22.0f, goal.y + 4.0f},
        {goal.x + 22.0f, goal.y + 40.0f},
        {goal.x + 64.0f, goal.y + 22.0f},
        Color{60, 200, 90, 255}
    );

    // --------------------------------
    // COINS
    // --------------------------------

    for (const auto& c : coins) {

        // Do not draw coins that have already been collected.
        if (c.taken) {
            continue;
        }

        // Draw the coin.
        DrawCircleV(
            c.pos,
            10.0f,
            Color{255, 215, 0, 255}
        );

        // Draw the coin outline.
        DrawCircleLines(
            (int)c.pos.x,
            (int)c.pos.y,
            10.0f,
            Color{170, 120, 0, 255}
        );
    }

    // --------------------------------
    // ENEMIES
    // --------------------------------

    for (const auto& e : enemies) {

        // Skip defeated enemies.
        if (!e.alive) {
            continue;
        }

        // Draw the enemy's body.
        DrawRectangle(
            (int)e.x,
            (int)e.y,
            (int)EW,
            (int)EH,
            Color{150, 40, 60, 255}
        );

        // Draw the enemy's eyes.
        DrawRectangle(
            (int)e.x + 6,
            (int)e.y + 8,
            7,
            7,
            WHITE
        );

        DrawRectangle(
            (int)e.x + 19,
            (int)e.y + 8,
            7,
            7,
            WHITE
        );

        // Draw the pupils.
        DrawRectangle(
            (int)e.x + 8,
            (int)e.y + 10,
            3,
            4,
            BLACK
        );

        DrawRectangle(
            (int)e.x + 21,
            (int)e.y + 10,
            3,
            4,
            BLACK
        );
    }

    // --------------------------------
    // PLAYER
    // --------------------------------

    // Draw the player's body.
    DrawRectangle(
        (int)px,
        (int)py,
        (int)PW,
        (int)PH,
        Color{235, 100, 50, 255}
    );

    // Draw the top part of the player.
    DrawRectangle(
        (int)px,
        (int)py,
        (int)PW,
        8,
        Color{160, 50, 30, 255}
    );

    // Calculate the eye position based on the direction the player faces.
    float eyeX = px + 4.0f;

    if (facing > 0.0f) {

        eyeX = px + 16.0f;
    }

    // Draw the player's eye.
    DrawRectangle(
        (int)eyeX,
        (int)py + 12,
        8,
        8,
        WHITE
    );

    // Calculate the pupil position.
    int pupilX = 1;

    if (facing > 0.0f) {

        pupilX = 4;
    }

    // Draw the pupil.
    DrawRectangle(
        (int)eyeX + pupilX,
        (int)py + 14,
        3,
        4,
        BLACK
    );

    // Finish drawing objects using the camera.
    EndMode2D();

    // --------------------------------
    // HUD (HEADS-UP DISPLAY)
    // --------------------------------

    // Show menu and restart instructions.
    UI::Text(
        "ESC: menu   R: restart",
        14.0f,
        10.0f,
        18.0f,
        WHITE
    );

    // Display the number of collected coins.
    UI::Text(
        TextFormat("Coins %d / %d", coinsTaken, (int)coins.size()),
        14.0f,
        36.0f,
        24.0f,
        Color{255, 230, 80, 255}
    );

    // Display the time taken.
    UI::Text(
        TextFormat("Time %.1f", timer),
        14.0f,
        66.0f,
        20.0f,
        WHITE
    );

    // --------------------------------
    // GAME OVER SCREEN
    // --------------------------------

    if (state == State::Dead) {

        // Draw a transparent black overlay.
        DrawRectangle(
            0,
            0,
            SCREEN_W,
            SCREEN_H,
            Color{0, 0, 0, 110}
        );

        // Display the death message.
        UI::TextShadow(
            "YOU DIED",
            SCREEN_W * 0.5f,
            250.0f,
            72.0f,
            Color{255, 90, 80, 255}
        );

        // Display restart instructions.
        UI::TextShadow(
            "SPACE / R to retry",
            SCREEN_W * 0.5f,
            340.0f,
            28.0f,
            WHITE
        );
    }

    // --------------------------------
    // LEVEL COMPLETE SCREEN
    // --------------------------------

    else if (state == State::Won) {

        // Draw a transparent black overlay.
        DrawRectangle(
            0,
            0,
            SCREEN_W,
            SCREEN_H,
            Color{0, 0, 0, 110}
        );

        // Display the level completion message.
        UI::TextShadow(
            "LEVEL COMPLETE",
            SCREEN_W * 0.5f,
            230.0f,
            72.0f,
            Color{120, 240, 140, 255}
        );

        // Display collected coins and completion time.
        UI::TextShadow(
            TextFormat(
                "Coins %d / %d    Time %.1f s",
                coinsTaken,
                (int)coins.size(),
                timer
            ),
            SCREEN_W * 0.5f,
            330.0f,
            30.0f,
            WHITE
        );

        // Display restart instructions.
        UI::TextShadow(
            "SPACE / R to play again",
            SCREEN_W * 0.5f,
            390.0f,
            26.0f,
            WHITE
        );
    }
}

