#ifndef LAB_VECTOR_H
#define LAB_VECTOR_H

#include <cmath>

namespace Lab {

struct Vector {
  float x;
  float y;
  float z;
  Vector operator+(const Vector & v) const { return {x + v.x, y + v.y, z + v.z}; }
  Vector operator-(const Vector & v) const { return {x - v.x, y - v.y, z - v.z}; }
  Vector operator*(float k) const { return {k * x, k * y, k * z}; }
  float dot(const Vector & v) const { return x * v.x + y * v.y + z * v.z; }
  Vector cross(const Vector & v) const { return {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x}; }
  float norm() const { return std::sqrt(dot(*this)); }
  // The null vector is left as is
  Vector unit() const {
    float n = norm();
    return n > 0.0f ? *this * (1.0f / n) : *this;
  }
  bool isFinite() const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
};

constexpr float k_pi = 3.14159265f;

inline float clamp(float value, float minimum, float maximum) {
  return value < minimum ? minimum : (value > maximum ? maximum : value);
}

}

#endif
