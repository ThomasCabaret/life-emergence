#pragma once

#include "particle_life/math.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace particle_life {

using ParticleId = std::uint64_t;
constexpr ParticleId kInvalidParticleId = 0;

enum class ParticleType : std::uint8_t {
    F = 0,
    A = 1,
    B = 2,
    S = 3,
    L = 4,
    P = 5
};

inline char particleTypeCode(ParticleType type) noexcept {
    switch (type) {
    case ParticleType::F:
        return 'F';
    case ParticleType::A:
        return 'A';
    case ParticleType::B:
        return 'B';
    case ParticleType::S:
        return 'S';
    case ParticleType::L:
        return 'L';
    case ParticleType::P:
        return 'P';
    }
    return '?';
}

inline ParticleType particleTypeFromCode(char code) {
    switch (code) {
    case 'F':
    case 'f':
        return ParticleType::F;
    case 'A':
    case 'a':
        return ParticleType::A;
    case 'B':
    case 'b':
        return ParticleType::B;
    case 'S':
    case 's':
        return ParticleType::S;
    case 'L':
    case 'l':
        return ParticleType::L;
    case 'P':
    case 'p':
        return ParticleType::P;
    default:
        throw std::invalid_argument(std::string("Unknown particle type: ") + code);
    }
}

struct Particle {
    ParticleId id = kInvalidParticleId;
    Vec2 position;
    Vec2 velocity;
    float orientation = 0.0f;
    float angularVelocity = 0.0f;
    Vec2 force;
    float torque = 0.0f;
    ParticleType type = ParticleType::F;
    std::uint64_t spawnStep = 0;

    // Patch particle chemistry. A P particle has one saturable left site and
    // one saturable right site. A right site always binds a partner's left
    // site, so the partner side does not need to be stored separately.
    ParticleId leftBond = kInvalidParticleId;
    ParticleId rightBond = kInvalidParticleId;
};

} // namespace particle_life
