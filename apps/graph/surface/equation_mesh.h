#ifndef GRAPH_EQUATION_MESH_H
#define GRAPH_EQUATION_MESH_H

#include "surface_function.h"
#include <kandinsky/color.h>
#include <stdint.h>

namespace Graph {

/* EquationMesh approximates the surfaces defined by equations in x, y and z,
 * within the cube -halfWidth <= x, y, z <= halfWidth.
 *
 * The cube is divided in cells. The surface goes through the edges at the ends
 * of which the function has opposite signs. There is one vertex in each cell
 * the surface goes through, and one quadrilateral around each of these edges
 * (this is known as "surface nets"). Equations such as x^2=0, whose function
 * never changes sign, are thus not displayed.
 *
 * As SurfaceMesh, it does not depend on the point of view. All the equations
 * share the same mesh. */

class EquationMesh {
public:
  // Coordinates are between -k_unit and k_unit
  static constexpr int k_unit = 16384;
  struct Vertex {
    int16_t x;
    int16_t y;
    int16_t z;
  };
  struct Quadrilateral {
    uint16_t vertices[4]; // In order around the quadrilateral
    KDColor color;
  };
  struct Segment {
    Vertex a;
    Vertex b;
    KDColor color;
  };
  static constexpr int k_maxNumberOfVertices = 24000;
  static constexpr int k_maxNumberOfQuadrilaterals = 24000;
  static constexpr int k_maxNumberOfSegments = 16000;

  EquationMesh() { clear(); }
  void clear();
  /* Add a surface to the mesh. If the user interrupts the computation or if the
   * surface is too complex, only a part of it is added. */
  void append(SurfaceFunction * f, float halfWidth, KDColor baseColor);

  int numberOfVertices() const { return m_numberOfVertices; }
  int numberOfQuadrilaterals() const { return m_numberOfQuadrilaterals; }
  int numberOfSegments() const { return m_numberOfSegments; }
  const Vertex * vertices() const { return m_vertices; }
  const Quadrilateral * quadrilaterals() const { return m_quadrilaterals; }
  const Segment * segments() const { return m_segments; }

  /* Choose a window that contains the whole surface if it is bounded, without
   * being too large for it. */
  static float InterestingHalfWidth(SurfaceFunction * f);

private:
  void addSegments(int numberOfTiles, KDColor color);

  int m_numberOfVertices;
  int m_numberOfQuadrilaterals;
  int m_numberOfSegments;
  Vertex m_vertices[k_maxNumberOfVertices];
  Quadrilateral m_quadrilaterals[k_maxNumberOfQuadrilaterals];
  Segment m_segments[k_maxNumberOfSegments];
};

}

#endif
