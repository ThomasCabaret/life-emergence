#pragma once

#include "particle_life/particle.hpp"

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace particle_life {

class SpatialGrid {
public:
    explicit SpatialGrid(float cellSize = 1.0f);

    void setCellSize(float cellSize);
    void rebuild(const std::vector<Particle>& particles);

    // Returned indices are deliberately sorted by particle index so that the
    // interaction order remains identical to a full vector scan.
    void queryCandidateIndices(const Vec2& position, std::vector<std::size_t>& output) const;

private:
    struct Cell {
        int x = 0;
        int y = 0;

        bool operator==(const Cell& other) const noexcept {
            return x == other.x && y == other.y;
        }
    };

    struct CellHash {
        std::size_t operator()(const Cell& cell) const noexcept;
    };

    Cell cellForPosition(const Vec2& position) const noexcept;

    float cellSize_ = 1.0f;
    std::unordered_map<Cell, std::vector<std::size_t>, CellHash> cells_;
};

} // namespace particle_life
