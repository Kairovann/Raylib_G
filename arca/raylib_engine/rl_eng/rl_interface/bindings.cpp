// pybind11 module "rlenv": exposes the four headless environments to Python.
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "FlappyEnv.h"
#include "PlatformerEnv.h"
#include "TrackEnv.h"
#include "TrafficEnv.h"

namespace py = pybind11;

using FloatArray = py::array_t<float, py::array::c_style | py::array::forcecast>;

static py::array_t<float> ToArray(const std::vector<float>& v) {
    py::array_t<float> a((py::ssize_t)v.size());
    std::copy(v.begin(), v.end(), a.mutable_data());
    return a;
}

PYBIND11_MODULE(rlenv, m) {
    m.doc() = "Headless RL environments: flappy, platformer, traffic, track";

    py::class_<Env>(m, "Env")
        .def_property_readonly("name", &Env::Name)
        .def_property_readonly("obs_dim", &Env::ObsDim)
        .def_property_readonly("action_dim", &Env::ActionDim)
        .def("reset", [](Env& e, unsigned seed) { return ToArray(e.Reset(seed)); }, py::arg("seed") = 0)
        .def("step", [](Env& e, FloatArray action) {
            std::vector<float> a(action.data(), action.data() + action.size());
            StepResult r = e.Step(a);
            py::dict info;
            info["score"] = r.score;
            info["success"] = r.success;
            return py::make_tuple(ToArray(r.obs), r.reward, r.terminated, r.truncated, info);
        }, py::arg("action"));

    py::class_<FlappyEnv, Env>(m, "FlappyEnv")
        .def(py::init<int>(), py::arg("max_steps") = 5000);

    py::class_<PlatformerEnv, Env>(m, "PlatformerEnv")
        .def(py::init<int>(), py::arg("max_steps") = 3000);

    py::class_<TrafficEnv, Env>(m, "TrafficEnv")
        .def(py::init<int>(), py::arg("max_steps") = 5000);

    py::class_<TrackEnvConfig>(m, "TrackEnvConfig")
        .def(py::init<>())
        .def_readwrite("track_index", &TrackEnvConfig::trackIndex)
        .def_readwrite("max_steps", &TrackEnvConfig::maxSteps)
        .def_readwrite("lookahead", &TrackEnvConfig::lookahead)
        .def_readwrite("lookahead_step", &TrackEnvConfig::lookaheadStep)
        .def_readwrite("hide_speed", &TrackEnvConfig::hideSpeed)
        .def_readwrite("obs_noise", &TrackEnvConfig::obsNoise)
        .def_readwrite("friction_scale", &TrackEnvConfig::frictionScale)
        .def_readwrite("drag_scale", &TrackEnvConfig::dragScale)
        .def_readwrite("disturbance", &TrackEnvConfig::disturbance)
        .def_readwrite("random_start", &TrackEnvConfig::randomStart)
        .def_readwrite("off_track_limit", &TrackEnvConfig::offTrackLimit)
        .def_readwrite("progress_weight", &TrackEnvConfig::progressWeight)
        .def_readwrite("penalty_weight", &TrackEnvConfig::penaltyWeight)
        .def_readwrite("crash_penalty", &TrackEnvConfig::crashPenalty)
        .def_readwrite("lap_bonus", &TrackEnvConfig::lapBonus);

    py::class_<TrackEnv, Env>(m, "TrackEnv")
        .def(py::init<TrackEnvConfig>(), py::arg("config") = TrackEnvConfig())
        .def_property_readonly("total_length", &TrackEnv::TotalLength);

    m.def("track_names", []() {
        std::vector<std::string> names;
        for (int i = 0; i < TrackEnv::TrackCount(); i++) names.push_back(TrackEnv::TrackName(i));
        return names;
    });
}
