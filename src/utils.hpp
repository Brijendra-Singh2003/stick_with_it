#pragma once

#include "raylib.h"
#include <math.h>

inline Vector2 operator+(const Vector2& v1, const Vector2& v2) {
    return Vector2{ v1.x + v2.x, v1.y + v2.y };
}

inline Vector2 operator+=(Vector2& v1, const Vector2& v2) {
    return v1 = v1 + v2;
}

inline Vector2 operator-(const Vector2& v1) {
    return Vector2{ -v1.x, -v1.y };
}

inline Vector2 operator-(const Vector2& v1, const Vector2& v2) {
    return Vector2{ v1.x - v2.x, v1.y - v2.y };
}

inline Vector2 operator-=(Vector2& v1, const Vector2& v2) {
    return v1 = v1 - v2;
}

inline Vector2 operator*(const float& f, const Vector2& v) {
    return Vector2{ f * v.x, f * v.y };
}
inline Vector2 operator*(const Vector2& v, const float& f) {
    return f * v;
}
inline Vector2 operator*=(Vector2& v, const float& f) {
    return v = f * v;
}

inline Vector2 operator/(const Vector2& v, const float& f) {
    return 1.0f/f * v;
}

inline float VectorDot(const Vector2& v1, const Vector2& v2) {
    return v1.x * v2.x + v1.y * v2.y;
}

inline float VectorLength(const Vector2& v) {
    return sqrtf(VectorDot(v, v));
}

inline Vector2 UnitVector(const Vector2& v) {
    return v / VectorLength(v);
}
