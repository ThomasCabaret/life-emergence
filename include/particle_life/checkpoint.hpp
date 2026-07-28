#pragma once

#include "particle_life/simulation.hpp"

#include <filesystem>

namespace particle_life {

class CheckpointIO {
public:
    static void save(const std::filesystem::path& path, const Simulation& simulation);
    static SimulationSnapshot load(const std::filesystem::path& path);
};

} // namespace particle_life
