#pragma once

#include "particle_life/math.hpp"

#include <cstdint>
#include <limits>
#include <random>
#include <string>
#include <vector>

namespace particle_life::template_copy {

using ParticleId = std::uint32_t;
constexpr ParticleId kInvalidParticleId = std::numeric_limits<ParticleId>::max();

enum class Symbol : std::uint8_t {
    Zero = 0,
    One = 1
};

enum class BoundaryMode : std::uint8_t {
    Reflect,
    Wrap
};

enum class CyclePhase : std::uint8_t {
    Capture,
    Release
};

enum class PairRole : std::uint8_t {
    None,
    Template,
    Copy
};

struct Config {
    // Tuned for the six-bit replication demonstration. The smaller world and
    // longer phases make complete capture, ligation, and release easy to see.
    float worldWidth = 100.0f;
    float worldHeight = 60.0f;
    BoundaryMode boundaryMode = BoundaryMode::Wrap;

    float dt = 0.02f;
    float linearDamping = 0.992f;
    float angularDamping = 0.985f;
    float maxSpeed = 35.0f;
    float maxAngularSpeed = 18.0f;

    float particleRadius = 2.2f;
    float repulsionRadius = 5.0f;
    float repulsionStrength = 45.0f;

    float backboneRestLength = 7.0f;
    float backboneStrength = 42.0f;
    float backboneDamping = 2.5f;
    float backboneAlignmentStrength = 10.0f;
    float backboneBreakDistance = 18.0f;

    float pairDistance = 8.0f;
    float pairCaptureRadius = 11.0f;
    float pairCaptureRate = 30.0f;
    float pairStrength = 38.0f;
    float pairDamping = 2.0f;
    float pairAlignmentStrength = 20.0f;
    float pairBreakDistance = 22.0f;

    float ligationDistance = 9.5f;
    float ligationAngleTolerance = 1.2f;
    float ligationRate = 45.0f;

    bool automaticCycle = true;
    float captureDuration = 12.0f;
    float releaseDuration = 4.0f;
    float captureNoise = 0.55f;
    float releaseNoise = 3.5f;
    float releasePairBreakRate = 30.0f;
    float releaseRepulsionStrength = 25.0f;
};

struct Particle {
    ParticleId id = kInvalidParticleId;
    Symbol symbol = Symbol::Zero;
    Vec2 position;
    Vec2 velocity;
    Vec2 force;
    float orientation = 0.0f;
    float angularVelocity = 0.0f;
    float torque = 0.0f;

    ParticleId left = kInvalidParticleId;
    ParticleId right = kInvalidParticleId;
    ParticleId pair = kInvalidParticleId;
    PairRole pairRole = PairRole::None;
};

struct SequenceCensusEntry {
    std::string sequence;
    std::size_t totalCount = 0;
    std::size_t detachedCount = 0;
};

struct Statistics {
    std::size_t particleCount = 0;
    std::size_t freeMonomerCount = 0;
    std::size_t backboneBondCount = 0;
    std::size_t pairBondCount = 0;
    std::size_t chainCount = 0;
    std::size_t fullLengthChainCount = 0;
    std::size_t exactSequenceCount = 0;
    std::size_t detachedExactSequenceCount = 0;
    std::size_t exactCopyCount = 0;
    std::size_t detachedExactCopyCount = 0;
    std::size_t longestChainLength = 0;
    std::vector<std::size_t> chainLengthHistogram;
};

class Model {
public:
    explicit Model(std::uint32_t seed = 5489u);

    Config& config() noexcept { return config_; }
    const Config& config() const noexcept { return config_; }

    const std::vector<Particle>& particles() const noexcept { return particles_; }
    std::vector<Particle>& particles() noexcept { return particles_; }

    std::uint64_t stepCount() const noexcept { return stepCount_; }
    double simulationTime() const noexcept { return simulationTime_; }
    CyclePhase phase() const noexcept { return phase_; }
    float phaseTimeRemaining() const noexcept;
    const std::string& targetSequence() const noexcept { return targetSequence_; }

    void setSeed(std::uint32_t seed);
    void reset(const std::string& sequence, int freeZeroCount, int freeOneCount);
    void clear();
    void spawnTemplate(const std::string& sequence, Vec2 center = {});
    void spawnFreeMonomers(Symbol symbol, int count);
    void spawnFreeMonomer(Symbol symbol, Vec2 position);

    void setAutomaticCycle(bool enabled) noexcept;
    void forcePhase(CyclePhase phase) noexcept;
    void step();

    Statistics statistics() const;
    std::vector<std::string> chainSequences() const;
    std::vector<SequenceCensusEntry> sequenceCensus() const;

private:
    struct ChainDescription {
        std::string sequence;
        bool detached = false;
    };

    bool isValidId(ParticleId id) const noexcept;
    int backboneDegree(const Particle& particle) const noexcept;
    Vec2 displacement(const Vec2& from, const Vec2& to) const noexcept;
    Vec2 wrappedPosition(Vec2 position) const noexcept;
    float randomUnit();
    float eventProbability(float ratePerSecond) const noexcept;

    ParticleId addParticle(Symbol symbol, Vec2 position, float orientation);
    void createBackboneBond(ParticleId left, ParticleId right);
    void breakBackboneBond(ParticleId left, ParticleId right);
    void createPairBond(ParticleId templateId, ParticleId copyId);
    void breakPairBond(ParticleId first, ParticleId second);

    void updateCycle();
    void resetForces();
    void applyNonBondedRepulsion();
    void applyBackboneForces();
    void applyPairForcesAndRelease();
    void formPairBonds();
    void formTemplatedBackboneBonds();
    void applyNoise();
    void integrate();
    void enforceBoundaries(Particle& particle);

    std::vector<ParticleId> chainComponent(ParticleId start, std::vector<bool>& visited) const;
    std::string sequenceForChain(const std::vector<ParticleId>& chain) const;
    std::vector<ChainDescription> describeChains() const;

    Config config_;
    std::vector<Particle> particles_;
    std::mt19937 random_;
    std::normal_distribution<float> normalDistribution_{0.0f, 1.0f};
    std::uniform_real_distribution<float> unitDistribution_{0.0f, 1.0f};
    std::uint64_t stepCount_ = 0;
    double simulationTime_ = 0.0;
    CyclePhase phase_ = CyclePhase::Capture;
    float phaseElapsed_ = 0.0f;
    std::string targetSequence_ = "011010";
};

bool isValidSequence(const std::string& sequence) noexcept;
const char* phaseName(CyclePhase phase) noexcept;

} // namespace particle_life::template_copy
