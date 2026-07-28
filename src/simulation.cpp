#include "particle_life/simulation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace particle_life {

Simulation::Simulation(SimulationConfig config, std::uint32_t seed)
    : config_(config),
      seed_(seed),
      randomEngine_(seed),
      spatialGrid_(std::max(config.interactionRadius, std::numeric_limits<float>::epsilon())) {}

SimulationConfig& Simulation::config() noexcept {
    return config_;
}

const SimulationConfig& Simulation::config() const noexcept {
    return config_;
}

std::uint32_t Simulation::seed() const noexcept {
    return seed_;
}

std::uint64_t Simulation::stepIndex() const noexcept {
    return step_;
}

const std::vector<Particle>& Simulation::particles() const noexcept {
    return particles_;
}

std::vector<Particle>& Simulation::particles() noexcept {
    return particles_;
}

void Simulation::clearParticles() noexcept {
    particles_.clear();
}

void Simulation::reset(std::uint32_t seed) {
    seed_ = seed;
    randomEngine_.seed(seed_);
    step_ = 0;
    particles_.clear();
}

std::size_t Simulation::spawn(ParticleType type, Vec2 origin) {
    std::uniform_real_distribution<double> positionX(
        -static_cast<double>(config_.worldWidth) / 2.0,
        static_cast<double>(config_.worldWidth) / 2.0);
    std::uniform_real_distribution<double> positionY(
        -static_cast<double>(config_.worldHeight) / 2.0,
        static_cast<double>(config_.worldHeight) / 2.0);
    std::uniform_real_distribution<double> velocity(-0.5, 0.5);
    std::uniform_real_distribution<double> orientation(0.0, 2.0 * kPi);

    Particle particle;
    particle.position = {
        static_cast<float>(positionX(randomEngine_)),
        static_cast<float>(positionY(randomEngine_))
    };
    particle.position += origin;
    particle.velocity = {
        static_cast<float>(velocity(randomEngine_)),
        static_cast<float>(velocity(randomEngine_))
    };
    particle.orientation = static_cast<float>(orientation(randomEngine_));
    particle.angularVelocity = 0.0f;
    particle.force = {};
    particle.torque = 0.0f;
    particle.type = type;
    particle.spawnStep = step_;

    particles_.push_back(particle);
    return particles_.size() - 1U;
}

void Simulation::spawnMany(ParticleType type, std::size_t count, Vec2 origin) {
    particles_.reserve(particles_.size() + count);
    for (std::size_t index = 0; index < count; ++index) {
        spawn(type, origin);
    }
}

void Simulation::calculateSurfactantForceAndTorque(
    Particle& particle,
    Particle& other,
    const Vec2& displacement,
    float distance,
    Vec2& outputForce,
    float& outputTorque) {
    const float orientation1 = particle.orientation;
    const float orientation2 = other.orientation;

    float theta = orientation2 - orientation1;
    while (theta > static_cast<float>(kPi)) {
        theta -= static_cast<float>(2.0 * kPi);
    }
    while (theta < -static_cast<float>(kPi)) {
        theta += static_cast<float>(2.0 * kPi);
    }

    float phi = angleFromVector(displacement) - orientation1;
    float antiPhi = angleFromVector(-displacement) - orientation2;
    while (phi > static_cast<float>(kPi)) {
        phi -= static_cast<float>(2.0 * kPi);
    }
    while (phi < -static_cast<float>(kPi)) {
        phi += static_cast<float>(2.0 * kPi);
    }
    while (antiPhi > static_cast<float>(kPi)) {
        antiPhi -= static_cast<float>(2.0 * kPi);
    }
    while (antiPhi < -static_cast<float>(kPi)) {
        antiPhi += static_cast<float>(2.0 * kPi);
    }

    const float opposition = std::max(std::abs(phi), std::abs(antiPhi));

    float anisotropyFactor = 1.0f;
    constexpr float oppositionTransitionHalfWidth = 0.1f;
    if (opposition < config_.oppositionThreshold - oppositionTransitionHalfWidth) {
        anisotropyFactor = -1.0f;
    } else if (opposition < config_.oppositionThreshold + oppositionTransitionHalfWidth) {
        anisotropyFactor =
            ((opposition - (config_.oppositionThreshold - oppositionTransitionHalfWidth)) /
             (2.0f * oppositionTransitionHalfWidth)) *
                2.0f -
            1.0f;
    }

    const float rotatorFactor = std::sin(2.0f * phi - theta + static_cast<float>(kPi));
    const float distanceFactor = 1.0f / std::pow(distance, config_.surfactantForceExponent);

    outputForce =
        rotateVector(displacement, rotatorFactor) *
        (10.0f * rotatorFactor * rotatorFactor + 1.0f) *
        config_.surfactantForceStrength * anisotropyFactor * distanceFactor;

    const float middle = static_cast<float>(middleAngle(orientation1, orientation2));
    const bool isLeft =
        dot(displacement, rotateVector(unitVectorFromAngle(middle), -static_cast<float>(kPi) / 2.0f)) > 0.0f;

    float leftTargetOffset = (-theta - config_.divisionAngle) / 2.0f;
    float rightTargetOffset = (-theta + config_.divisionAngle) / 2.0f;
    while (leftTargetOffset > static_cast<float>(kPi)) {
        leftTargetOffset -= static_cast<float>(2.0 * kPi);
    }
    while (leftTargetOffset < -static_cast<float>(kPi)) {
        leftTargetOffset += static_cast<float>(2.0 * kPi);
    }
    while (rightTargetOffset > static_cast<float>(kPi)) {
        rightTargetOffset -= static_cast<float>(2.0 * kPi);
    }
    while (rightTargetOffset < -static_cast<float>(kPi)) {
        rightTargetOffset += static_cast<float>(2.0 * kPi);
    }

    const float directionFactor =
        ((isLeft && leftTargetOffset < 0.0f) || (!isLeft && rightTargetOffset < 0.0f)) ? 1.0f : -1.0f;
    outputTorque = directionFactor * config_.surfactantTorqueStrength;
    outputTorque /= distance;

    outputForce +=
        ((particle.velocity + other.velocity) / 2.0f - particle.velocity) *
        config_.surfactantForceViscosity;
    outputTorque +=
        ((particle.angularVelocity + other.angularVelocity) / 2.0f - particle.angularVelocity) *
        config_.surfactantTorqueViscosity;
}

