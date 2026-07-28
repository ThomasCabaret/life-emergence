#pragma once

#include <cmath>

namespace particle_life {

constexpr double kPi = 3.14159265358979323846;

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    Vec2& operator+=(const Vec2& other) noexcept {
        x += other.x;
        y += other.y;
        return *this;
    }

    Vec2& operator-=(const Vec2& other) noexcept {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    Vec2& operator*=(float scalar) noexcept {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    Vec2& operator/=(float scalar) noexcept {
        x /= scalar;
        y /= scalar;
        return *this;
    }
};

inline Vec2 operator+(Vec2 lhs, const Vec2& rhs) noexcept {
    lhs += rhs;
    return lhs;
}

inline Vec2 operator-(Vec2 lhs, const Vec2& rhs) noexcept {
    lhs -= rhs;
    return lhs;
}

inline Vec2 operator-(const Vec2& value) noexcept {
    return {-value.x, -value.y};
}

inline Vec2 operator*(Vec2 value, float scalar) noexcept {
    value *= scalar;
    return value;
}

inline Vec2 operator*(float scalar, Vec2 value) noexcept {
    value *= scalar;
    return value;
}

inline Vec2 operator/(Vec2 value, float scalar) noexcept {
    value /= scalar;
    return value;
}

inline float dot(const Vec2& lhs, const Vec2& rhs) noexcept {
    return lhs.x * rhs.x + lhs.y * rhs.y;
}

inline float cross(const Vec2& lhs, const Vec2& rhs) noexcept {
    return lhs.x * rhs.y - lhs.y * rhs.x;
}

inline float normSquared(const Vec2& value) noexcept {
    return dot(value, value);
}

inline float norm(const Vec2& value) noexcept {
    return std::sqrt(normSquared(value));
}

inline void normalize(Vec2& value) noexcept {
    const float valueNorm = norm(value);
    if (valueNorm != 0.0f) {
        value /= valueNorm;
    }
}

inline float angleFromVector(const Vec2& value) noexcept {
    return std::atan2(value.y, value.x);
}

inline float wrapAngle(float angle) noexcept {
    const float pi = static_cast<float>(kPi);
    const float twoPi = static_cast<float>(2.0 * kPi);
    while (angle > pi) {
        angle -= twoPi;
    }
    while (angle < -pi) {
        angle += twoPi;
    }
    return angle;
}

inline Vec2 unitVectorFromAngle(float angle) noexcept {
    return {std::cos(angle), std::sin(angle)};
}

inline Vec2 rotateVector(const Vec2& value, float angle) noexcept {
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    return {
        value.x * cosine - value.y * sine,
        value.x * sine + value.y * cosine
    };
}

inline double middleAngle(double theta1, double theta2) noexcept {
    theta1 = std::fmod(theta1, 2.0 * kPi);
    if (theta1 < 0.0) {
        theta1 += 2.0 * kPi;
    }

    theta2 = std::fmod(theta2, 2.0 * kPi);
    if (theta2 < 0.0) {
        theta2 += 2.0 * kPi;
    }

    double difference = theta2 - theta1;
    if (difference < -kPi) {
        difference += 2.0 * kPi;
    } else if (difference > kPi) {
        difference -= 2.0 * kPi;
    }

    double middle = theta1 + difference / 2.0;
    middle = std::fmod(middle, 2.0 * kPi);
    if (middle < 0.0) {
        middle += 2.0 * kPi;
    }
    return middle;
}

} // namespace particle_life
