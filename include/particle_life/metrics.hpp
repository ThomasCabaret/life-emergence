#pragma once

#include "particle_life/simulation.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>

namespace particle_life {

struct MetricsSample {
    std::uint64_t step = 0;
    std::size_t total = 0;
    std::array<std::size_t, 6> typeCounts{};
    std::size_t patchBonds = 0;
    double meanSpeed = 0.0;
    double maximumSpeed = 0.0;
    double kineticEnergy = 0.0;
};

MetricsSample collectMetrics(const Simulation& simulation);

class MetricsCsvWriter {
public:
    explicit MetricsCsvWriter(const std::filesystem::path& path);

    void append(const Simulation& simulation);
    void append(const MetricsSample& sample);

private:
    std::ofstream output_;
};

} // namespace particle_life
