#pragma once

#include "particle_life/simulation.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace particle_life {

struct SpawnEvent {
    std::uint64_t step = 0;
    ParticleType type = ParticleType::F;
    std::size_t count = 1;
    Vec2 origin;
};

struct PeriodicSource {
    std::uint64_t firstStep = 0;
    std::uint64_t lastStep = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t period = 1;
    ParticleType type = ParticleType::F;
    std::size_t count = 1;
    Vec2 origin;
};

class ExperimentPlan {
public:
    void addSpawn(SpawnEvent event);
    void addPeriodicSource(PeriodicSource source);

    // Stateless with respect to time: a run resumed from a checkpoint can use
    // the same plan without storing an additional experiment cursor.
    void applyBeforeStep(Simulation& simulation) const;

private:
    std::vector<SpawnEvent> spawnEvents_;
    std::vector<PeriodicSource> periodicSources_;
};

} // namespace particle_life
