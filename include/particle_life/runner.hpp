#pragma once

#include "particle_life/experiment.hpp"

#include <cstdint>
#include <filesystem>

namespace particle_life {

struct RunOptions {
    std::uint64_t steps = 0;

    // Zero means run without pacing. A positive value paces simulation steps
    // against wall-clock time, independently from rendering.
    double realtimeStepsPerSecond = 0.0;

    std::filesystem::path metricsPath;
    std::uint64_t metricsEverySteps = 1;

    std::filesystem::path checkpointPath;
    std::uint64_t checkpointEverySteps = 0;
    bool saveFinalCheckpoint = false;
};

class SimulationRunner {
public:
    static void run(
        Simulation& simulation,
        const ExperimentPlan& experiment,
        const RunOptions& options);
};

} // namespace particle_life
