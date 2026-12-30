#include "parametric_surface.h"
#include <algorithm>

namespace Lab {

constexpr int SurfacePicture::k_columns;
constexpr int SurfacePicture::k_rows;

Vector ParametricSurface::point(float u, float v) const {
  float r = m_size;
  float a = 2.0f * k_pi * u;
  float cosA = std::cos(a);
  float sinA = std::sin(a);
  switch (m_kind) {
    case Kind::Graph:
    {
      float values[] = {r * (2.0f * u - 1.0f), r * (2.0f * v - 1.0f)};
      return {values[0], values[1], m_formula->evaluate(values)};
    }
    case Kind::Sphere:
    {
      float b = k_pi * (v - 0.5f);
      return Vector{std::cos(b) * cosA, std::cos(b) * sinA, std::sin(b)} * r;
    }
    case Kind::Torus:
    case Kind::StandingTorus:
    {
      float b = 2.0f * k_pi * v;
      constexpr float k_tubeRadius = 0.35f;
      float distance = 1.0f - k_tubeRadius + k_tubeRadius * std::cos(b);
      float x = distance * cosA;
      float y = distance * sinA;
      float z = k_tubeRadius * std::sin(b);
      return (m_kind == Kind::Torus ? Vector{x, y, z} : Vector{z, x, y}) * r;
    }
    case Kind::Cylinder:
      return Vector{0.7f * cosA, 0.7f * sinA, 2.0f * v - 1.0f} * r;
    case Kind::Catenoid:
    {
      constexpr float k_waist = 0.5f;
      float height = 1.3f * (2.0f * v - 1.0f);
      float distance = k_waist * std::cosh(height);
      return Vector{distance * cosA, distance * sinA, k_waist * height} * r;
    }
    case Kind::Hyperboloid:
    {
      float height = 2.0f * v - 1.0f;
      float distance = std::sqrt(0.25f + 0.75f * height * height);
      return Vector{distance * cosA, distance * sinA, height} * r;
    }
    case Kind::Disc:
      return Vector{v * cosA, v * sinA, 0.0f} * r;
    case Kind::MoebiusStrip:
    {
      float width = 0.7f * (v - 0.5f);
      float distance = 0.75f + width * std::cos(0.5f * a);
      return Vector{distance * cosA, distance * sinA, width * std::sin(0.5f * a)} * r;
    }
    case Kind::KleinFigureEight:
    {
      float b = 2.0f * k_pi * v;
      float cosHalf = std::cos(0.5f * a);
      float sinHalf = std::sin(0.5f * a);
      float distance = 0.65f + 0.35f * (cosHalf * std::sin(b) - sinHalf * std::sin(2.0f * b));
      return Vector{distance * cosA, distance * sinA, 0.35f * (sinHalf * std::sin(b) + cosHalf * std::sin(2.0f * b))} * r;
    }
    default:
    {
      // The usual bottle, parametrized by Robert Israel
      float w = k_pi * u;
      float b = 2.0f * k_pi * v;
      float c = std::cos(w);
      float s = std::sin(w);
      float cv = std::cos(b);
      float sv = std::sin(b);
      float c2 = c * c;
      float c4 = c2 * c2;
      float c6 = c4 * c2;
      float x = -2.0f / 15.0f * c * (3.0f * cv - 30.0f * s + 90.0f * c4 * s - 60.0f * c6 * s + 5.0f * c * cv * s);
      float z = -1.0f / 15.0f * s * (3.0f * cv - 3.0f * c2 * cv - 48.0f * c4 * cv + 48.0f * c6 * cv - 60.0f * s
          + 5.0f * c * cv * s - 5.0f * c2 * c * cv * s - 80.0f * c4 * c * cv * s + 80.0f * c6 * c * cv * s);
      float y = 2.0f / 15.0f * (3.0f + 5.0f * c * s) * sv;
      return Vector{x, y, z - 2.0f} * (0.45f * r);
    }
  }
}

void ParametricSurface::tangents(float u, float v, Vector * du, Vector * dv) const {
  constexpr float h = 3e-3f;
  *du = (point(u + h, v) - point(u - h, v)) * (0.5f / h);
  *dv = (point(u, v + h) - point(u, v - h)) * (0.5f / h);
}

Vector ParametricSurface::normal(float u, float v) const {
  if (hasPoles()) {
    v = clamp(v, 0.01f, 0.99f);
  }
  Vector du, dv;
  tangents(u, v, &du, &dv);
  return du.cross(dv).unit();
}

ParametricSurface::Curvature ParametricSurface::curvature(float u, float v) const {
  if (hasPoles()) {
    v = clamp(v, 0.03f, 0.97f);
  }
  // Larger than for first derivatives, because of rounding errors
  constexpr float h = 1.2e-2f;
  constexpr float inverse = 1.0f / (h * h);
  Vector p = point(u, v);
  Vector u1 = point(u + h, v);
  Vector u2 = point(u - h, v);
  Vector v1 = point(u, v + h);
  Vector v2 = point(u, v - h);
  Vector du = (u1 - u2) * (0.5f / h);
  Vector dv = (v1 - v2) * (0.5f / h);
  Vector duu = (u1 + u2 - p * 2.0f) * inverse;
  Vector dvv = (v1 + v2 - p * 2.0f) * inverse;
  Vector duv = (point(u + h, v + h) - point(u + h, v - h) - point(u - h, v + h) + point(u - h, v - h)) * (0.25f * inverse);
  Vector n = du.cross(dv).unit();
  float E = du.dot(du);
  float F = du.dot(dv);
  float G = dv.dot(dv);
  float L = duu.dot(n);
  float M = duv.dot(n);
  float N = dvv.dot(n);
  float determinant = E * G - F * F;
  return {(L * N - M * M) / determinant, (E * N - 2.0f * F * M + G * L) / (2.0f * determinant)};
}

void ParametricSurface::normalize(float * u, float * v) const {
  *u = wrapsU() ? *u - std::floor(*u) : clamp(*u, 0.0f, 1.0f);
  *v = wrapsV() ? *v - std::floor(*v) : clamp(*v, 0.0f, 1.0f);
}

SurfacePicture * SurfacePicture::sharedPicture() {
  static SurfacePicture picture;
  return &picture;
}

void SurfacePicture::sample(const ParametricSurface * surface) {
  constexpr float big = 1e30f;
  Vector minimum = {big, big, big};
  Vector maximum = {-big, -big, -big};
  // Do not let a pole of f flatten everything else
  float limit = 3.0f * surface->size();
  for (int j = 0; j <= k_rows; j++) {
    for (int i = 0; i <= k_columns; i++) {
      Vector p = surface->point(static_cast<float>(i) / k_columns, static_cast<float>(j) / k_rows);
      if (std::isfinite(p.z)) {
        p.z = clamp(p.z, -limit, limit);
        minimum = {std::min(minimum.x, p.x), std::min(minimum.y, p.y), std::min(minimum.z, p.z)};
        maximum = {std::max(maximum.x, p.x), std::max(maximum.y, p.y), std::max(maximum.z, p.z)};
      }
      m_points[j][i] = p;
    }
  }
  if (minimum.x > maximum.x) {
    minimum = {-1.0f, -1.0f, -1.0f};
    maximum = {1.0f, 1.0f, 1.0f};
  }
  m_center = (minimum + maximum) * 0.5f;
  Vector size = maximum - minimum;
  m_scale = 2.0f / std::max(1e-6f, std::max(size.x, std::max(size.y, size.z)));
  for (int j = 0; j < k_rows; j++) {
    for (int i = 0; i < k_columns; i++) {
      Vector d1 = m_points[j + 1][i + 1] - m_points[j][i];
      Vector d2 = m_points[j + 1][i] - m_points[j][i + 1];
      m_normals[j][i] = d1.cross(d2);
    }
  }
}

void SurfacePicture::setColors(KDColor color) {
  for (int j = 0; j < k_rows; j++) {
    for (int i = 0; i < k_columns; i++) {
      setColor(i, j, color);
    }
  }
}

void SurfacePicture::draw(Painter * painter, bool sparse) const {
  setWorld(painter);
  for (int j = 0; j < k_rows; j++) {
    for (int i = 0; i < k_columns; i++) {
      if (sparse && (i % 4 >= 2 || j % 4 >= 2)) {
        continue;
      }
      Vector a = m_points[j][i];
      Vector b = m_points[j][i + 1];
      Vector c = m_points[j + 1][i];
      Vector d = m_points[j + 1][i + 1];
      if (!(a + b + c + d).isFinite()) {
        continue;
      }
      painter->triangle(a, b, c, m_colors[j][i]);
      painter->triangle(b, d, c, m_colors[j][i]);
    }
  }
  constexpr int k_tilesBetweenLines = 4;
  for (int j = 0; j <= k_rows; j++) {
    for (int i = 0; i <= k_columns; i++) {
      KDColor color = Color::Mix(m_colors[std::min(j, k_rows - 1)][std::min(i, k_columns - 1)], KDColorBlack, 0.35f);
      if (j % k_tilesBetweenLines == 0 && i < k_columns) {
        painter->spaceLine(m_points[j][i], m_points[j][i + 1], color);
      }
      if (i % k_tilesBetweenLines == 0 && j < k_rows) {
        painter->spaceLine(m_points[j][i], m_points[j + 1][i], color);
      }
    }
  }
}

}
