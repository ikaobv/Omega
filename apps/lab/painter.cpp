#include "painter.h"
#include <kandinsky/framebuffer.h>
#include <kandinsky/framebuffer_context.h>
#include <algorithm>

using namespace Graph;

namespace Lab {


KDColor Color::Mix(KDColor a, KDColor b, float weight) {
  float w = clamp(weight, 0.0f, 1.0f);
  float v = 1.0f - w;
  return KDColor::RGB888(
    static_cast<uint8_t>(v * a.red() + w * b.red()),
    static_cast<uint8_t>(v * a.green() + w * b.green()),
    static_cast<uint8_t>(v * a.blue() + w * b.blue()));
}

KDColor Color::Diverging(float value) {
  if (std::isnan(value)) {
    return LightGray;
  }
  return value > 0.0f ? Mix(Paper, KDColor::RGB24(0xE04030), value) : Mix(Paper, KDColor::RGB24(0x3068D8), -value);
}

KDColor Color::Rainbow(float value) {
  constexpr KDColor colors[] = {KDColor::RGB24(0x3038B8), KDColor::RGB24(0x20A0C0), KDColor::RGB24(0x30A850), KDColor::RGB24(0xE8A020), KDColor::RGB24(0xD02828)};
  constexpr int last = sizeof(colors) / sizeof(colors[0]) - 1;
  float position = std::isfinite(value) ? clamp(value, 0.0f, 1.0f) * last : 0.0f;
  int i = std::min(last - 1, static_cast<int>(position));
  return Mix(colors[i], colors[i + 1], position - i);
}

KDColor Color::Shade(KDColor color, Vector normal) {
  Vector light = {0.36f, 0.48f, 0.80f};
  float brightness = std::fabs(normal.unit().dot(light));
  return Mix(color, KDColorBlack, 0.45f * (1.0f - brightness));
}

float Grid::typicalMagnitude(int rows, int columns) const {
  float sum = 0.0f;
  float maximum = 0.0f;
  int n = 0;
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      float v = std::fabs(values[i][j]);
      if (std::isfinite(v)) {
        // The square root reduces the weight of the values around poles
        sum += std::sqrt(v);
        maximum = std::max(maximum, v);
        n++;
      }
    }
  }
  if (n == 0) {
    return 1.0f;
  }
  float mean = sum / n;
  constexpr float k_smallest = 1e-3f;
  return std::max(k_smallest, std::min(maximum, 3.0f * mean * mean));
}

bool Grid::range(int rows, int columns, float * minimum, float * maximum) const {
  float mean = 0.0f;
  int n = 0;
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      if (std::isfinite(values[i][j])) {
        mean += values[i][j];
        n++;
      }
    }
  }
  if (n == 0) {
    return false;
  }
  mean /= n;
  float deviation = 0.0f;
  *minimum = mean;
  *maximum = mean;
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      float v = values[i][j];
      if (std::isfinite(v)) {
        deviation += std::fabs(v - mean) / n;
        *minimum = std::min(*minimum, v);
        *maximum = std::max(*maximum, v);
      }
    }
  }
  *minimum = std::max(*minimum, mean - 5.0f * deviation);
  *maximum = std::min(*maximum, mean + 5.0f * deviation);
  return true;
}

void Painter::fillRect(int x, int y, int width, int height, KDColor color) {
  int right = std::min(x + width, this->width());
  int bottom = std::min(y + height, this->height());
  for (int j = std::max(0, y); j < bottom; j++) {
    for (int i = std::max(0, x); i < right; i++) {
      pixels()[j * this->width() + i] = color;
    }
  }
}

