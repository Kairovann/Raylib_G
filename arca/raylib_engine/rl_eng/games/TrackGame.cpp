#include "TrackGame.h"
#include "../engine/TrackPresets.h"
#include "../render/Renderer.h"
#include "UI.h"
#include <algorithm>
#include <cmath>

namespace {

struct TrackEntry {
    const char* name;
    Track (*fn)();
};

const TrackEntry TRACK_LIST[] = {
    {"Circle",            TrackPresets::Circle},
    {"Oval",              TrackPresets::Oval},
    {"Rounded square",    TrackPresets::RoundedSquare},
    {"Wavy loop",         TrackPresets::WavyLoop},
    {"Hexagon",           TrackPresets::Hexagon},
    {"Teardrop",          TrackPresets::Teardrop},
    {"Narrow serpentine", TrackPresets::NarrowSerpentine},
    {"Gentle star",       TrackPresets::GentleStar},
    {"Kidney",            TrackPresets::Kidney},
    {"Peanut",            TrackPresets::Peanut},
    {"Cross",             TrackPresets::Cross},
    {"Tri-lobe",          TrackPresets::TriLobe},
    {"Pentagon",          TrackPresets::Pentagon},
    {"Octagon",           TrackPresets::Octagon},
    {"Diamond",           TrackPresets::Diamond},
    {"Four-lobe clover",  TrackPresets::FourLobeClover},
    {"Zig-zag loop",      TrackPresets::ZigZagLoop},
    {"Asymmetric egg",    TrackPresets::AsymmetricEgg},
    {"Double bump",       TrackPresets::DoubleBump},
    {"Triple wave",       TrackPresets::TripleWave},
    {"Blob",              TrackPresets::Blob},
    {"Spiky safe",        TrackPresets::SpikySafe},
    {"Chicane wide",      TrackPresets::ChicaneWide},
    {"Dumbbell",          TrackPresets::Dumbbell},
    {"Amoeba",            TrackPresets::Amoeba},
};
const int TRACK_COUNT = (int)(sizeof(TRACK_LIST) / sizeof(TRACK_LIST[0]));

const int BAR_H = 32;
const int BTN_W = 160;
const int BTN_H = 34;
const int BTN_GAP = 6;
const int COL_GAP = 8;
const int PANEL_W = 3 * BTN_W + 2 * COL_GAP;
const int PANEL_X = SCREEN_W - PANEL_W - 10;
const int PANEL_TOP = BAR_H + 50;
const int ROWS_PER_COL = 9;

const float PENALTY_WEIGHT = 0.5f;
const float PROGRESS_WEIGHT = 1.0f;

Rectangle ButtonRect(int i) {
    int col = i / ROWS_PER_COL;
    int row = i % ROWS_PER_COL;
    return {(float)(PANEL_X + col * (BTN_W + COL_GAP)),
            (float)(PANEL_TOP + row * (BTN_H + BTN_GAP)),
            (float)BTN_W, (float)BTN_H};
}

float Approach(float cur, float target, float step) {
    if (cur < target) return std::min(cur + step, target);
    return std::max(cur - step, target);
}

} // namespace

TrackGame::TrackGame() { Reset(); }

void TrackGame::Reset() { LoadTrack(current); }

void TrackGame::LoadTrack(int index) {
    current = index;
    track = TRACK_LIST[index].fn();
    bounds = track.GetBounds(80.0f);

    agent = Agent();
    agent.position = track.waypoints[0].pos;
    Vec2 d = track.GetSegmentDirection(0);
    agent.heading = std::atan2(d.y, d.x);   // start facing along the track

    steerSm = 0.0f;
    throttleSm = 0.0f;
    cumulativeReward = 0.0f;
    progressInit = false;

    info = track.GetOffTrackInfo(agent.position);
    progress = track.GetArcLengthProgress(info.segmentIndex, info.segmentT);
    lastProgress = progress;
}

