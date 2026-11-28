#pragma once
#include "Math.h"
 

struct AgentConfig {
    float acceleration = 450.0f;   // peak accel at low speed, tapers to 0 at top speed
    float maxSpeed = 400.0f;
    float maxReverseSpeed = 150.0f;
    float brakeDecel = 600.0f;     // applied when throttle opposes motion
    float drag = 0.6f;             // speed-proportional, gives smooth coasting
    float friction = 40.0f;        // small constant, so it actually stops
    float maxSteerRate = 3.5f;     // radians/sec
};

class Agent {
public:
    Vec2 position = {0.0f, 0.0f};
    float heading = 0.0f;  // radians
    float speed = 0.0f;    // scalar along heading, negative = reverse
 
    AgentConfig config;
 
    // steer: -1 (left) to 1 (right), throttle: -1 (reverse) to 1 (forward)
    void Update(float dt, float steer, float throttle);
 
    Vec2 GetVelocity() const;
};
 

