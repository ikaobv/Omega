#ifndef GRAPH_SURFACE_MESH_H
#define GRAPH_SURFACE_MESH_H

#include <kandinsky/color.h>
#include <stdint.h>

namespace Graph {

/* The part of the xy plane above which surfaces are drawn. */

struct SurfaceWindow {
  // Until the user zooms, the window is chosen according to the functions
  static constexpr float k_automaticHalfWidth = 0.0f;
  static constexpr float k_minHalfWidth = 1e-3f;
  static constexpr float k_maxHalfWidth = 1e6f;
  float halfWidth = k_automaticHalfWidth;
  bool isAutomatic() const { return halfWidth == k_automaticHalfWidth; }
  float min() const { return -halfWidth; }
  float max() const { return halfWidth; }
  bool zoom(float ratio);
};

/* SurfaceMesh samples a function of x and y over a square grid, and computes
 * the color of each tile of the grid. It does not depend on the point of view,
 * so it is computed once and reused for both eyes and for every camera
 * position. */

class SurfaceMesh {
public:
  static constexpr int k_numberOfTiles = 40; // Per side
  static constexpr int k_numberOfPoints = k_numberOfTiles + 1;

  /* row and column are the indexes of y and x. Undefined points are NAN. */
  float value(int row, int column) const { return m_values[row][column]; }
  float * row(int row) { return m_values[row]; }
  KDColor tileColor(int row, int column) const { return m_tileColors[row][column]; }
  KDColor lineColor() const { return m_lineColor; }

  /* Bounds the finite values. Isolated extreme values, such as the ones found
   * around the poles of 1/(xy), are ignored so that they do not flatten the
   * rest of the surface.
   * Return false if there is no finite value. */
  bool interestingRange(float * zMin, float * zMax) const;

  /* The higher the tile, the darker the color. The light comes from a fixed
   * direction. halfHeight is the height of the box in which the surface is drawn
   * when its half width is 1. */
  void computeColors(KDColor baseColor, float zMin, float zMax, float halfHeight);

  /* The color of a tile whose height is between 0 and 1, and whose normal has
   * the given direction. */
  static KDColor TileColor(KDColor baseColor, float height, float normalX, float normalY, float normalZ);
  static KDColor LineColor(KDColor baseColor);

private:
  float m_values[k_numberOfPoints][k_numberOfPoints];
  KDColor m_tileColors[k_numberOfTiles][k_numberOfTiles];
  KDColor m_lineColor;
};

}

#endif
