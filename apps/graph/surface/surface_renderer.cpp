#include "surface_renderer.h"
#include <kandinsky/font.h>
#include <kandinsky/framebuffer.h>
#include <kandinsky/framebuffer_context.h>
#include <algorithm>
#include <assert.h>
#include <cmath>
#include <string.h>

namespace Graph {

constexpr float SurfaceCamera::k_maxElevation;
constexpr float SurfaceCamera::k_minMagnification;
constexpr float SurfaceCamera::k_maxMagnification;
constexpr int32_t SurfaceRenderer::k_maxDepth;
constexpr int32_t SurfaceRenderer::k_lineDepthBias;

static uint16_t sDepthBuffer[SurfaceRenderer::k_maxWidth * SurfaceRenderer::k_maxHeight];

void SurfaceCamera::rotate(float deltaAzimuth, float deltaElevation) {
  constexpr float twoPi = 2.0f * static_cast<float>(M_PI);
  azimuth = std::fmod(azimuth + deltaAzimuth, twoPi);
  elevation = std::max(-k_maxElevation, std::min(k_maxElevation, elevation + deltaElevation));
}

void SurfaceCamera::magnify(float ratio) {
  magnification = std::max(k_minMagnification, std::min(k_maxMagnification, magnification * ratio));
}

SurfaceRenderer::SurfaceRenderer(KDColor * pixels, KDSize size, SurfaceCamera camera, float eyeOffset, float halfHeight) :
  m_pixels(pixels),
  m_width(size.width()),
  m_height(size.height()),
  m_eyeOffset(eyeOffset),
  m_halfHeight(halfHeight),
  m_scale(halfHeight > k_halfHeight ? k_cubeScale : 1.0f),
  m_focal(1.2f * size.height()),
  m_magnification(camera.magnification),
  m_sinAzimuth(std::sin(camera.azimuth)),
  m_cosAzimuth(std::cos(camera.azimuth)),
  m_sinElevation(std::sin(camera.elevation)),
  m_cosElevation(std::cos(camera.elevation))
{
  assert(m_width <= k_maxWidth && m_height <= k_maxHeight);
}

SurfaceRenderer::Point SurfaceRenderer::project(float x, float y, float z) const {
  x *= m_scale;
  y *= m_scale;
  z *= m_scale;
  float right = -m_sinAzimuth * x + m_cosAzimuth * y;
  float towardsCamera = m_cosAzimuth * x + m_sinAzimuth * y;
  float up = m_cosElevation * z - m_sinElevation * towardsCamera;
  float distance = k_distance - (m_cosElevation * towardsCamera + m_sinElevation * z);
  float inverseDistance = 1.0f / distance;
  /* The magnification enlarges the image, but not the parallax: it would soon
   * be too large for the eyes to merge the images. */
  float scale = m_focal * m_magnification * inverseDistance;
  float parallax = m_focal * m_eyeOffset * (1.0f / k_distance - inverseDistance);
  constexpr float minInverse = 1.0f / k_maxDistance;
  constexpr float maxInverse = 1.0f / k_minDistance;
  float depth = (inverseDistance - minInverse) / (maxInverse - minInverse);
  Point result;
  result.x = 0.5f * m_width + right * scale + parallax;
  result.y = k_verticalCenter * m_height - up * scale;
  result.depth = static_cast<int32_t>(k_maxDepth * std::max(0.0f, std::min(1.0f, depth)));
  result.isDefined = true;
  return result;
}

void SurfaceRenderer::drawTriangle(const Point & a, const Point & b, const Point & c, KDColor color) {
  /* Pixel (i, j) is drawn if its center (i+0.5, j+0.5) is in the triangle. The
   * mesh is dense, so most triangles only span a few pixels per row. */
  float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
  if (area == 0.0f) {
    return;
  }
  const Point * v[3] = {&a, &b, &c};
  std::sort(v, v + 3, [](const Point * p, const Point * q) { return p->y < q->y; });
  int top = std::max(0, static_cast<int>(std::ceil(v[0]->y - 0.5f)));
  int bottom = std::min(m_height, static_cast<int>(std::ceil(v[2]->y - 0.5f)));
  if (top >= bottom) {
    return;
  }
  // The depth is an affine function of the position on the screen
  float inverseArea = 1.0f / area;
  float depthB = static_cast<float>(b.depth - a.depth);
  float depthC = static_cast<float>(c.depth - a.depth);
  float depthPerX = (depthB * (c.y - a.y) - depthC * (b.y - a.y)) * inverseArea;
  float depthPerY = (depthC * (b.x - a.x) - depthB * (c.x - a.x)) * inverseArea;
  float slopeLong = (v[2]->x - v[0]->x) / (v[2]->y - v[0]->y);
  float slopeTop = v[1]->y > v[0]->y ? (v[1]->x - v[0]->x) / (v[1]->y - v[0]->y) : 0.0f;
  float slopeBottom = v[2]->y > v[1]->y ? (v[2]->x - v[1]->x) / (v[2]->y - v[1]->y) : 0.0f;
  int32_t minDepth = std::min(a.depth, std::min(b.depth, c.depth));
  int32_t maxDepth = std::max(a.depth, std::max(b.depth, c.depth));
  for (int j = top; j < bottom; j++) {
    float y = j + 0.5f;
    float x1 = v[0]->x + (y - v[0]->y) * slopeLong;
    float x2 = y < v[1]->y ? v[0]->x + (y - v[0]->y) * slopeTop : v[1]->x + (y - v[1]->y) * slopeBottom;
    if (x1 > x2) {
      std::swap(x1, x2);
    }
    int left = std::max(0, static_cast<int>(std::ceil(x1 - 0.5f)));
    int right = std::min(m_width, static_cast<int>(std::ceil(x2 - 0.5f)));
    if (left >= right) {
      continue;
    }
    float depth = a.depth + (left + 0.5f - a.x) * depthPerX + (y - a.y) * depthPerY;
    uint16_t * depthPixel = sDepthBuffer + j * m_width + left;
    KDColor * pixel = m_pixels + j * m_width + left;
    for (int i = left; i < right; i++) {
      // Slivers have huge gradients, do not let rounding errors escape
      int32_t d = std::max(minDepth, std::min(maxDepth, static_cast<int32_t>(depth)));
      if (d > *depthPixel) {
        *depthPixel = d;
        *pixel = color;
      }
      depth += depthPerX;
      depthPixel++;
      pixel++;
    }
  }
}

void SurfaceRenderer::drawSegment(const Point & a, const Point & b, KDColor color, int32_t depthBias) {
  float dx = b.x - a.x;
  float dy = b.y - a.y;
  int steps = static_cast<int>(std::ceil(std::max(std::fabs(dx), std::fabs(dy))));
  if (steps == 0) {
    return;
  }
  float inverseSteps = 1.0f / steps;
  float x = a.x;
  float y = a.y;
  float depth = static_cast<float>(a.depth + depthBias);
  dx *= inverseSteps;
  dy *= inverseSteps;
  float dDepth = (b.depth - a.depth) * inverseSteps;
  for (int k = 0; k <= steps; k++) {
    if (x >= 0.0f && y >= 0.0f && x < m_width && y < m_height) {
      int index = static_cast<int>(y) * m_width + static_cast<int>(x);
      if (depth >= sDepthBuffer[index]) {
        // The depth buffer is left alone, so that lines never hide each other
        m_pixels[index] = color;
      }
    }
    x += dx;
    y += dy;
    depth += dDepth;
  }
}

void SurfaceRenderer::drawLabel(const char * text, const Point & point, float directionX, float directionY, Style style) {
  /* Put the label next to the point, on the side given by the direction, which
   * must be a unit vector. */
  const KDFont * font = KDFont::SmallFont;
  KDSize size = font->stringSize(text);
  constexpr float margin = 4.0f;
  float x = point.x + directionX * (0.5f * size.width() + margin) - 0.5f * size.width();
  float y = point.y + directionY * (0.5f * size.height() + margin) - 0.5f * size.height();
  KDFrameBuffer frameBuffer(m_pixels, KDSize(m_width, m_height));
  KDFrameBufferContext context(&frameBuffer);
  context.drawString(text, KDPoint(std::round(x), std::round(y)), font, style.text, style.background);
}

void SurfaceRenderer::clear(KDColor color) {
  std::fill(m_pixels, m_pixels + m_width * m_height, color);
  memset(sDepthBuffer, 0, m_width * m_height * sizeof(uint16_t));
}

void SurfaceRenderer::drawBackground(Style style, Labels labels) {
  clear(style.background);

  // Labels first: everything else is drawn on top of them
  // The floor edges that are the closest to the camera
  float nearX = m_cosAzimuth >= 0.0f ? 1.0f : -1.0f;
  float nearY = m_sinAzimuth >= 0.0f ? 1.0f : -1.0f;
  Point center = project(0.0f, 0.0f, -m_halfHeight);
  struct {
    const char * text;
    float x;
    float y;
  } floorLabels[] = {
    {labels.xMin, -0.9f, nearY}, {"x", 0.0f, nearY}, {labels.xMax, 0.9f, nearY},
    {labels.yMin, nearX, -0.9f}, {"y", nearX, 0.0f}, {labels.yMax, nearX, 0.9f},
  };
  for (int i = 0; i < 6; i++) {
    // Push the labels outside of the floor, perpendicularly to its edge
    bool alongX = i < 3;
    Point p = project(floorLabels[i].x, floorLabels[i].y, -m_halfHeight);
    Point inside = project(alongX ? floorLabels[i].x : 0.0f, alongX ? 0.0f : floorLabels[i].y, -m_halfHeight);
    float dx = p.x - inside.x;
    float dy = p.y - inside.y;
    float norm = std::sqrt(dx * dx + dy * dy);
    if (norm < 1.0f) {
      dx = 0.0f;
      dy = p.y >= center.y ? 1.0f : -1.0f;
      norm = 1.0f;
    }
    drawLabel(floorLabels[i].text, p, dx / norm, dy / norm, style);
  }

  // The vertical axis stands on the leftmost corner of the floor
  constexpr float corners[4][2] = {{-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}};
  int leftmost = 0;
  Point floor[4];
  for (int i = 0; i < 4; i++) {
    floor[i] = project(corners[i][0], corners[i][1], -m_halfHeight);
    /* Compare without parallax nor perspective, so that both eyes choose the
     * same corner. */
    if (-m_sinAzimuth * corners[i][0] + m_cosAzimuth * corners[i][1] < -m_sinAzimuth * corners[leftmost][0] + m_cosAzimuth * corners[leftmost][1]) {
      leftmost = i;
    }
  }
  float zAxisX = corners[leftmost][0];
  float zAxisY = corners[leftmost][1];
  Point zBottom = floor[leftmost];
  Point zTop = project(zAxisX, zAxisY, m_halfHeight);
  if (m_cosElevation > 0.4f) {
    // Seen from above, the vertical axis is too short to be labeled
    drawLabel(labels.zMin, project(zAxisX, zAxisY, -0.65f * m_halfHeight), -1.0f, 0.0f, style);
    drawLabel("z", project(zAxisX, zAxisY, 0.0f), -1.0f, 0.0f, style);
    drawLabel(labels.zMax, project(zAxisX, zAxisY, 0.95f * m_halfHeight), -1.0f, 0.0f, style);
  }

  // Lines leave no trace in the depth buffer: surfaces are drawn over them
  for (int i = 0; i < 4; i++) {
    drawSegment(floor[i], floor[(i + 1) % 4], style.frame, 0);
  }
  drawSegment(zBottom, zTop, style.frame, 0);
}

void SurfaceRenderer::drawMesh(const SurfaceMesh * mesh, float zMin, float zMax) {
  constexpr int n = SurfaceMesh::k_numberOfPoints;
  static Point points[n][n];
  float zScale = 2.0f * m_halfHeight / (zMax - zMin);
  float zCenter = 0.5f * (zMin + zMax);
  constexpr float step = 2.0f / SurfaceMesh::k_numberOfTiles;
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      float value = mesh->value(i, j);
      if (std::isfinite(value)) {
        // Flatten what is out of range against the top or bottom of the box
        value = std::max(zMin, std::min(zMax, value));
        points[i][j] = project(-1.0f + j * step, -1.0f + i * step, (value - zCenter) * zScale);
      } else {
        points[i][j].isDefined = false;
      }
    }
  }

  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - 1; j++) {
      const Point & a = points[i][j];
      const Point & b = points[i][j + 1];
      const Point & c = points[i + 1][j];
      const Point & d = points[i + 1][j + 1];
      if (!a.isDefined || !b.isDefined || !c.isDefined || !d.isDefined) {
        continue;
      }
      // Leave a hole where the surface goes through the top or the bottom
      float values[] = {mesh->value(i, j), mesh->value(i, j + 1), mesh->value(i + 1, j), mesh->value(i + 1, j + 1)};
      if (*std::min_element(values, values + 4) > zMax || *std::max_element(values, values + 4) < zMin) {
        continue;
      }
      KDColor color = mesh->tileColor(i, j);
      drawTriangle(a, b, c, color);
      drawTriangle(b, d, c, color);
    }
  }

  for (int i = 0; i < n; i += k_tilesBetweenLines) {
    for (int j = 0; j < n - 1; j++) {
      for (bool alongX : {true, false}) {
        const Point & p = alongX ? points[i][j] : points[j][i];
        const Point & q = alongX ? points[i][j + 1] : points[j + 1][i];
        float zp = alongX ? mesh->value(i, j) : mesh->value(j, i);
        float zq = alongX ? mesh->value(i, j + 1) : mesh->value(j + 1, i);
        if (p.isDefined && q.isDefined && std::min(zp, zq) <= zMax && std::max(zp, zq) >= zMin) {
          drawSegment(p, q, mesh->lineColor(), k_lineDepthBias);
        }
      }
    }
  }
}

