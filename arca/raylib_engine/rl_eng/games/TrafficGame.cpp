
#include "TrafficGame.h"
#include "UI.h"

#include <algorithm>
#include <cmath>

namespace
{
    // Road settings
    const int LANES = 3;

    const float LANE_W = 140.0f;
    const float ROAD_W = LANE_W * LANES;
    const float ROAD_X = (SCREEN_W - ROAD_W) * 0.5f;

    // Vehicle sizes
    const float CAR_W = 64.0f;
    const float CAR_H = 112.0f;
    const float TRUCK_H = 190.0f;

    // Player position
    const float PLAYER_Y = SCREEN_H - 170.0f;

    // Speed settings
    const float BASE_START = 330.0f;
    const float BASE_MAX = 820.0f;
    const float BASE_ACCEL = 6.0f;

    const float BOOST = 160.0f;
    const float BRAKE = 110.0f;
    const float MIN_SPEED = 180.0f;

    // Lane movement speed
    const float LANE_SWITCH_SPEED = 1100.0f;

    // Used to check whether a lane is occupied by traffic
    const float SPAWN_BAND = 320.0f;

    // Returns the center position of a lane
    float LaneCenter(int lane)
    {
        return ROAD_X + LANE_W * (lane + 0.5f);
    }

    // Available vehicle colors
    const Color PALETTE[] =
    {
        {230, 200, 40, 255},
        {60, 160, 230, 255},
        {240, 130, 40, 255},
        {150, 90, 200, 255},
        {70, 200, 120, 255},
        {240, 240, 240, 255}
    };

    const int PALETTE_N = (int)(sizeof(PALETTE) / sizeof(PALETTE[0]));

    // Draws a car or truck
    void DrawCar(float cx, float y, float h, Color body, bool truck, bool player)
    {
        const float w = CAR_W;

        // Calculate the left side of the vehicle
        const float x = cx - w * 0.5f;

        // Tire color
        Color tire = {20, 20, 20, 255};

        // Draw vehicle wheels
        if (truck)
        {
            const float wy[3] = {0.06f, 0.52f, 0.76f};

            for (float f : wy)
            {
                DrawRectangleRec(
                    {x - 4.0f, y + h * f, 7.0f, h * 0.16f},
                    tire
                );

                DrawRectangleRec(
                    {x + w - 3.0f, y + h * f, 7.0f, h * 0.16f},
                    tire
                );
            }
        }
        else
        {
            const float wy[2] = {0.10f, 0.66f};

            for (float f : wy)
            {
                DrawRectangleRec(
                    {x - 4.0f, y + h * f, 7.0f, h * 0.22f},
                    tire
                );

                DrawRectangleRec(
                    {x + w - 3.0f, y + h * f, 7.0f, h * 0.22f},
                    tire
                );
            }
        }

        // Draw the truck
        if (truck)
        {
            // Truck cabin
            DrawRectangleRounded(
                {x, y, w, h * 0.34f},
                0.3f,
                6,
                body
            );

            // Truck front window
            DrawRectangleRec(
                {x + 8.0f, y + h * 0.08f, w - 16.0f, h * 0.10f},
                Color{170, 220, 240, 255}
            );

            // Truck cargo section
            DrawRectangleRec(
                {x + 2.0f, y + h * 0.36f, w - 4.0f, h * 0.64f},
                Color{205, 205, 212, 255}
            );

            // Cargo outline
            DrawRectangleLines(
                (int)x + 2,
                (int)(y + h * 0.36f),
                (int)w - 4,
                (int)(h * 0.64f),
                Color{120, 120, 130, 255}
            );

            // Rear lights
            DrawRectangleRec(
                {x + 6.0f, y + h - 8.0f, 10.0f, 5.0f},
                RED
            );

            DrawRectangleRec(
                {x + w - 16.0f, y + h - 8.0f, 10.0f, 5.0f},
                RED
            );
        }
        else
        {
            // Draw a normal car body
            DrawRectangleRounded(
                {x, y, w, h},
                0.35f,
                6,
                body
            );

            // Front windshield
            DrawRectangleRec(
                {x + 8.0f, y + h * 0.24f, w - 16.0f, h * 0.20f},
                Color{170, 220, 240, 255}
            );

            // Rear window
            DrawRectangleRec(
                {x + 10.0f, y + h * 0.64f, w - 20.0f, h * 0.12f},
                Color{150, 200, 220, 255}
            );

            // Add white stripes to the player's car
            if (player)
            {
                DrawRectangleRec(
                    {cx - 4.0f, y + 6.0f, 8.0f, h * 0.18f},
                    RAYWHITE
                );

                DrawRectangleRec(
                    {cx - 4.0f, y + h * 0.78f, 8.0f, h * 0.18f},
                    RAYWHITE
                );
            }

            // Front headlights
            DrawRectangleRec(
                {x + 6.0f, y + 3.0f, 10.0f, 6.0f},
                YELLOW
            );

            DrawRectangleRec(
                {x + w - 16.0f, y + 3.0f, 10.0f, 6.0f},
                YELLOW
            );

            // Rear lights
            DrawRectangleRec(
                {x + 6.0f, y + h - 9.0f, 10.0f, 6.0f},
                RED
            );

            DrawRectangleRec(
                {x + w - 16.0f, y + h - 9.0f, 10.0f, 6.0f},
                RED
            );
        }
    }
}


