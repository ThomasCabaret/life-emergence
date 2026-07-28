#include "particle_life/simulation.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

bool sameFloat(float lhs, float rhs) {
    return lhs == rhs || (std::isnan(lhs) && std::isnan(rhs));
}

void requireSameParticle(
    const particle_life::Particle& bruteForce,
    const particle_life::Particle& spatial,
    std::size_t index,
    std::uint64_t step) {
    const bool same =
        sameFloat(bruteForce.position.x, spatial.position.x) &&
        sameFloat(bruteForce.position.y, spatial.position.y) &&
        sameFloat(bruteForce.velocity.x, spatial.velocity.x) &&
        sameFloat(bruteForce.velocity.y, spatial.velocity.y) &&
        sameFloat(bruteForce.orientation, spatial.orientation) &&
        sameFloat(bruteForce.angularVelocity, spatial.angularVelocity) &&
        sameFloat(bruteForce.force.x, spatial.force.x) &&
        sameFloat(bruteForce.force.y, spatial.force.y) &&
        sameFloat(bruteForce.torque, spatial.torque) &&
        bruteForce.type == spatial.type &&
        bruteForce.spawnStep == spatial.spawnStep;

    if (!same) {
        throw std::runtime_error(
            "Spatial-grid regression at step " + std::to_string(step) +
            ", particle " + std::to_string(index));
    }
}

} // namespace

int main() {
    try {
        constexpr std::uint32_t seed = 0x5a17c9e3U;
        particle_life::SimulationConfig baseConfig;
        baseConfig.destroyAtBoundary = false;

        particle_life::Simulation initializer(baseConfig, seed);
        initializer.spawnMany(particle_life::ParticleType::F, 160);
        initializer.spawnMany(particle_life::ParticleType::A, 20);
        initializer.spawnMany(particle_life::ParticleType::B, 20);
        initializer.spawnMany(particle_life::ParticleType::S, 80);
        initializer.spawnMany(particle_life::ParticleType::L, 10);

        // Explicitly exercise positive, negative and exact cell-boundary coordinates.
        initializer.particles().push_back({{13.0f, 0.0f}, {}, 0.0f, 0.0f, {}, 0.0f, particle_life::ParticleType::S, 0});
        initializer.particles().push_back({{-13.0f, 0.0f}, {}, 0.1f, 0.0f, {}, 0.0f, particle_life::ParticleType::S, 0});
        initializer.particles().push_back({{0.0f, 13.0f}, {}, 0.2f, 0.0f, {}, 0.0f, particle_life::ParticleType::A, 0});
        initializer.particles().push_back({{0.0f, -13.0f}, {}, 0.3f, 0.0f, {}, 0.0f, particle_life::ParticleType::F, 0});

        particle_life::SimulationSnapshot bruteSnapshot = initializer.snapshot();
        particle_life::SimulationSnapshot spatialSnapshot = bruteSnapshot;
        bruteSnapshot.config.neighborSearchMode = particle_life::NeighborSearchMode::BruteForce;
        spatialSnapshot.config.neighborSearchMode = particle_life::NeighborSearchMode::SpatialGrid;

        particle_life::Simulation bruteForce;
        particle_life::Simulation spatial;
        bruteForce.restore(bruteSnapshot);
        spatial.restore(spatialSnapshot);

        constexpr std::uint64_t steps = 2000;
        for (std::uint64_t step = 1; step <= steps; ++step) {
            bruteForce.step();
            spatial.step();

            if (bruteForce.particles().size() != spatial.particles().size()) {
                throw std::runtime_error("Particle count diverged at step " + std::to_string(step));
            }
            for (std::size_t index = 0; index < bruteForce.particles().size(); ++index) {
                requireSameParticle(
                    bruteForce.particles()[index],
                    spatial.particles()[index],
                    index,
                    step);
            }
            if (bruteForce.snapshot().randomEngineState != spatial.snapshot().randomEngineState) {
                throw std::runtime_error("Random engine state diverged at step " + std::to_string(step));
            }
        }

        std::cout << "Spatial grid matches brute force for " << steps << " steps.\n";
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << "Regression failure: " << exception.what() << '\n';
        return 1;
    }
}