void SurfaceRenderer::drawPoint(float x, float y, float z, KDColor color) {
  // A disc facing the camera, with a white border to tell it from the surface
  constexpr float k_radius = 3.0f;
  constexpr float k_borderWidth = 1.0f;
  Point center = project(x, y, z);
  // Half of the disc would be behind a surface that goes through its center
  int32_t depth = std::min(k_maxDepth, center.depth + 3 * k_lineDepthBias);
  constexpr float outerRadius = k_radius + k_borderWidth;
  int top = std::max(0, static_cast<int>(std::floor(center.y - outerRadius)));
  int bottom = std::min(m_height, static_cast<int>(std::ceil(center.y + outerRadius)));
  int left = std::max(0, static_cast<int>(std::floor(center.x - outerRadius)));
  int right = std::min(m_width, static_cast<int>(std::ceil(center.x + outerRadius)));
  for (int j = top; j < bottom; j++) {
    for (int i = left; i < right; i++) {
      float dx = i + 0.5f - center.x;
      float dy = j + 0.5f - center.y;
      float squaredDistance = dx * dx + dy * dy;
      int index = j * m_width + i;
      if (squaredDistance <= outerRadius * outerRadius && depth >= sDepthBuffer[index]) {
        sDepthBuffer[index] = depth;
        m_pixels[index] = squaredDistance <= k_radius * k_radius ? color : KDColorWhite;
      }
    }
  }
}

