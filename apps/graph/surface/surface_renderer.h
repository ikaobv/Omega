#ifndef GRAPH_SURFACE_RENDERER_H
#define GRAPH_SURFACE_RENDERER_H

#include "equation_mesh.h"
#include "surface_mesh.h"
#include <kandinsky/color.h>
#include <kandinsky/size.h>
#include <ion/display.h>
#include <stdint.h>

namespace Graph {

struct SurfaceCamera {
  static constexpr float k_defaultAzimuth = -1.0f;
  static constexpr float k_defaultElevation = 0.5f;
  static constexpr float k_maxElevation = 1.5f;
  static constexpr float k_minMagnification = 0.5f;
  static constexpr float k_maxMagnification = 4.0f;
  // Angles are in radians
  float azimuth = k_defaultAzimuth;
  float elevation = k_defaultElevation;
  float magnification = 1.0f;
  void rotate(float deltaAzimuth, float deltaElevation);
  void magnify(float ratio);
};

/* SurfaceRenderer draws surfaces in a pixel buffer, with a depth buffer.
 *
 * The scene is a box centered on the origin, with -1 <= x,y <= 1 and
 * -halfHeight <= z <= halfHeight. The camera turns around it.
 *
 * To get a stereoscopic pair, draw the scene twice with opposite eye offsets.
 * The views are off-axis: the center of the box is always at the same place on
 * both images, thus it appears at the depth of the screen. What is closer comes
 * out of the screen, what is farther sinks into it. */

class SurfaceRenderer {
public:
  /* Functions are drawn in a box which is less high than wide. Equations need a
   * cube, for z to have the same scale as x and y. */
  static constexpr float k_halfHeight = 0.7f;
  static constexpr float k_cubeHalfHeight = 1.0f;
  static constexpr int k_maxWidth = Ion::Display::Width;
  static constexpr int k_maxHeight = Ion::Display::Height;
  // Eye offset when the separation is at its maximum
  static constexpr float k_maxEyeOffset = 0.12f;

  struct Style {
    KDColor background;
    KDColor frame;
    KDColor text;
  };
  struct Labels {
    const char * xMin;
    const char * xMax;
    const char * yMin;
    const char * yMax;
    const char * zMin;
    const char * zMax;
  };

  /* eyeOffset is negative for the left eye, positive for the right eye, and null
   * to draw a flat image. */
  SurfaceRenderer(KDColor * pixels, KDSize size, SurfaceCamera camera, float eyeOffset, float halfHeight = k_halfHeight);

  void drawBackground(Style style, Labels labels);
  void drawMesh(const SurfaceMesh * mesh, float zMin, float zMax);
  /* The point and the end of the stem are in the coordinates of the box. The
   * stem joins the point to the surface it should be on. */
  void drawPoint(float x, float y, float z, KDColor color);
  void drawStem(float x, float y, float z, float zEnd, KDColor color);
  // Only in a cube
  void drawMesh(const EquationMesh * mesh);

  // Building blocks for other scenes
  struct Point {
    float x; // In pixels
    float y;
    int32_t depth; // Between 0 and k_maxDepth, the greater the closer
    bool isDefined;
  };
  static constexpr int k_depthBits = 16;
  static constexpr int32_t k_maxDepth = (1 << k_depthBits) - 1;
  // Slightly bring the lines forward so that they stand out from their tiles
  static constexpr int32_t k_lineDepthBias = k_maxDepth / 150;
  KDColor * pixels() { return m_pixels; }
  int width() const { return m_width; }
  int height() const { return m_height; }
  // Erase the image and the depth buffer
  void clear(KDColor color);
  Point project(float x, float y, float z) const;
  void drawTriangle(const Point & a, const Point & b, const Point & c, KDColor color);
  void drawSegment(const Point & a, const Point & b, KDColor color, int32_t depthBias);

private:
  // Distance between the camera and the center of the box, which has radius 1.58 once scaled
  static constexpr float k_distance = 4.5f;
  static constexpr float k_minDistance = 2.9f;
  static constexpr float k_maxDistance = 6.1f;
  static constexpr int k_tilesBetweenLines = 4;
  static constexpr float k_cubeScale = 0.88f; // For the cube to be as visible as the box
  // Slightly above the middle, to leave room for the labels under the floor
  static constexpr float k_verticalCenter = 0.47f;

  void drawLabel(const char * text, const Point & point, float directionX, float directionY, Style style);

  KDColor * m_pixels;
  int m_width;
  int m_height;
  float m_eyeOffset;
  float m_halfHeight;
  float m_scale;
  float m_focal; // For a magnification of 1
  float m_magnification;
  float m_sinAzimuth;
  float m_cosAzimuth;
  float m_sinElevation;
  float m_cosElevation;
};

}

#endif