void Painter::line(float x1, float y1, float x2, float y2, KDColor color, int thickness) {
  if (!std::isfinite(x1 + y1 + x2 + y2)) {
    return;
  }
  // Clip, as the ends can be very far
  float t1 = 0.0f;
  float t2 = 1.0f;
  float dx = x2 - x1;
  float dy = y2 - y1;
  float p[] = {-dx, dx, -dy, dy};
  float q[] = {x1 + 2.0f, width() + 1.0f - x1, y1 + 2.0f, height() + 1.0f - y1};
  for (int k = 0; k < 4; k++) {
    if (p[k] == 0.0f) {
      if (q[k] < 0.0f) {
        return;
      }
    } else if (p[k] < 0.0f) {
      t1 = std::max(t1, q[k] / p[k]);
    } else {
      t2 = std::min(t2, q[k] / p[k]);
    }
  }
  if (t1 > t2) {
    return;
  }
  float x = x1 + t1 * dx;
  float y = y1 + t1 * dy;
  dx *= t2 - t1;
  dy *= t2 - t1;
  int steps = 1 + static_cast<int>(std::max(std::fabs(dx), std::fabs(dy)));
  dx /= steps;
  dy /= steps;
  float offset = 0.5f * (thickness - 1);
  for (int k = 0; k <= steps; k++) {
    int left = static_cast<int>(std::floor(x - offset));
    int top = static_cast<int>(std::floor(y - offset));
    if (thickness == 1) {
      if (left >= 0 && top >= 0 && left < width() && top < height()) {
        pixels()[top * width() + left] = color;
      }
    } else {
      fillRect(left, top, thickness, thickness, color);
    }
    x += dx;
    y += dy;
  }
}

// The two short lines at the end of an arrow
template<typename Line>
static void arrowHead(float x1, float y1, float x2, float y2, Line line) {
  float dx = x2 - x1;
  float dy = y2 - y1;
  float length = std::sqrt(dx * dx + dy * dy);
  if (!(length >= 3.0f)) {
    return;
  }
  float size = std::min(7.0f, 0.45f * length) / length;
  constexpr float cosine = 0.87f;
  constexpr float sine = 0.5f;
  line(x2 - size * (cosine * dx - sine * dy), y2 - size * (cosine * dy + sine * dx));
  line(x2 - size * (cosine * dx + sine * dy), y2 - size * (cosine * dy - sine * dx));
}

void Painter::arrow(float x1, float y1, float x2, float y2, KDColor color, int thickness) {
  line(x1, y1, x2, y2, color, thickness);
  arrowHead(x1, y1, x2, y2, [&](float x, float y) { line(x2, y2, x, y, color, thickness); });
}

void Painter::disc(float x, float y, float radius, KDColor color) {
  if (!(std::fabs(x) + std::fabs(y) < 1e4f)) {
    return;
  }
  int top = std::max(0, static_cast<int>(std::floor(y - radius)));
  int bottom = std::min(height() - 1, static_cast<int>(std::ceil(y + radius)));
  int left = std::max(0, static_cast<int>(std::floor(x - radius)));
  int right = std::min(width() - 1, static_cast<int>(std::ceil(x + radius)));
  for (int j = top; j <= bottom; j++) {
    for (int i = left; i <= right; i++) {
      float dx = i + 0.5f - x;
      float dy = j + 0.5f - y;
      if (dx * dx + dy * dy <= radius * radius) {
        pixels()[j * width() + i] = color;
      }
    }
  }
}

void Painter::circle(float x, float y, float radius, KDColor color, int thickness) {
  constexpr int k_sides = 40;
  float previousX = x + radius;
  float previousY = y;
  for (int k = 1; k <= k_sides; k++) {
    float angle = 2.0f * k_pi * k / k_sides;
    float nextX = x + radius * std::cos(angle);
    float nextY = y + radius * std::sin(angle);
    line(previousX, previousY, nextX, nextY, color, thickness);
    previousX = nextX;
    previousY = nextY;
  }
}

void Painter::text(const char * text, float x, float y, KDColor color, KDColor background) {
  KDFrameBuffer frameBuffer(pixels(), KDSize(width(), height()));
  KDFrameBufferContext context(&frameBuffer);
  context.drawString(text, KDPoint(static_cast<KDCoordinate>(x), static_cast<KDCoordinate>(y)), KDFont::SmallFont, color, background);
}

void Painter::axes() {
  const Window & w = m_window;
  planeLine(w.centerX - w.halfWidth(), 0.0f, w.centerX + w.halfWidth(), 0.0f, Color::Gray);
  planeLine(0.0f, w.centerY - w.halfHeight, 0.0f, w.centerY + w.halfHeight, Color::Gray);
}

void Painter::cursor(float x, float y) {
  float px = m_window.toX(x);
  float py = m_window.toY(y);
  circle(px, py, 5.0f, Color::Paper, 3);
  circle(px, py, 5.0f, Color::Ink);
  fillRect(static_cast<int>(px), static_cast<int>(py), 1, 1, Color::Ink);
}

