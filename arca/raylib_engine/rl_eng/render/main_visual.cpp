#include "raylib.h"
#include "../engine/Track.h"
#include "../engine/Agent.h"
#include "Renderer.h"
#include "../engine/TrackPresets.h"
#include <algorithm>

struct TrackEntry {
    const char* name;
    Track (*fn)();
};

static const TrackEntry TRACK_LIST[] = {
    {"Circle",           TrackPresets::Circle},
    {"Oval",             TrackPresets::Oval},
    {"Rounded square",   TrackPresets::RoundedSquare},
    {"Wavy loop",        TrackPresets::WavyLoop},
    {"Hexagon",          TrackPresets::Hexagon},
    {"Teardrop",         TrackPresets::Teardrop},
    {"Narrow serpentine",TrackPresets::NarrowSerpentine},
    {"Gentle star",      TrackPresets::GentleStar},
    {"Kidney",           TrackPresets::Kidney},
    {"Peanut",           TrackPresets::Peanut},
    {"Cross",            TrackPresets::Cross},
    {"Tri-lobe",         TrackPresets::TriLobe},
    {"Pentagon",         TrackPresets::Pentagon},
    {"Octagon",          TrackPresets::Octagon},
    {"Diamond",          TrackPresets::Diamond},
    {"Four-lobe clover", TrackPresets::FourLobeClover},
    {"Zig-zag loop",     TrackPresets::ZigZagLoop},
    {"Asymmetric egg",   TrackPresets::AsymmetricEgg},
    {"Double bump",      TrackPresets::DoubleBump},
    {"Triple wave",      TrackPresets::TripleWave},
    {"Blob",             TrackPresets::Blob},
    {"Spiky safe",       TrackPresets::SpikySafe},
    {"Chicane wide",     TrackPresets::ChicaneWide},
    {"Dumbbell",         TrackPresets::Dumbbell},
    {"Amoeba",           TrackPresets::Amoeba},
};

static const int TRACK_COUNT = sizeof(TRACK_LIST) / sizeof(TRACK_LIST[0]);

int main() {
    const int screenW = 1350, screenH = 600;
    InitWindow(screenW, screenH, "Agent Playable Test");
    Font font = LoadFontEx("assets/FiraCode.ttf", 32, nullptr, 0);
    if (font.texture.id == 0) font = GetFontDefault();   // fallback if file missing
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);

    auto Txt = [&](const char* s, int x, int y, int size, Color c) {
        DrawTextEx(font, s, {(float)x, (float)y}, (float)size, 0.0f, c);
    };

    SetWindowMinSize(900, 500);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    SetTargetFPS(60);

    int currentTrackIndex = 3; // WavyLoop by default
    Track track = TRACK_LIST[currentTrackIndex].fn();
    Bounds bounds = track.GetBounds(80.0f); // hard play-area limit, 80px beyond the track
    Agent agent;
    agent.position = track.waypoints[0].pos;
    agent.heading = 0.0f;

    float cumulativeReward = 0.0f;
    const float penaltyWeight = 0.5f;
    const float progressWeight = 1.0f;
    float lastProgress = 0.0f;
    bool progressInit = false;

    // track picker panel layout - 3 columns so 25 tracks fit vertically
    const int barH = 32;
    int panelX = 0;                       // computed every frame now
    const int buttonW = 140;
    const int buttonH = 34;
    const int buttonGap = 6;
    const int colGap = 8;
    const int panelW = 3 * buttonW + 2 * colGap;
    const int panelTop = 50 + barH;
    const int rowsPerCol = 9;

