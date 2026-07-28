#pragma once

#include "particle_life/particle.hpp"
#include "particle_life/spatial_grid.hpp"

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace particle_life {

enum class NeighborSearchMode : std::uint8_t {
    BruteForce = 0,
    SpatialGrid = 1
};

enum class BoundaryMode : std::uint8_t {
    LegacyContainment = 0,
    Destroy = 1,
    Reflect = 2,
    Wrap = 3
};

struct PatchParticleConfig {
    // Geometry and reversible association.
    float bondLength = 5.0f;
    float captureRadius = 3.0f;
    float captureAngle = 1.2f;
    float preferredTurnAngle = 0.40f;

    // Mechanical stability of an existing bond.
    float bondStiffness = 3.0f;
    float bendingStiffness = 0.7f;
    float bondDamping = 0.25f;
    float breakDistance = 4.0f;
    float breakAngle = 1.8f;

    // Non-bonded P-P contact. This is what keeps two already saturated
    // membranes from simply occupying the same space.
    float coreRepulsionRadius = 4.0f;
    float coreRepulsionStrength = 10.0f;

    // Deliberately simple laboratory "temperature" control. It injects random
    // force/torque into P particles and can also break bonds stochastically.
    float temperature = 0.30f;
    float thermalBreakRate = 0.20f;
};

struct SimulationConfig {
    int worldWidth = 480;
    int worldHeight = 270;
    float dotSize = 2.0f;

    bool centerize = false;
    BoundaryMode boundaryMode = BoundaryMode::LegacyContainment;

    float interactionRadius = 13.0f;
    float brownianSpeed = 0.2f;
    float dt = 0.1f;
    float voidViscosity = 0.998f;
    float voidTorqueViscosity = 0.977f;
    float containingForce = 1.0f;
    float divisionAngle = 0.377f;
    float surfactantForceStrength = 3.21f;
    float surfactantTorqueStrength = 0.51f;
    float surfactantForceExponent = 3.18f;
    float surfactantForceViscosity = 1.058f;
    float surfactantTorqueViscosity = 1.461f;
    float oppositionThreshold = 1.426f;
    float centerForce = 0.0001f;

    PatchParticleConfig patch;
    NeighborSearchMode neighborSearchMode = NeighborSearchMode::SpatialGrid;
};

struct SimulationSnapshot {
    SimulationConfig config;
    std::uint32_t seed = 0;
    std::uint64_t step = 0;
    ParticleId nextParticleId = 1;
    std::string randomEngineState;
    std::vector<Particle> particles;
};

class Simulation {
public:
    explicit Simulation(SimulationConfig config = {}, std::uint32_t seed = 5489u);

    SimulationConfig& config() noexcept;
    const SimulationConfig& config() const noexcept;

    std::uint32_t seed() const noexcept;
    std::uint64_t stepIndex() const noexcept;

    const std::vector<Particle>& particles() const noexcept;
    std::vector<Particle>& particles() noexcept;

    void clearParticles() noexcept;
    void reset(std::uint32_t seed);

    // This intentionally preserves the original spawn semantics: the origin is
    // an offset applied to a position sampled over the full world rectangle.
    std::size_t spawn(ParticleType type, Vec2 origin = {});
    void spawnMany(ParticleType type, std::size_t count, Vec2 origin = {});

    std::size_t patchBondCount() const noexcept;
    void breakAllPatchBonds() noexcept;

    void step();
    void runSteps(std::uint64_t count);

    SimulationSnapshot snapshot() const;
    void restore(const SimulationSnapshot& snapshot);

private:
    void calculateSurfactantForceAndTorque(
        Particle& particle,
        Particle& other,
        const Vec2& displacement,
        float distance,
        Vec2& outputForce,
        float& outputTorque);

    Vec2 displacementBetween(const Vec2& from, const Vec2& to) const noexcept;
    void collectCandidates(
        std::size_t particleIndex,
        float searchRadius,
        std::vector<std::size_t>& output) const;
    void compactActiveParticles(const std::vector<std::uint8_t>& active);
    void repairPatchBondConsistency();
    void updatePatchBonds();
    void applyPatchBondForces();
    void applyPatchCoreRepulsion();
    void applyPostIntegrationBoundary(Particle& particle) const noexcept;

    SimulationConfig config_;
    std::uint32_t seed_ = 0;
    std::mt19937 randomEngine_;
    std::uint64_t step_ = 0;
    ParticleId nextParticleId_ = 1;
    std::vector<Particle> particles_;
    SpatialGrid spatialGrid_;
};

} // namespace particle_life
