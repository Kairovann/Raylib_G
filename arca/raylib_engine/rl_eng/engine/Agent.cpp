#include "Agent.h"
#include <algorithm>
#include <cmath>


void Agent::Update(float dt, float steer, float throttle) {
    steer = std::clamp(steer, -1.0f, 1.0f);
    throttle = std::clamp(throttle, -1.0f, 1.0f);

    if (throttle * speed < 0.0f) {
        // input opposes motion: brake hard
        speed += throttle * config.brakeDecel * dt;
    } else {
        // accelerate, tapering to zero at top speed
        float limit = (throttle >= 0.0f) ? config.maxSpeed : config.maxReverseSpeed;
        float ratio = std::min(std::fabs(speed) / limit, 1.0f);
        speed += throttle * config.acceleration * (1.0f - ratio * ratio) * dt;
    }

    // drag: proportional to speed
    speed -= speed * config.drag * dt;

    // constant friction when coasting
    if (std::fabs(throttle) < 0.01f) {
        float step = config.friction * dt;
        if (speed > 0.0f) speed = std::max(0.0f, speed - step);
        else if (speed < 0.0f) speed = std::min(0.0f, speed + step);
    }

    speed = std::clamp(speed, -config.maxReverseSpeed, config.maxSpeed);

    // steering: responsive at low speed, slightly reduced at top speed
    float sf = std::fabs(speed) / config.maxSpeed;
    float steerFactor = std::sqrt(sf) * (1.0f - 0.4f * sf);
    float turnRate = steer * config.maxSteerRate * steerFactor;
    if (speed < 0.0f) turnRate = -turnRate;

    heading += turnRate * dt;
    heading = std::remainder(heading, 6.2831853f);   // keep in [-pi, pi]

    position.x += cosf(heading) * speed * dt;
    position.y += sinf(heading) * speed * dt;
}

Vec2 Agent::GetVelocity() const {
    return {cosf(heading) * speed, sinf(heading) * speed};
}