void Simulation::collectCandidates(
    std::size_t particleIndex,
    std::vector<std::size_t>& output) const {
    if (config_.neighborSearchMode == NeighborSearchMode::BruteForce) {
        output.resize(particles_.size());
        std::iota(output.begin(), output.end(), std::size_t{0});
        return;
    }
    spatialGrid_.queryCandidateIndices(particles_[particleIndex].position, output);
}

void Simulation::compactActiveParticles(const std::vector<std::uint8_t>& active) {
    std::size_t outputIndex = 0;
    for (std::size_t inputIndex = 0; inputIndex < particles_.size(); ++inputIndex) {
        if (active[inputIndex] == 0U) {
            continue;
        }
        if (outputIndex != inputIndex) {
            particles_[outputIndex] = std::move(particles_[inputIndex]);
        }
        ++outputIndex;
    }
    particles_.resize(outputIndex);
}

void Simulation::step() {
    ++step_;

    const float gridCellSize = std::max(
        config_.interactionRadius,
        std::numeric_limits<float>::epsilon());
    spatialGrid_.setCellSize(gridCellSize);
    spatialGrid_.rebuild(particles_);

    std::vector<std::uint8_t> active(particles_.size(), 1U);
    std::vector<std::size_t> candidates;

    for (std::size_t particleIndex = 0; particleIndex < particles_.size(); ++particleIndex) {
        if (active[particleIndex] == 0U) {
            continue;
        }

        Particle& particle = particles_[particleIndex];
        particle.force = {};
        particle.torque = 0.0f;

        collectCandidates(particleIndex, candidates);
        for (const std::size_t otherIndex : candidates) {
            if (otherIndex == particleIndex || active[otherIndex] == 0U) {
                continue;
            }

            Particle& other = particles_[otherIndex];
            const Vec2 displacement = other.position - particle.position;
            const float distance = norm(displacement);
            if (distance == 0.0f) {
                continue;
            }

            Vec2 force;
            float torque = 0.0f;

            if (particle.type == ParticleType::S && other.type == ParticleType::S) {
                if (distance < config_.interactionRadius) {
                    calculateSurfactantForceAndTorque(
                        particle,
                        other,
                        displacement,
                        distance,
                        force,
                        torque);
                    particle.force += force;
                    particle.torque += torque;

                    if (distance < 4.0f * config_.dotSize) {
                        const float factor = std::pow(2.0f * config_.dotSize / distance, 9.0f);
                        particle.force += -displacement * factor;
                    }
                }
            } else if (
                (particle.type == ParticleType::S &&
                 (other.type == ParticleType::A || other.type == ParticleType::B ||
                  other.type == ParticleType::L)) ||
                (other.type == ParticleType::S &&
                 (particle.type == ParticleType::A || particle.type == ParticleType::B ||
                  particle.type == ParticleType::L))) {
                if (distance < config_.interactionRadius) {
                    const float factor = std::pow(2.0f * config_.dotSize / distance, 6.0f);
                    particle.force +=
                        -displacement * factor *
                        (particle.type != ParticleType::S ? 10.0f : 0.001f);
                    particle.force += force;
                }
            } else if (
                (particle.type == ParticleType::A && other.type == ParticleType::F) ||
                (other.type == ParticleType::A && particle.type == ParticleType::F)) {
                if (distance < config_.interactionRadius / 2.0f) {
                    if (particle.type == ParticleType::F) {
                        particle.type = ParticleType::B;
                        particle.spawnStep = step_;
                    }
                    if (other.type == ParticleType::F) {
                        other.type = ParticleType::B;
                        other.spawnStep = step_;
                    }
                }
            } else if (
                (particle.type == ParticleType::B && other.type == ParticleType::F) ||
                (other.type == ParticleType::B && particle.type == ParticleType::F)) {
                if (distance < config_.interactionRadius / 2.0f) {
                    particle.type = ParticleType::A;
                    other.type = ParticleType::S;
                    particle.spawnStep = step_;
                    other.spawnStep = step_;
                }
            } else if (
                (particle.type == ParticleType::L && other.type == ParticleType::A) ||
                (other.type == ParticleType::A && particle.type == ParticleType::L)) {
                // Kept deliberately identical to the prototype, including its
                // first-arrived/first-served orientation dependence.
                if (distance < config_.interactionRadius / 2.0f) {
                    particle.type = ParticleType::F;
                    other.type = ParticleType::L;
                    particle.spawnStep = step_;
                    other.spawnStep = step_;
                }
            }
        }

        if (config_.destroyAtBoundary) {
            if (
                particle.position.x > static_cast<float>(config_.worldWidth) / 2.0f ||
                particle.position.x < -static_cast<float>(config_.worldWidth) / 2.0f ||
                particle.position.y > static_cast<float>(config_.worldHeight) / 2.0f ||
                particle.position.y < -static_cast<float>(config_.worldHeight) / 2.0f) {
                active[particleIndex] = 0U;
                continue;
            }
        } else {
            if (particle.position.x > static_cast<float>(config_.worldWidth) / 2.0f) {
                particle.force += {-config_.containingForce, 0.0f};
            }
            if (particle.position.x < -static_cast<float>(config_.worldWidth) / 2.0f) {
                particle.force += {config_.containingForce, 0.0f};
            }
            if (particle.position.y > static_cast<float>(config_.worldHeight) / 2.0f) {
                particle.force += {0.0f, -config_.containingForce};
            }
            if (particle.position.y < -static_cast<float>(config_.worldHeight) / 2.0f) {
                particle.force += {0.0f, config_.containingForce};
            }
        }

        if (particle.type == ParticleType::S) {
            if (norm(particle.velocity) <= config_.brownianSpeed) {
                particle.force += 0.01f * particle.velocity / config_.dt;
            }
        } else {
            if (norm(particle.velocity) <= 1.0f) {
                particle.force += 0.01f * particle.velocity / config_.dt;
            }
            std::uniform_real_distribution<double> brownian(-0.01, 0.01);
            particle.force += {
                static_cast<float>(brownian(randomEngine_)),
                static_cast<float>(brownian(randomEngine_))
            };
        }
    }

    compactActiveParticles(active);

    for (Particle& particle : particles_) {
        const Vec2 acceleration = particle.force;
        const float angularAcceleration = particle.torque;

        particle.velocity += acceleration * config_.dt;
        particle.angularVelocity += angularAcceleration * config_.dt;

        constexpr float maximumVelocity = 2.0f;
        if (norm(particle.velocity) > maximumVelocity) {
            normalize(particle.velocity);
            particle.velocity *= maximumVelocity;
        }

        constexpr float maximumAngularVelocity = 10.0f;
        if (particle.angularVelocity > maximumAngularVelocity) {
            particle.angularVelocity = maximumAngularVelocity;
        }
        if (particle.angularVelocity < -maximumAngularVelocity) {
            particle.angularVelocity = -maximumAngularVelocity;
        }

        if (config_.centerize) {
            particle.velocity -= config_.centerForce * particle.position;
        }

        particle.velocity *= config_.voidViscosity;
        particle.angularVelocity *= config_.voidTorqueViscosity;

        particle.position += particle.velocity * config_.dt;
        particle.orientation += particle.angularVelocity * config_.dt;
    }
}

void Simulation::runSteps(std::uint64_t count) {
    for (std::uint64_t index = 0; index < count; ++index) {
        step();
    }
}

SimulationSnapshot Simulation::snapshot() const {
    std::ostringstream randomState;
    randomState << randomEngine_;

    SimulationSnapshot result;
    result.config = config_;
    result.seed = seed_;
    result.step = step_;
    result.randomEngineState = randomState.str();
    result.particles = particles_;
    return result;
}

void Simulation::restore(const SimulationSnapshot& snapshot) {
    config_ = snapshot.config;
    seed_ = snapshot.seed;
    step_ = snapshot.step;
    particles_ = snapshot.particles;

    if (snapshot.randomEngineState.empty()) {
        randomEngine_.seed(seed_);
    } else {
        std::istringstream randomState(snapshot.randomEngineState);
        randomState >> randomEngine_;
        if (!randomState) {
            throw std::runtime_error("Invalid random engine state in checkpoint");
        }
    }
}

} // namespace particle_life