auto Button = [&](Rectangle r, const char* label, bool active) -> bool {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, active ? SKYBLUE : (hover ? LIGHTGRAY : GRAY));
    DrawRectangleLinesEx(r, 1.0f, DARKGRAY);
    DrawText(label, (int)r.x + 8, (int)r.y + 8, 14, BLACK);
    return hover && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
};

    float steerSm = 0.0f, throttleSm = 0.0f;
    auto Approach = [](float cur, float target, float step) {
        if (cur < target) return std::min(cur + step, target);
        return std::max(cur - step, target);
    };

    while (!WindowShouldClose()) {
        float dt = std::min(GetFrameTime(), 1.0f / 30.0f);
        int sw = GetScreenWidth(), sh = GetScreenHeight();
        panelX = sw - panelW - 10;

        Rectangle area = {0.0f, (float)barH, (float)(panelX - 10), (float)(sh - barH)};
        float bw = bounds.max.x - bounds.min.x, bh = bounds.max.y - bounds.min.y;
        Camera2D cam = {};
        cam.zoom = std::min(area.width / bw, area.height / bh);
        cam.target = {(bounds.min.x + bounds.max.x) * 0.5f, (bounds.min.y + bounds.max.y) * 0.5f};
        cam.offset = {area.x + area.width * 0.5f, area.y + area.height * 0.5f};

        float steerTarget = 0.0f, throttleTarget = 0.0f;
        if (IsKeyDown(KEY_LEFT)) steerTarget -= 1.0f;
        if (IsKeyDown(KEY_RIGHT)) steerTarget += 1.0f;
        if (IsKeyDown(KEY_UP)) throttleTarget += 1.0f;
        if (IsKeyDown(KEY_DOWN)) throttleTarget -= 1.0f;

        steerSm = Approach(steerSm, steerTarget, (steerTarget == 0.0f ? 8.0f : 4.0f) * dt);
        throttleSm = Approach(throttleSm, throttleTarget, (throttleTarget == 0.0f ? 4.0f : 3.0f) * dt);
        float steer = steerSm;
        float throttle = throttleSm; 
        // handle track picker clicks
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 mouse = GetMousePosition();
            for (int i = 0; i < TRACK_COUNT; i++) {
                int col = i / rowsPerCol;
                int row = i % rowsPerCol;
                Rectangle btn = { (float)(panelX + col * (buttonW + colGap)),
                                   (float)(panelTop + row * (buttonH + buttonGap)),
                                   (float)buttonW, (float)buttonH };
                if (CheckCollisionPointRec(mouse, btn)) {
                    currentTrackIndex = i;
                    track = TRACK_LIST[currentTrackIndex].fn();
                    bounds = track.GetBounds(80.0f);
                    bounds.min.x = std::max(bounds.min.x, 0.0f);
                    bounds.min.y = std::max(bounds.min.y, 0.0f);
                    bounds.max.x = std::min(bounds.max.x, (float)screenW);
                    bounds.max.y = std::min(bounds.max.y, (float)screenH);
                    agent.position = track.waypoints[0].pos;
                    agent.heading = 0.0f;
                    agent.speed = 0.0f;
                    cumulativeReward = 0.0f;
                    progressInit = false;
                    break;
                }
            }
        }

        agent.Update(dt, steer, throttle);

        // hard boundary - agent cannot leave the play area
        bool hitBoundary = false;
        if (agent.position.x < bounds.min.x) { agent.position.x = bounds.min.x; hitBoundary = true; }
        if (agent.position.x > bounds.max.x) { agent.position.x = bounds.max.x; hitBoundary = true; }
        if (agent.position.y < bounds.min.y) { agent.position.y = bounds.min.y; hitBoundary = true; }
        if (agent.position.y > bounds.max.y) { agent.position.y = bounds.max.y; hitBoundary = true; }
        if (hitBoundary) agent.speed = 0.0f;

        OffTrackResult info = track.GetOffTrackInfo(agent.position);
        float progress = track.GetArcLengthProgress(info.segmentIndex, info.segmentT);

        if (!progressInit) { lastProgress = progress; progressInit = true; }
        float progressDelta = progress - lastProgress;
        float total = track.TotalLength();
        if (progressDelta < -total * 0.5f) progressDelta += total;
        if (progressDelta > total * 0.5f) progressDelta -= total;
        lastProgress = progress;

        float reward = progressWeight * progressDelta - penaltyWeight * info.penalty;
        cumulativeReward += reward;

        BeginDrawing();
        ClearBackground(RAYWHITE);

          BeginMode2D(cam);
            Renderer::DrawTrack(track);
            Renderer::DrawBounds(bounds);
            Renderer::DrawAgent(agent, info.penalty > 0.0f);
        EndMode2D();

        // top bar
        DrawRectangle(0, 0, sw, barH, DARKGRAY);
        bool borderless = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        if (Button({8, 4, 90, 24}, "Windowed", !IsWindowMaximized() && !borderless)) {
            if (borderless) ToggleBorderlessWindowed();
                RestoreWindow();
        }

        if (Button({104, 4, 90, 24}, "Maximize", IsWindowMaximized())) {
            if (borderless) ToggleBorderlessWindowed();
            MaximizeWindow();
        }

        if (Button({200, 4, 90, 24}, "Fullscreen", borderless)) {
            ToggleBorderlessWindowed();
        }

        int hy = barH + 10;
        DrawText(TextFormat("Speed: %.1f", agent.speed), 10, hy, 18, BLACK);
        DrawText(TextFormat("Off-track distance: %.2f", info.distance), 10, hy + 22, 18, BLACK);
        DrawText(TextFormat("Penalty this frame: %.2f", info.penalty), 10, hy + 44, 18, BLACK);
        DrawText(TextFormat("Progress: %.2f / %.2f", progress, total), 10, hy + 66, 18, BLACK);
        DrawText(TextFormat("Cumulative reward: %.2f", cumulativeReward), 10, hy + 88, 18, BLACK);
        DrawText("UP/DOWN throttle, LEFT/RIGHT steer, F11 fullscreen", 10, hy + 110, 18, GRAY);
        // track picker panel
        DrawText("Tracks", panelX, 20, 18, BLACK);
        Vector2 mouse = GetMousePosition();
        for (int i = 0; i < TRACK_COUNT; i++) {
            int col = i / rowsPerCol;
            int row = i % rowsPerCol;
            Rectangle btn = { (float)(panelX + col * (buttonW + colGap)),
                               (float)(panelTop + row * (buttonH + buttonGap)),
                               (float)buttonW, (float)buttonH };
            bool active = (i == currentTrackIndex);
            bool hovered = CheckCollisionPointRec(mouse, btn);

            Color fill = active ? SKYBLUE : (hovered ? LIGHTGRAY : GRAY);
            DrawRectangleRec(btn, fill);
            DrawRectangleLinesEx(btn, 1.0f, DARKGRAY);
            DrawText(TRACK_LIST[i].name, (int)btn.x + 6, (int)btn.y + 8, 13, BLACK);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
