"""Gymnasium wrapper around the C++ environments in the `rlenv` module.

    from gym_wrapper import ArcadeEnv
    env = ArcadeEnv("track", track_index=3, lookahead=4)
    obs, info = env.reset(seed=0)
    obs, reward, terminated, truncated, info = env.step(env.action_space.sample())

Games: "flappy", "platformer", "traffic", "track".
Keyword arguments go to the C++ side:
    flappy / platformer / traffic : max_steps
    track : any field of rlenv.TrackEnvConfig (track_index, lookahead, hide_speed, ...)
"""
import glob
import os
import sys

import gymnasium as gym
import numpy as np
from gymnasium import spaces


def _import_rlenv():
    try:
        import rlenv
        return rlenv
    except ImportError:
        pass
    here = os.path.dirname(os.path.abspath(__file__))
    candidates = []
    if os.environ.get("RLENV_PATH"):
        candidates.append(os.environ["RLENV_PATH"])
    candidates += sorted(glob.glob(os.path.join(here, "..", "build*")))
    for d in candidates:
        if glob.glob(os.path.join(d, "rlenv*.so")) or glob.glob(os.path.join(d, "rlenv*.pyd")):
            sys.path.insert(0, d)
            import rlenv
            return rlenv
    raise ImportError(
        "rlenv module not found. Build it (cmake -DBUILD_PYTHON=ON ... --target rlenv) "
        "or set RLENV_PATH to the folder containing rlenv*.so")


rlenv = _import_rlenv()

GAMES = ("flappy", "platformer", "traffic", "track")


def make_cpp_env(game, **kwargs):
    if game == "flappy":
        return rlenv.FlappyEnv(**kwargs)
    if game == "platformer":
        return rlenv.PlatformerEnv(**kwargs)
    if game == "traffic":
        return rlenv.TrafficEnv(**kwargs)
    if game == "track":
        cfg = rlenv.TrackEnvConfig()
        for k, v in kwargs.items():
            if not hasattr(cfg, k):
                raise TypeError(f"unknown TrackEnvConfig field: {k}")
            setattr(cfg, k, v)
        return rlenv.TrackEnv(cfg)
    raise ValueError(f"unknown game {game!r}, choose from {GAMES}")


class ArcadeEnv(gym.Env):
    metadata = {"render_modes": []}

    def __init__(self, game="track", **kwargs):
        super().__init__()
        self.game = game
        self._env = make_cpp_env(game, **kwargs)
        self.observation_space = spaces.Box(-1.0, 1.0, shape=(self._env.obs_dim,), dtype=np.float32)
        self.action_space = spaces.Box(-1.0, 1.0, shape=(self._env.action_dim,), dtype=np.float32)

    def reset(self, *, seed=None, options=None):
        super().reset(seed=seed)
        s = int(self.np_random.integers(0, 2**31 - 1))
        obs = self._env.reset(s)
        return obs, {}

    def step(self, action):
        action = np.clip(np.asarray(action, dtype=np.float32).reshape(-1), -1.0, 1.0)
        obs, reward, terminated, truncated, info = self._env.step(action)
        return obs, float(reward), bool(terminated), bool(truncated), info


if __name__ == "__main__":
    for g in GAMES:
        e = ArcadeEnv(g)
        o, _ = e.reset(seed=0)
        print(g, "obs", e.observation_space.shape, "action", e.action_space.shape, "first obs", o[:4])
