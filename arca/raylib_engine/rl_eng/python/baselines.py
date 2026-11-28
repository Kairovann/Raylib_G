"""Hand-coded controllers. They are NOT learning: they check that each environment is
solvable and that its observations mean what the docs say. If a controller cannot play,
the environment (observation, reward, physics) is wrong, not the RL algorithm.
Each takes an observation and returns an action in [-1, 1]."""
import math

import numpy as np


# ---- flappy: obs = [y, vy, dx1, gap1 - y, dx2, gap2 - y] -------------------------------
def flappy_policy(obs):
    gap_offset = obs[3]            # >0 : gap centre is below the bird
    vy = obs[1]
    flap = gap_offset < -0.04 or (gap_offset < -0.0 and vy > 0.3)
    return np.array([1.0 if flap else -1.0], dtype=np.float32)


# ---- traffic: obs = [onehot(3), x, speed, (gap1, gap2, truck) per lane] ----------------
def traffic_policy(obs):
    lane = int(np.argmax(obs[0:3]))
    gaps = np.array([obs[5 + 3 * l] for l in range(3)])
    danger = gaps < 0.14                      # car ahead is close, or already beside us
    target = lane
    if gaps[lane] < 0.45:                     # only move when the current lane is getting crowded
        best = gaps[lane] + 0.05
        for l in range(3):
            if l == lane or danger[l]:
                continue
            if abs(l - lane) == 2 and danger[1]:
                continue                      # would cut through a blocked middle lane
            if gaps[l] > best:
                best, target = gaps[l], l
    lane_cmd = [-1.0, 0.0, 1.0][target]
    return np.array([lane_cmd, 0.3], dtype=np.float32)


# ---- track: obs = [speed, offset, heading err, (fwd, right) * K] ----------------------
def track_policy(obs):
    if len(obs) < 5:
        return np.array([0.0, 0.5], dtype=np.float32)
    fwd1, rgt1 = obs[3] * 300.0, obs[4] * 300.0
    ang1 = math.atan2(rgt1, max(fwd1, 1e-3))
    k = (len(obs) - 3) // 2
    ang_far = ang1
    if k >= 3:
        ang_far = math.atan2(obs[3 + 2 * 2 + 1], max(obs[3 + 2 * 2], 1e-3))
    steer = float(np.clip(2.2 * ang1, -1.0, 1.0))
    speed = obs[0]
    target_speed = 0.75 - 0.9 * min(abs(ang_far), 0.8)
    target_speed = float(np.clip(target_speed, 0.2, 0.75))
    throttle = float(np.clip(3.0 * (target_speed - speed), -1.0, 1.0))
    return np.array([steer, throttle], dtype=np.float32)


# ---- platformer: obs = [vx, vy, ground, x, solid(8x12), hazard(8x12), coin(8x12)] ------
VIEW_W, VIEW_H = 12, 8
C0, R0 = -2, -4          # window offsets (columns -2..9, rows -4..3), player at col 2, row 4


def _grid(obs, channel):
    n = VIEW_W * VIEW_H
    return obs[4 + channel * n: 4 + (channel + 1) * n].reshape(VIEW_H, VIEW_W)


def platformer_policy(obs):
    solid, hazard = _grid(obs, 0), _grid(obs, 1)
    pc, pr = -C0, -R0                      # player cell inside the window
    on_ground = obs[2] > 0.5
    vy = obs[1]

    def blocked(dc, rows):                  # solid or dangerous at column pc+dc in these rows
        c = pc + dc
        if c >= VIEW_W:
            return False
        return any(solid[r, c] > 0.5 or hazard[r, c] > 0.5 for r in rows if 0 <= r < VIEW_H)

    obstacle = blocked(1, [pr, pr - 1]) or blocked(2, [pr])
    support_ahead = solid[pr + 1, pc + 1] > 0.5 if pr + 1 < VIEW_H else True
    edge = not support_ahead                # next column has nothing under our feet: jump at the edge
    spike_below = bool(hazard[pr + 1, pc + 1] > 0.5 or hazard[pr + 1, pc + 2] > 0.5) if pr + 1 < VIEW_H else False

    jump = on_ground and (obstacle or edge or spike_below)
    hold = jump or (not on_ground and vy < 0.0)    # hold while rising, release at the top
    return np.array([1.0, 1.0 if hold else -1.0], dtype=np.float32)


POLICIES = {
    "flappy": flappy_policy,
    "traffic": traffic_policy,
    "track": track_policy,
    "platformer": platformer_policy,
}
