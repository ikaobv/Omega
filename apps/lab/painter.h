#ifndef LAB_PAINTER_H
#define LAB_PAINTER_H

#include "vector.h"
#include <apps/graph/surface/surface_renderer.h>
#include <kandinsky/font.h>
#include <escher/palette.h>

namespace Lab {

namespace Color {
// These change with the dark mode
static const KDColor & Ink = Palette::LabInk;
static const KDColor & Gray = Palette::LabGray;
static const KDColor & LightGray = Palette::LabLightGray;
static const KDColor & Red = Palette::LabRed;
static const KDColor & Blue = Palette::LabBlue;
static const KDColor & Green = Palette::LabGreen;
static const KDColor & Purple = Palette::LabPurple;
static const KDColor & Paper = Palette::LabPaper;
constexpr KDColor Orange = KDColor::RGB24(0xF08000);

// The weight is between 0 (only the first color) and 1
KDColor Mix(KDColor a, KDColor b, float weight);
// Blue for -1, the color of the paper for 0 and red for 1. Undefined values are gray.
KDColor Diverging(float value);
// From dark blue for 0 to red for 1
KDColor Rainbow(float value);
// The light comes from a fixed direction. Both sides are lit.
KDColor Shade(KDColor color, Vector normal);
}

/* Values sampled over the whole image in 2D scenes. They are interpolated,
 * because evaluating a formula for each pixel would be too slow. */

struct Grid {
  static constexpr int k_step = 4; // Pixels
  static constexpr int k_columns = Graph::SurfaceRenderer::k_maxWidth / k_step + 1;
  static constexpr int k_rows = Graph::SurfaceRenderer::k_maxHeight / k_step + 1;
  float values[k_rows][k_columns];
  /* A scale for the colors, which ignores isolated extreme values. It is never
   * null. */
  float typicalMagnitude(int rows, int columns) const;
  bool range(int rows, int columns, float * minimum, float * maximum) const;
};

// The part of the plane displayed in a rectangle of the image

struct Window {
  float left; // In pixels
  float top;
  float width;
  float height;
  float centerX; // In the plane
  float centerY;
  float halfHeight;
  float scale() const { return 0.5f * height / halfHeight; }
  float halfWidth() const { return halfHeight * width / height; }
  float toX(float x) const { return left + 0.5f * width + (x - centerX) * scale(); }
  float toY(float y) const { return top + 0.5f * height - (y - centerY) * scale(); }
  float fromX(float pixel) const { return centerX + (pixel - left - 0.5f * width) / scale(); }
  float fromY(float pixel) const { return centerY - (pixel - top - 0.5f * height) / scale(); }
};

class Painter {
public:
  Painter(Graph::SurfaceRenderer * renderer, Graph::SurfaceCamera camera) : m_renderer(renderer), m_camera(camera), m_center{0.0f, 0.0f, 0.0f}, m_scale(1.0f) {}
  int width() const { return m_renderer->width(); }
  int height() const { return m_renderer->height(); }
  KDColor * pixels() { return m_renderer->pixels(); }
  void clear(KDColor color) { m_renderer->clear(color); }

  // In pixels
  void fillRect(int x, int y, int width, int height, KDColor color);
  void line(float x1, float y1, float x2, float y2, KDColor color, int thickness = 1);
  void arrow(float x1, float y1, float x2, float y2, KDColor color, int thickness = 1);
  void disc(float x, float y, float radius, KDColor color);
  void circle(float x, float y, float radius, KDColor color, int thickness = 1);
  void text(const char * text, float x, float y, KDColor color, KDColor background = Color::Paper);

  // In the plane
  void setWindow(const Window & window) { m_window = window; }
  const Window & window() const { return m_window; }
  void planeLine(float x1, float y1, float x2, float y2, KDColor color, int thickness = 1) {
    line(m_window.toX(x1), m_window.toY(y1), m_window.toX(x2), m_window.toY(y2), color, thickness);
  }
  void axes();
  void cursor(float x, float y);

  /* In space. World coordinates are translated and scaled to fit in the cube
   * where every coordinate is between -1 and 1. */
  void setWorld(Vector center, float scale) { m_center = center; m_scale = scale; }
  Graph::SurfaceRenderer::Point project(Vector p) const;
  void triangle(Vector a, Vector b, Vector c, KDColor color) { m_renderer->drawTriangle(project(a), project(b), project(c), color); }
  // 'onTop' ignores what is in front of the line
  void spaceLine(Vector a, Vector b, KDColor color, int thickness = 1, bool onTop = false);
  void spaceArrow(Vector a, Vector b, KDColor color, int thickness = 1, bool onTop = false);
  void spaceDisc(Vector p, float radius, KDColor color, bool onTop = false);
  // The axes of the world, at the corner of the cube
  void spaceAxes();
  // The unit vector towards the camera, and the ones along the image
  Vector towardsCamera() const;
  Vector rightwards() const { return {-std::sin(m_camera.azimuth), std::cos(m_camera.azimuth), 0.0f}; }
  Vector upwards() const { return towardsCamera().cross(rightwards()); }
private:
  void segment(Graph::SurfaceRenderer::Point a, Graph::SurfaceRenderer::Point b, KDColor color, int thickness);
  Graph::SurfaceRenderer * m_renderer;
  Graph::SurfaceCamera m_camera;
  Window m_window;
  Vector m_center;
  float m_scale;
};

/* Calls segment(x1, y1, x2, y2), in rows and columns, for each piece of the
 * curve where the values are equal to the level. */

template<typename Value, typename Segment>
void Contour(int rows, int columns, float level, Value value, Segment segment) {
  for (int i = 0; i < rows - 1; i++) {
    for (int j = 0; j < columns - 1; j++) {
      // The corners, in order around the tile
      float v[4] = {value(i, j) - level, value(i, j + 1) - level, value(i + 1, j + 1) - level, value(i + 1, j) - level};
      if (!std::isfinite(v[0] + v[1] + v[2] + v[3])) {
        continue;
      }
      constexpr int di[] = {0, 0, 1, 1};
      constexpr int dj[] = {0, 1, 1, 0};
      float x[4];
      float y[4];
      int edges[4];
      int n = 0;
      for (int k = 0; k < 4; k++) {
        int l = (k + 1) % 4;
        if ((v[k] < 0.0f) != (v[l] < 0.0f)) {
          float t = v[k] / (v[k] - v[l]);
          x[n] = j + dj[k] + t * (dj[l] - dj[k]);
          y[n] = i + di[k] + t * (di[l] - di[k]);
          edges[n++] = k;
        }
      }
      if (n == 2) {
        segment(i, j, edges[0], edges[1], x[0], y[0], x[1], y[1]);
      } else if (n == 4) {
        // The center tells which corners are connected
        bool centerIsLikeFirst = (v[0] + v[1] + v[2] + v[3] < 0.0f) == (v[0] < 0.0f);
        int first = centerIsLikeFirst ? 0 : 3;
        for (int k = 0; k < 2; k++) {
          int a = (first + 2 * k) % 4;
          int b = (a + 1) % 4;
          segment(i, j, edges[a], edges[b], x[a], y[a], x[b], y[b]);
        }
      }
    }
  }
}

}

#endif
