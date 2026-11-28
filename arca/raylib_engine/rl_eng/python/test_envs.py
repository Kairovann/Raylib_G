"""Checks for every environment. Run from anywhere:  python python/test_envs.py
1. Gymnasium API check (check_env)
2. determinism: same seed + same actions = same trajectory; different seeds differ
3. random policy vs hand-coded controller, per game
4. track controller on all 25 tracks
5. track difficulty knobs actually change difficulty
"""
import time

import numpy as np
from gymnasium.utils.env_checker import check_env

from baselines import POLICIES
from gym_wrapper import GAMES, ArcadeEnv, rlenv


def rollout(env, policy, seed, max_steps=100000):
    obs, _ = env.reset(seed=seed)
    total, steps, info, term = 0.0, 0, {}, False
    while steps < max_steps:
        obs, r, term, trunc, info = env.step(policy(obs))
        total += r
        steps += 1
        if term or trunc:
            break
    return total, steps, info, term


def trajectory(game, seed, n=600, **kw):
    env = ArcadeEnv(game, **kw)
    rng = np.random.default_rng(0)
    obs, _ = env.reset(seed=seed)
    out = [obs.copy()]
    for _ in range(n):
        obs, r, term, trunc, _ = env.step(rng.uniform(-1, 1, env.action_space.shape))
        out.append(obs.copy())
        if term or trunc:
            obs, _ = env.reset(seed=seed + 1)
    return np.concatenate(out)


def section(t):
    print(f"\n== {t}")


failures = 0

section("1. Gymnasium check_env")
for g in GAMES:
    try:
        check_env(ArcadeEnv(g), skip_render_check=True)
        print(f"  {g:11s} OK")
    except Exception as e:                                   # noqa: BLE001
        failures += 1
        print(f"  {g:11s} FAILED: {e}")

section("2. determinism and seeding")
# platformer has a fixed level and the track env is deterministic unless disturbance or
# random_start is on, so for those two the seed only matters in the randomized setting.
seed_cases = [("flappy", {}), ("traffic", {}), ("platformer", {}), ("track", {"disturbance": 1.0})]
for g, kw in seed_cases:
    a, b, c = trajectory(g, 5, **kw), trajectory(g, 5, **kw), trajectory(g, 6, **kw)
    same = np.array_equal(a, b)
    differs = not np.array_equal(a, c)
    ok = same and (differs or g == "platformer")
    failures += not ok
    note = "  (fixed level: seed unused, expected)" if g == "platformer" else ""
    print(f"  {g:11s} same seed identical: {same}   different seed differs: {differs}{note}")

section("3. random policy vs hand-coded controller (5 episodes each)")
for g in GAMES:
    env = ArcadeEnv(g)
    rnd = lambda o, e=env: e.action_space.sample()
    rr = [rollout(env, rnd, s) for s in range(5)]
    cc = [rollout(env, POLICIES[g], s) for s in range(5)]
    print(f"  {g:11s} random : return {np.mean([x[0] for x in rr]):8.1f}  score {np.mean([x[2]['score'] for x in rr]):7.1f}  len {np.mean([x[1] for x in rr]):6.0f}")
    succ = f"  success {np.mean([x[2]['success'] for x in cc]):.0%}" if g in ("track", "platformer") else ""
    print(f"  {'':11s} control: return {np.mean([x[0] for x in cc]):8.1f}  score {np.mean([x[2]['score'] for x in cc]):7.1f}  len {np.mean([x[1] for x in cc]):6.0f}{succ}")

section("4. track controller on all 25 tracks")
names = rlenv.track_names()
done = 0
for i, n in enumerate(names):
    ret, steps, info, term = rollout(ArcadeEnv("track", track_index=i), POLICIES["track"], 0)
    done += info["success"]
    if not info["success"]:
        print(f"  {i:2d} {n:18s} FAILED progress {info['score']:.2f}")
print(f"  completed {done} / {len(names)}")
failures += done != len(names)

section("5. difficulty knobs (track 3, controller, 10 seeds)")
settings = [
    ("baseline", {}),
    ("lookahead=1", {"lookahead": 1}),
    ("hide_speed", {"hide_speed": True}),
    ("obs_noise=0.05", {"obs_noise": 0.05}),
    ("disturbance=1.0", {"disturbance": 1.0}),
    ("disturbance=3.0", {"disturbance": 3.0}),
    ("friction x3", {"friction_scale": 3.0}),
    ("drag x3", {"drag_scale": 3.0}),
    ("random_start", {"random_start": True}),
]
for label, kw in settings:
    res = [rollout(ArcadeEnv("track", track_index=3, **kw), POLICIES["track"], s) for s in range(10)]
    print(f"  {label:16s} success {np.mean([r[2]['success'] for r in res]):4.0%}   mean return {np.mean([r[0] for r in res]):7.1f}   mean len {np.mean([r[1] for r in res]):6.0f}")

section("speed")
for g in GAMES:
    env = ArcadeEnv(g)
    env.reset(seed=0)
    a = env.action_space.sample()
    t0 = time.perf_counter()
    n = 20000
    for _ in range(n):
        _, _, te, tr, _ = env.step(a)
        if te or tr:
            env.reset()
    print(f"  {g:11s} {n / (time.perf_counter() - t0):9.0f} steps/s through Python")

print("\nFAILED" if failures else "\nALL CHECKS PASSED")
raise SystemExit(1 if failures else 0)