SurfaceRenderer::Point Painter::project(Vector p) const {
  Vector q = (p - m_center) * m_scale;
  return m_renderer->project(q.x, q.y, q.z);
}

void Painter::segment(SurfaceRenderer::Point a, SurfaceRenderer::Point b, KDColor color, int thickness) {
  // Points far out of the cube would take forever
  constexpr float k_limit = 4000.0f;
  if (!(std::fabs(a.x) + std::fabs(a.y) + std::fabs(b.x) + std::fabs(b.y) < k_limit)) {
    return;
  }
  for (int k = 0; k < thickness; k++) {
    float dx = k % 2;
    float dy = k / 2;
    SurfaceRenderer::Point c = a;
    SurfaceRenderer::Point d = b;
    c.x += dx;
    d.x += dx;
    c.y += dy;
    d.y += dy;
    m_renderer->drawSegment(c, d, color, SurfaceRenderer::k_lineDepthBias);
    if (k == 0 && thickness > 1) {
      c.y += 1.0f;
      d.y += 1.0f;
      m_renderer->drawSegment(c, d, color, SurfaceRenderer::k_lineDepthBias);
    }
  }
}

static SurfaceRenderer::Point onTopIf(SurfaceRenderer::Point p, bool onTop) {
  if (onTop) {
    p.depth = SurfaceRenderer::k_maxDepth;
  }
  return p;
}

void Painter::spaceLine(Vector a, Vector b, KDColor color, int thickness, bool onTop) {
  if ((a + b).isFinite()) {
    segment(onTopIf(project(a), onTop), onTopIf(project(b), onTop), color, thickness);
  }
}

void Painter::spaceArrow(Vector a, Vector b, KDColor color, int thickness, bool onTop) {
  if (!(a + b).isFinite()) {
    return;
  }
  SurfaceRenderer::Point start = onTopIf(project(a), onTop);
  SurfaceRenderer::Point end = onTopIf(project(b), onTop);
  segment(start, end, color, thickness);
  arrowHead(start.x, start.y, end.x, end.y, [&](float x, float y) {
      SurfaceRenderer::Point p = end;
      p.x = x;
      p.y = y;
      segment(end, p, color, thickness);
    });
}

void Painter::spaceDisc(Vector p, float radius, KDColor color, bool onTop) {
  if (!p.isFinite()) {
    return;
  }
  SurfaceRenderer::Point c = onTopIf(project(p), onTop);
  // As a fan of triangles, so as to be hidden by what is in front
  c.depth = std::min(SurfaceRenderer::k_maxDepth, c.depth + 2 * SurfaceRenderer::k_lineDepthBias);
  constexpr int k_sides = 8;
  constexpr float cosines[] = {1.0f, 0.7071f, 0.0f, -0.7071f, -1.0f, -0.7071f, 0.0f, 0.7071f};
  for (int k = 0; k < k_sides; k++) {
    SurfaceRenderer::Point a = c;
    SurfaceRenderer::Point b = c;
    a.x += radius * cosines[k];
    a.y += radius * cosines[(k + 6) % 8];
    b.x += radius * cosines[(k + 1) % 8];
    b.y += radius * cosines[(k + 7) % 8];
    m_renderer->drawTriangle(c, a, b, color);
  }
}

void Painter::spaceAxes() {
  Vector center = m_center;
  float scale = m_scale;
  setWorld({0.0f, 0.0f, 0.0f}, 1.0f);
  constexpr float o = -1.0f;
  constexpr float length = 0.45f;
  const Vector origin = {o, o, o};
  const struct { Vector end; const char * name; } axes[] = {
    {{o + length, o, o}, "x"},
    {{o, o + length, o}, "y"},
    {{o, o, o + length}, "z"}
  };
  for (int k = 0; k < 3; k++) {
    spaceArrow(origin, axes[k].end, Color::Gray);
    SurfaceRenderer::Point p = project(origin + (axes[k].end - origin) * 1.25f);
    text(axes[k].name, p.x - 3.0f, p.y - 7.0f, Color::Ink);
  }
  setWorld(center, scale);
}

Vector Painter::towardsCamera() const {
  return {
    std::cos(m_camera.elevation) * std::cos(m_camera.azimuth),
    std::cos(m_camera.elevation) * std::sin(m_camera.azimuth),
    std::sin(m_camera.elevation)
  };
}

}