// Constructor
TrafficGame::TrafficGame()
{
    Reset();
}


// Returns the player's score
int TrafficGame::Score() const
{
    return (int)(distance / 40.0f);
}


// Resets the game
void TrafficGame::Reset()
{
    state = State::Ready;

    cars.clear();

    // Start the player in the middle lane
    lane = 1;
    playerX = LaneCenter(lane);

    // Reset road movement
    roadScroll = 0.0f;

    // Reset speed
    baseSpeed = BASE_START;
    speed = BASE_START;

    // Reset distance and traffic spawning
    distance = 0.0f;
    spawnDist = 250.0f;

    // Reset crash timer
    deadTimer = 0.0f;
}


// Called when the player crashes
void TrafficGame::Die()
{
    state = State::Dead;

    deadTimer = 0.0f;

    // Update the best score
    best = std::max(best, Score());
}


// Attempts to spawn a new vehicle
bool TrafficGame::TrySpawn()
{
    // Check which lanes already have nearby traffic
    bool busy[LANES] = {false, false, false};

    int busyCount = 0;

    for (const auto& c : cars)
    {
        if (c.y < SPAWN_BAND && !busy[c.lane])
        {
            busy[c.lane] = true;
            busyCount++;
        }
    }

    // Do not block all three lanes
    if (busyCount >= 2)
    {
        return false;
    }

    // Select a random lane
    int l = GetRandomValue(0, LANES - 1);

    // Do not spawn a vehicle in an occupied lane
    if (busy[l])
    {
        return false;
    }

    // There is a 15% chance of spawning a truck
    bool truck = GetRandomValue(0, 99) < 15;

    float h;

    if (truck)
    {
        h = TRUCK_H;
    }
    else
    {
        h = CAR_H;
    }

    // Select a random vehicle color
    int colorIndex = GetRandomValue(0, PALETTE_N - 1);

    // Add the new vehicle above the screen
    cars.push_back({
        l,
        -h,
        truck,
        PALETTE[colorIndex]
    });

    return true;
}


// Updates the game every frame
void TrafficGame::Update(float dt)
{
    // Press R to restart the game
    if (IsKeyPressed(KEY_R))
    {
        Reset();
        return;
    }

    // Waiting to start
    if (state == State::Ready)
    {
        if (
            IsKeyPressed(KEY_SPACE) ||
            IsKeyPressed(KEY_ENTER) ||
            IsKeyPressed(KEY_UP)
        )
        {
            state = State::Playing;
        }

        return;
    }

    // Game over state
    if (state == State::Dead)
    {
        deadTimer += dt;

        if (
            deadTimer > 0.5f &&
            (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
        )
        {
            Reset();
        }

        return;
    }

    // Increase the base speed gradually
    baseSpeed = std::min(
        BASE_MAX,
        baseSpeed + BASE_ACCEL * dt
    );

    // Calculate speed changes from player input
    float mod = 0.0f;

    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))
    {
        mod += BOOST;
    }

    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))
    {
        mod -= BRAKE;
    }

    // Calculate the final speed
    speed = std::max(MIN_SPEED, baseSpeed + mod);

    // Move the road and increase the player's distance
    roadScroll += speed * dt;
    distance += speed * dt;


    // Handle lane changes
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
    {
        lane = std::max(0, lane - 1);
    }

    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
    {
        lane = std::min(LANES - 1, lane + 1);
    }

    // Move the player's car smoothly towards the selected lane
    float step = LANE_SWITCH_SPEED * dt;

    float targetX = LaneCenter(lane);

    playerX += std::clamp(
        targetX - playerX,
        -step,
        step
    );


    // Move all traffic vehicles down the screen
    for (auto& c : cars)
    {
        c.y += speed * dt;
    }

    // Remove vehicles that have moved below the screen
    cars.erase(
        std::remove_if(
            cars.begin(),
            cars.end(),
            [](const Car& c)
            {
                return c.y > SCREEN_H + 10.0f;
            }
        ),
        cars.end()
    );


    // Control the distance between spawned vehicles
    spawnDist -= speed * dt;

    if (spawnDist <= 0.0f)
    {
        if (TrySpawn())
        {
            spawnDist = (float)GetRandomValue(300, 460);
        }
    }


    // Check collisions using slightly smaller hitboxes
    Rectangle pr =
    {
        playerX - CAR_W * 0.5f + 6.0f,
        PLAYER_Y + 8.0f,
        CAR_W - 12.0f,
        CAR_H - 16.0f
    };

    for (const auto& c : cars)
    {
        float h;

        if (c.truck)
        {
            h = TRUCK_H;
        }
        else
        {
            h = CAR_H;
        }

        Rectangle cr =
        {
            LaneCenter(c.lane) - CAR_W * 0.5f + 6.0f,
            c.y + 8.0f,
            CAR_W - 12.0f,
            h - 16.0f
        };

        // Check whether the player hit another vehicle
        if (CheckCollisionRecs(pr, cr))
        {
            Die();
            return;
        }
    }
}


