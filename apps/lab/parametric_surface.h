#ifndef LAB_PARAMETRIC_SURFACE_H
#define LAB_PARAMETRIC_SURFACE_H

#include "formula.h"
#include "painter.h"
#include "vector.h"

namespace Lab {

/* The surfaces of the tools, as functions of u and v, both between 0 and 1.
 * They are smooth functions, defined beyond these bounds. */

class ParametricSurface {
public:
  enum class Kind : uint8_t {
    Graph, // z=f(x,y)
    Sphere,
    Torus,
    Cylinder,
    Catenoid,
    Hyperboloid,
    // Only in some tools
    StandingTorus,
    Disc,
    MoebiusStrip,
    KleinBottle,
    KleinFigureEight
  };
  struct Curvature {
    float gaussian;
    float mean;
  };
  ParametricSurface() : m_kind(Kind::Sphere), m_formula(nullptr), m_size(1.0f) {}
  /* The size is the half width of the domain of f, or the radius. The formula
   * is that of f, and must outlive the surface. */
  void set(Kind kind, float size, const Formula * formula = nullptr) {
    m_kind = kind;
    m_size = size;
    m_formula = formula;
  }
  Kind kind() const { return m_kind; }
  float size() const { return m_size; }
  bool isClosed() const { return m_kind == Kind::Sphere || m_kind == Kind::Torus || m_kind == Kind::StandingTorus; }
  bool wrapsU() const { return m_kind != Kind::Graph; }
  bool wrapsV() const { return m_kind == Kind::Torus || m_kind == Kind::StandingTorus || m_kind == Kind::KleinBottle || m_kind == Kind::KleinFigureEight; }
  // Whether each side of the domain v=0 and v=1 is a single point
  bool hasPoles() const { return m_kind == Kind::Sphere; }
  /* The line v=constant which closes after a lap. On a surface which is not
   * orientable, the other ones close after two laps. */
  float closedLine() const { return m_kind == Kind::MoebiusStrip ? 0.5f : (m_kind == Kind::KleinBottle ? 0.25f : 0.0f); }
  Vector point(float u, float v) const;
  void tangents(float u, float v, Vector * du, Vector * dv) const;
  // Unit vector. It goes out of closed surfaces.
  Vector normal(float u, float v) const;
  Curvature curvature(float u, float v) const;
  // Bring u and v back between 0 and 1. Only for orientable surfaces.
  void normalize(float * u, float * v) const;
private:
  Kind m_kind;
  const Formula * m_formula;
  float m_size;
};

/* The picture of a surface: a grid of points computed once, and drawn for each
 * eye and for each position of the camera. There is only one, as only one tool
 * is open at a time. */

class SurfacePicture {
public:
  static constexpr int k_columns = 48; // Along u
  static constexpr int k_rows = 32; // Along v
  static SurfacePicture * sharedPicture();
  void sample(const ParametricSurface * surface);
  Vector point(int i, int j) const { return m_points[j][i]; }
  void setColor(int i, int j, KDColor color) { m_colors[j][i] = Color::Shade(color, m_normals[j][i]); }
  void setColors(KDColor color);
  // The position of the middle of a tile
  static float TileU(int i) { return (i + 0.5f) / k_columns; }
  static float TileV(int j) { return (j + 0.5f) / k_rows; }
  // Make the whole surface fit in the image
  void setWorld(Painter * painter) const { painter->setWorld(m_center, m_scale); }
  float scale() const { return m_scale; }
  /* With 'sparse', the surface has holes, to see what is behind. */
  void draw(Painter * painter, bool sparse = false) const;
private:
  Vector m_points[k_rows + 1][k_columns + 1];
  Vector m_normals[k_rows][k_columns];
  KDColor m_colors[k_rows][k_columns];
  Vector m_center;
  float m_scale;
};

}

#endif