void SurfaceRenderer::drawStem(float x, float y, float z, float zEnd, KDColor color) {
  drawSegment(project(x, y, z), project(x, y, zEnd), color, k_lineDepthBias);
}

void SurfaceRenderer::drawMesh(const EquationMesh * mesh) {
  assert(m_halfHeight == k_cubeHalfHeight);
  static Point points[EquationMesh::k_maxNumberOfVertices];
  constexpr float scale = 1.0f / EquationMesh::k_unit;
  for (int i = 0; i < mesh->numberOfVertices(); i++) {
    const EquationMesh::Vertex & v = mesh->vertices()[i];
    points[i] = project(scale * v.x, scale * v.y, scale * v.z);
  }
  for (int i = 0; i < mesh->numberOfQuadrilaterals(); i++) {
    const EquationMesh::Quadrilateral & q = mesh->quadrilaterals()[i];
    drawTriangle(points[q.vertices[0]], points[q.vertices[1]], points[q.vertices[2]], q.color);
    drawTriangle(points[q.vertices[0]], points[q.vertices[2]], points[q.vertices[3]], q.color);
  }
  for (int i = 0; i < mesh->numberOfSegments(); i++) {
    const EquationMesh::Segment & s = mesh->segments()[i];
    drawSegment(project(scale * s.a.x, scale * s.a.y, scale * s.a.z), project(scale * s.b.x, scale * s.b.y, scale * s.b.z), s.color, k_lineDepthBias);
  }
}

}
