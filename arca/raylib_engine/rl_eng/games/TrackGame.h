#pragma once
#include "Game.h"
#include "../engine/Track.h"
#include "../engine/Agent.h"

// The prebuilt track game (ported from render/main_visual.cpp into the menu framework).
class TrackGame : public Game {
public:
    TrackGame();
    void Reset() override;
    void Update(float dt) override;
    void Draw() override;

private:
    void LoadTrack(int index);

    int current = 3;                 // Wavy loop by default
    Track track;
    Bounds bounds;
    Agent agent;
    OffTrackResult info;

    float progress = 0.0f;
    float lastProgress = 0.0f;
    bool progressInit = false;
    float cumulativeReward = 0.0f;
    float steerSm = 0.0f;
    float throttleSm = 0.0f;
};