void TrackGame::Update(float dt) {
    if (IsKeyPressed(KEY_R)) Reset();

    // keyboard, smoothed
    float steerTarget = 0.0f, throttleTarget = 0.0f;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) steerTarget -= 1.0f;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) steerTarget += 1.0f;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) throttleTarget += 1.0f;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) throttleTarget -= 1.0f;

    steerSm = Approach(steerSm, steerTarget, (steerTarget == 0.0f ? 8.0f : 4.0f) * dt);
    throttleSm = Approach(throttleSm, throttleTarget, (throttleTarget == 0.0f ? 4.0f : 3.0f) * dt);

    // track picker
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse = GetMousePosition();
        for (int i = 0; i < TRACK_COUNT; i++) {
            if (CheckCollisionPointRec(mouse, ButtonRect(i))) {
                LoadTrack(i);
                break;
            }
        }
    }

    agent.Update(dt, steerSm, throttleSm);

    // hard play-area boundary
    bool hit = false;
    if (agent.position.x < bounds.min.x) { agent.position.x = bounds.min.x; hit = true; }
    if (agent.position.x > bounds.max.x) { agent.position.x = bounds.max.x; hit = true; }
    if (agent.position.y < bounds.min.y) { agent.position.y = bounds.min.y; hit = true; }
    if (agent.position.y > bounds.max.y) { agent.position.y = bounds.max.y; hit = true; }
    if (hit) agent.speed = 0.0f;

    info = track.GetOffTrackInfo(agent.position);
    progress = track.GetArcLengthProgress(info.segmentIndex, info.segmentT);

    if (!progressInit) {
        lastProgress = progress;
        progressInit = true;
    }
    float total = track.TotalLength();
    float delta = progress - lastProgress;
    if (delta < -total * 0.5f) delta += total;   // wrapped forward over the start line
    if (delta > total * 0.5f) delta -= total;    // wrapped backward
    lastProgress = progress;

    cumulativeReward += PROGRESS_WEIGHT * delta - PENALTY_WEIGHT * info.penalty;
}

void TrackGame::Draw() {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, RAYWHITE);

    // camera fits the track bounds into the area left of the picker
    Rectangle area = {0.0f, (float)BAR_H, (float)(PANEL_X - 10), (float)(SCREEN_H - BAR_H)};
    float bw = std::max(1.0f, bounds.max.x - bounds.min.x);
    float bh = std::max(1.0f, bounds.max.y - bounds.min.y);
    Camera2D cam{};
    cam.zoom = std::min(area.width / bw, area.height / bh);
    cam.target = {(bounds.min.x + bounds.max.x) * 0.5f, (bounds.min.y + bounds.max.y) * 0.5f};
    cam.offset = {area.x + area.width * 0.5f, area.y + area.height * 0.5f};

    BeginMode2D(cam);
    Renderer::DrawTrack(track);
    Renderer::DrawBounds(bounds);
    Renderer::DrawAgent(agent, info.penalty > 0.0f);
    EndMode2D();

    // top bar
    DrawRectangle(0, 0, SCREEN_W, BAR_H, DARKGRAY);
    UI::Text("Track Racer    ESC: menu    R: reset    UP/DOWN: throttle    LEFT/RIGHT: steer",
             10.0f, 6.0f, 18.0f, RAYWHITE);

    // HUD
    float hy = (float)(BAR_H + 10);
    float total = track.TotalLength();
    UI::Text(TextFormat("Track: %s", TRACK_LIST[current].name), 10.0f, hy, 18.0f, BLACK);
    UI::Text(TextFormat("Speed: %.1f", agent.speed), 10.0f, hy + 22.0f, 18.0f, BLACK);
    UI::Text(TextFormat("Off-track distance: %.2f", info.distance), 10.0f, hy + 44.0f, 18.0f, BLACK);
    UI::Text(TextFormat("Penalty this frame: %.2f", info.penalty), 10.0f, hy + 66.0f, 18.0f, BLACK);
    UI::Text(TextFormat("Progress: %.2f / %.2f", progress, total), 10.0f, hy + 88.0f, 18.0f, BLACK);
    UI::Text(TextFormat("Cumulative reward: %.2f", cumulativeReward), 10.0f, hy + 110.0f, 18.0f, BLACK);
    if (info.penalty > 0.0f) UI::Text("OFF TRACK", 10.0f, hy + 136.0f, 22.0f, RED);

    // track picker
    UI::Text("Tracks", (float)PANEL_X, (float)(BAR_H + 14), 20.0f, BLACK);
    Vector2 mouse = GetMousePosition();
    for (int i = 0; i < TRACK_COUNT; i++) {
        Rectangle btn = ButtonRect(i);
        bool active = (i == current);
        bool hovered = CheckCollisionPointRec(mouse, btn);
        Color fill = active ? SKYBLUE : (hovered ? LIGHTGRAY : GRAY);
        DrawRectangleRec(btn, fill);
        DrawRectangleLinesEx(btn, 1.0f, DARKGRAY);
        UI::Text(TRACK_LIST[i].name, btn.x + 6.0f, btn.y + 10.0f, 13.0f, BLACK);
    }
}
