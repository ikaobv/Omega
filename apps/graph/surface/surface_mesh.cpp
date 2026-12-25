#include "surface_mesh.h"
#include <algorithm>
#include <cmath>

namespace Graph {

bool SurfaceWindow::zoom(float ratio) {
  float newHalfWidth = halfWidth * ratio;
  if (newHalfWidth < k_minHalfWidth || newHalfWidth > k_maxHalfWidth) {
    return false;
  }
  halfWidth = newHalfWidth;
  return true;
}

bool SurfaceMesh::interestingRange(float * zMin, float * zMax) const {
  static float sortedValues[k_numberOfPoints * k_numberOfPoints];
  int n = 0;
  for (int i = 0; i < k_numberOfPoints; i++) {
    for (int j = 0; j < k_numberOfPoints; j++) {
      if (std::isfinite(m_values[i][j])) {
        sortedValues[n++] = m_values[i][j];
      }
    }
  }
  if (n == 0) {
    return false;
  }
  std::sort(sortedValues, sortedValues + n);
  *zMin = sortedValues[0];
  *zMax = sortedValues[n - 1];
  // Ignore what is far away from the central 90% of the values
  float low = sortedValues[n / 20];
  float high = sortedValues[n - 1 - n / 20];
  float spread = high - low;
  if (spread > 0.0f) {
    *zMin = std::max(*zMin, low - spread);
    *zMax = std::min(*zMax, high + spread);
  }
  return true;
}

static KDColor mix(KDColor a, KDColor b, float ratioOfB) {
  return KDColor::blend(b, a, static_cast<uint8_t>(255.0f * std::max(0.0f, std::min(1.0f, ratioOfB))));
}

KDColor SurfaceMesh::LineColor(KDColor baseColor) {
  return mix(baseColor, KDColorBlack, 0.7f);
}

KDColor SurfaceMesh::TileColor(KDColor baseColor, float height, float normalX, float normalY, float normalZ) {
  height = std::max(0.0f, std::min(1.0f, height));
  KDColor color = height < 0.5f ? mix(mix(baseColor, KDColorWhite, 0.7f), baseColor, 2.0f * height) : mix(baseColor, mix(baseColor, KDColorBlack, 0.45f), 2.0f * height - 1.0f);
  // Normalized direction of the light
  constexpr float lightX = 0.36f;
  constexpr float lightY = -0.48f;
  constexpr float lightZ = 0.8f;
  float norm = std::sqrt(normalX * normalX + normalY * normalY + normalZ * normalZ);
  float light = norm > 0.0f ? (normalX * lightX + normalY * lightY + normalZ * lightZ) / norm : 0.0f;
  // Both sides of the surface are visible, neither should be all black
  constexpr float k_maxShadow = 0.35f;
  return mix(color, KDColorBlack, k_maxShadow * (1.0f - light) / 2.0f);
}

void SurfaceMesh::computeColors(KDColor baseColor, float zMin, float zMax, float halfHeight) {
  m_lineColor = LineColor(baseColor);
  float zScale = 2.0f * halfHeight / (zMax - zMin);
  constexpr float tileWidth = 2.0f / k_numberOfTiles;
  for (int i = 0; i < k_numberOfTiles; i++) {
    for (int j = 0; j < k_numberOfTiles; j++) {
      float a = m_values[i][j];
      float b = m_values[i][j + 1];
      float c = m_values[i + 1][j];
      float d = m_values[i + 1][j + 1];
      float height = ((a + b + c + d) / 4.0f - zMin) / (zMax - zMin);
      if (!std::isfinite(height)) {
        // The renderer skips the tiles with an undefined corner
        m_tileColors[i][j] = baseColor;
        continue;
      }
      float slopeX = zScale * (b + d - a - c) / (2.0f * tileWidth);
      float slopeY = zScale * (c + d - a - b) / (2.0f * tileWidth);
      m_tileColors[i][j] = TileColor(baseColor, height, -slopeX, -slopeY, 1.0f);
    }
  }
}

}