// Draws the game screen
void TrafficGame::Draw()
{
    const float roadEnd = ROAD_X + ROAD_W;


    // Draw the grass background
    DrawRectangle(
        0,
        0,
        SCREEN_W,
        SCREEN_H,
        Color{50, 140, 60, 255}
    );

    // Draw moving grass stripes
    const float gs = 120.0f;

    float goff = std::fmod(roadScroll, gs * 2.0f);

    for (
        float y = -gs * 2.0f + goff;
        y < SCREEN_H;
        y += gs * 2.0f
    )
    {
        DrawRectangle(
            0,
            (int)y,
            (int)ROAD_X,
            (int)gs,
            Color{44, 128, 54, 255}
        );

        DrawRectangle(
            (int)roadEnd,
            (int)y,
            SCREEN_W - (int)roadEnd,
            (int)gs,
            Color{44, 128, 54, 255}
        );
    }


    // Draw the road
    DrawRectangle(
        (int)ROAD_X,
        0,
        (int)ROAD_W,
        SCREEN_H,
        Color{60, 60, 66, 255}
    );


    // Draw road curbs and lane markings
    float doff = std::fmod(roadScroll, 80.0f);

    for (
        float y = -80.0f + doff;
        y < SCREEN_H;
        y += 80.0f
    )
    {
        // Left curb
        DrawRectangle(
            (int)ROAD_X - 12,
            (int)y,
            12,
            40,
            Color{220, 40, 40, 255}
        );

        DrawRectangle(
            (int)ROAD_X - 12,
            (int)y + 40,
            12,
            40,
            RAYWHITE
        );

        // Right curb
        DrawRectangle(
            (int)roadEnd,
            (int)y,
            12,
            40,
            Color{220, 40, 40, 255}
        );

        DrawRectangle(
            (int)roadEnd,
            (int)y + 40,
            12,
            40,
            RAYWHITE
        );

        // Lane divider markings
        for (int i = 1; i < LANES; i++)
        {
            DrawRectangle(
                (int)(ROAD_X + LANE_W * i) - 3,
                (int)y,
                6,
                44,
                Color{230, 230, 230, 255}
            );
        }
    }


    // Draw all traffic vehicles
    for (const auto& c : cars)
    {
        float h;

        if (c.truck)
        {
            h = TRUCK_H;
        }
        else
        {
            h = CAR_H;
        }

        DrawCar(
            LaneCenter(c.lane),
            c.y,
            h,
            c.color,
            c.truck,
            false
        );
    }

    // Draw the player's car on top of the traffic
    DrawCar(
        playerX,
        PLAYER_Y,
        CAR_H,
        Color{220, 40, 50, 255},
        false,
        true
    );


    // Draw the score and speed information
    DrawRectangle(
        20,
        20,
        240,
        130,
        Color{0, 0, 0, 130}
    );

    UI::Text(
        TextFormat("Score  %d", Score()),
        34.0f,
        30.0f,
        28.0f,
        WHITE
    );

    UI::Text(
        TextFormat("Speed  %d km/h", (int)(speed * 0.25f)),
        34.0f,
        68.0f,
        22.0f,
        WHITE
    );

    UI::Text(
        TextFormat("Best   %d", std::max(best, Score())),
        34.0f,
        100.0f,
        22.0f,
        Color{255, 220, 80, 255}
    );


    // Draw control instructions
    UI::Text(
        "ESC: menu   R: restart",
        SCREEN_W - 260.0f,
        20.0f,
        18.0f,
        WHITE
    );

    UI::Text(
        "LEFT/RIGHT lane",
        SCREEN_W - 260.0f,
        46.0f,
        18.0f,
        WHITE
    );

    UI::Text(
        "UP boost  DOWN brake",
        SCREEN_W - 260.0f,
        70.0f,
        18.0f,
        WHITE
    );


    // Show the ready screen
    if (state == State::Ready)
    {
        DrawRectangle(
            0,
            0,
            SCREEN_W,
            SCREEN_H,
            Color{0, 0, 0, 80}
        );

        UI::TextShadow(
            "TRAFFIC DODGE",
            SCREEN_W * 0.5f,
            200.0f,
            60.0f,
            WHITE
        );

        UI::TextShadow(
            "Press SPACE to start",
            SCREEN_W * 0.5f,
            290.0f,
            28.0f,
            WHITE
        );
    }

    // Show the game over screen
    else if (state == State::Dead)
    {
        DrawRectangle(
            0,
            0,
            SCREEN_W,
            SCREEN_H,
            Color{0, 0, 0, 110}
        );

        UI::TextShadow(
            "CRASH!",
            SCREEN_W * 0.5f,
            230.0f,
            80.0f,
            Color{255, 90, 80, 255}
        );

        UI::TextShadow(
            TextFormat("Score %d    Best %d", Score(), best),
            SCREEN_W * 0.5f,
            330.0f,
            34.0f,
            WHITE
        );

        if (deadTimer > 0.5f)
        {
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

