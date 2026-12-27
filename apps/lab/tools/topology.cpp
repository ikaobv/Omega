#include "tools.h"
#include "../parametric_surface.h"
#include <algorithm>
#include <assert.h>
#include <string.h>

/* Topology: homotopies, Euler characteristic, conformal maps and knots. */

namespace Lab {

// Goes back and forth between 0 and 1, and waits at both ends
class BackAndForth {
public:
  BackAndForth() : m_direction(1.0f), m_pause(0.0f) {}
  float next(float t, float step) {
    if (m_pause > 0.0f) {
      m_pause -= step;
      return t;
    }
    t += m_direction * step;
    if (t >= 1.0f || t <= 0.0f) {
      t = t >= 1.0f ? 1.0f : 0.0f;
      m_direction = t == 0.0f ? 1.0f : -1.0f;
      m_pause = 0.2f;
    }
    return t;
  }
private:
  float m_direction;
  float m_pause;
};

/* Homotopy: x0(s), y0(s), x1(s), y1(s), z0(x,y), z1(x,y) | kind, t, range */

class HomotopyTool : public Tool {
public:
  enum class Kind {
    Curves,
    Graphs,
    SphereToCube
  };
  HomotopyTool() { m_isPlaying = true; }
  static bool UsesText(const Settings * settings, int index) {
    Kind kind = static_cast<Kind>(settings->choice(0));
    return kind == Kind::Curves ? index < 4 : (kind == Kind::Graphs && index >= 4);
  }
  static bool UsesValue(const Settings * settings, int index) { return index < 2 || static_cast<Kind>(settings->choice(0)) != Kind::SphereToCube; }
  bool isFlat() const override { return kind() == Kind::Curves; }
  void settingsDidChange() override { setHalfHeight(value(2)); }
  void drawBackground(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->axes();
    drawCurve(painter, 0.0f, KDColor::RGB24(0xA0B8E8), 2);
    drawCurve(painter, 1.0f, KDColor::RGB24(0xE8B0B0), 2);
  }
  void draw(Painter * painter) const override {
    if (isFlat()) {
      // Some points along with their path
      constexpr int k_paths = 24;
      for (int i = 0; i < k_paths; i++) {
        float s = 2.0f * k_pi * i / k_paths;
        Vector a = curvePoint(s, 0.0f);
        Vector b = curvePoint(s, value(1));
        painter->planeLine(a.x, a.y, b.x, b.y, Color::LightGray);
      }
      drawCurve(painter, value(1), color(value(1)), 3);
      painter->disc(painter->window().toX(0.0f), painter->window().toY(0.0f), 3.0f, Color::Ink);
      return;
    }
    painter->clear(Color::Paper);
    painter->spaceAxes();
    float size = kind() == Kind::Graphs ? value(2) : 1.0f;
    painter->setWorld({0.0f, 0.0f, 0.0f}, 0.95f / size);
    constexpr int n = k_tiles;
    int faces = kind() == Kind::Graphs ? 1 : 6;
    static Vector points[n + 1][n + 1];
    for (int face = 0; face < faces; face++) {
      for (int i = 0; i <= n; i++) {
        for (int j = 0; j <= n; j++) {
          points[i][j] = surfacePoint(face, 2.0f * i / n - 1.0f, 2.0f * j / n - 1.0f, size);
        }
      }
      for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
          Vector a = points[i][j];
          Vector b = points[i + 1][j];
          Vector c = points[i][j + 1];
          Vector d = points[i + 1][j + 1];
          if (!(a + b + c + d).isFinite()) {
            continue;
          }
          KDColor tile = Color::Shade(Color::Mix(color(value(1)), Color::Paper, 0.3f), (d - a).cross(c - b));
          painter->triangle(a, b, c, tile);
          painter->triangle(b, d, c, tile);
          KDColor lineColor = Color::Mix(tile, KDColorBlack, 0.4f);
          if (j % 3 == 0) {
            painter->spaceLine(a, b, lineColor);
          }
          if (i % 3 == 0) {
            painter->spaceLine(a, c, lineColor);
          }
        }
      }
    }
  }
  void describe(Text * text) const override {
    text->addValue("t", value(1), 3);
    if (isFlat()) {
      bool isDefined;
      int turns = turnsAroundOrigin(value(1), &isDefined);
      text->add(I18n::Message::LabTurnsAroundOrigin).add(": ");
      if (isDefined) {
        text->add(turns);
      } else {
        text->add(I18n::Message::LabGoesThroughOrigin);
      }
    } else {
      text->add("H=(1-t)A+tB");
    }
  }
  bool animate(float seconds) override {
    if (!m_isPlaying) {
      return false;
    }
    setValue(1, m_motion.next(value(1), 0.25f * seconds));
    return true;
  }
private:
  static constexpr int k_tiles = 24;
  Kind kind() const { return static_cast<Kind>(choice(0)); }
  static KDColor color(float t) { return Color::Mix(Color::Blue, Color::Red, t); }
  Vector curvePoint(float s, float t) const {
    return {(1.0f - t) * evaluate(0, s) + t * evaluate(2, s), (1.0f - t) * evaluate(1, s) + t * evaluate(3, s), 0.0f};
  }
  void drawCurve(Painter * painter, float t, KDColor color, int thickness) const {
    constexpr int k_segments = 160;
    Vector previous = curvePoint(0.0f, t);
    for (int i = 1; i <= k_segments; i++) {
      Vector next = curvePoint(2.0f * k_pi * i / k_segments, t);
      painter->planeLine(previous.x, previous.y, next.x, next.y, color, thickness);
      previous = next;
    }
  }
  /* The number of turns can't change as long as the curve does not go through
   * the origin. */
  int turnsAroundOrigin(float t, bool * isDefined) const {
    constexpr int k_segments = 400;
    Vector previous = curvePoint(0.0f, t);
    float angle = 0.0f;
    *isDefined = true;
    for (int i = 1; i <= k_segments; i++) {
      Vector next = curvePoint(2.0f * k_pi * i / k_segments, t);
      if (!(next.norm() > 0.01f * value(2))) {
        *isDefined = false;
        return 0;
      }
      angle += std::atan2(previous.x * next.y - previous.y * next.x, previous.x * next.x + previous.y * next.y);
      previous = next;
    }
    return static_cast<int>(std::round(angle / (2.0f * k_pi)));
  }
  Vector surfacePoint(int face, float a, float b, float size) const {
    float t = value(1);
    if (kind() == Kind::Graphs) {
      float x = size * a;
      float y = size * b;
      return {x, y, clamp((1.0f - t) * evaluate(4, x, y) + t * evaluate(5, x, y), -2.0f * size, 2.0f * size)};
    }
    // The cube, and the sphere on which it is projected from the center
    float side = face % 2 == 0 ? 1.0f : -1.0f;
    Vector cube = face / 2 == 0 ? Vector{side, a, b} : (face / 2 == 1 ? Vector{b, side, a} : Vector{a, b, side});
    return cube.unit() * (1.0f - t) + cube * (0.8f * t);
  }
  BackAndForth m_motion;
};

Tool * BuildHomotopy(void * buffer) { return Build<HomotopyTool>(buffer); }

/* Euler characteristic: | shape, subdivisions, triangles in percent */

class EulerTool : public Tool {
public:
  EulerTool() : m_shape(-1), m_subdivisions(0) {}
  bool isFlat() const override { return false; }
  void settingsDidChange() override {
    if (m_shape != choice(0) || m_subdivisions != choice(1)) {
      m_shape = choice(0);
      m_subdivisions = choice(1);
      triangulate();
    }
    count();
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->setWorld({0.0f, 0.0f, 0.0f}, 0.95f);
    int n = numberOfDrawnTriangles();
    for (int k = 0; k < n; k++) {
      Vector a = m_corners[k][0];
      Vector b = m_corners[k][1];
      Vector c = m_corners[k][2];
      painter->triangle(a, b, c, Color::Shade(k == n - 1 && n < m_numberOfTriangles ? Color::Orange : KDColor::RGB24(0x98D0C0), (b - a).cross(c - a)));
    }
    for (int k = 0; k < n; k++) {
      for (int e = 0; e < 3; e++) {
        painter->spaceLine(m_corners[k][e], m_corners[k][(e + 1) % 3], Color::Ink);
      }
    }
    // Vertices would hide a dense mesh
    if (m_numberOfTriangles <= 300) {
      for (int k = 0; k < n; k++) {
        for (int e = 0; e < 3; e++) {
          painter->spaceDisc(m_corners[k][e], 2.0f, Color::Red);
        }
      }
    }
  }
  void describe(Text * text) const override {
    text->add("V=").add(m_vertices).add("  E=").add(m_edges).add("  F=").add(m_faces).add("  V-E+F=").add(m_vertices - m_edges + m_faces).add("  ");
    if (numberOfDrawnTriangles() == m_numberOfTriangles) {
      constexpr I18n::Message explanations[] = {I18n::Message::LabEulerSphere, I18n::Message::LabEulerTorus, I18n::Message::LabEulerDoubleTorus, I18n::Message::LabEulerOther, I18n::Message::LabEulerOther, I18n::Message::LabEulerOther, I18n::Message::LabEulerDisc};
      text->add(explanations[m_shape]);
    }
  }
  bool animate(float seconds) override {
    if (!m_isPlaying) {
      return false;
    }
    float next = value(2) + 12.0f * seconds;
    if (next >= 100.0f) {
      next = 100.0f;
      m_isPlaying = false;
    }
    setValue(2, next);
    count();
    return true;
  }
  void action() override {
    m_isPlaying = !m_isPlaying;
    if (m_isPlaying && value(2) >= 100.0f) {
      setValue(2, 0.0f);
      count();
    }
  }
private:
  enum class Shape {
    Sphere,
    Torus,
    DoubleTorus,
    Cylinder,
    MoebiusStrip,
    KleinBottle,
    Disc
  };
  struct Triangle {
    int16_t vertices[3];
  };
  static constexpr int k_maxNumberOfTriangles = 2400;
  static constexpr int k_maxNumberOfVertices = 1400;
  // Twice the maximal number of edges, which is 3F/2 for closed surfaces
  static constexpr int k_hashSize = 8192;

  int numberOfDrawnTriangles() const { return std::min(m_numberOfTriangles, static_cast<int>(std::ceil(m_numberOfTriangles * value(2) / 100.0f))); }
  void addTriangle(int a, int b, int c, Vector pa, Vector pb, Vector pc) {
    // At the poles of the sphere, some triangles have a side of null length
    if (a == b || b == c || a == c) {
      return;
    }
    assert(m_numberOfTriangles < k_maxNumberOfTriangles && a < k_maxNumberOfVertices && b < k_maxNumberOfVertices && c < k_maxNumberOfVertices);
    m_triangles[m_numberOfTriangles] = {{static_cast<int16_t>(a), static_cast<int16_t>(b), static_cast<int16_t>(c)}};
    m_corners[m_numberOfTriangles][0] = pa;
    m_corners[m_numberOfTriangles][1] = pb;
    m_corners[m_numberOfTriangles++][2] = pc;
  }
  void triangulate() {
    m_numberOfTriangles = 0;
    if (static_cast<Shape>(m_shape) == Shape::DoubleTorus) {
      triangulateBlocks();
      return;
    }
    constexpr ParametricSurface::Kind kinds[] = {ParametricSurface::Kind::Sphere, ParametricSurface::Kind::Torus, ParametricSurface::Kind::Torus, ParametricSurface::Kind::Cylinder, ParametricSurface::Kind::MoebiusStrip, ParametricSurface::Kind::KleinFigureEight, ParametricSurface::Kind::Disc};
    ParametricSurface surface;
    surface.set(kinds[m_shape], 1.0f);
    int nu = 2 * m_subdivisions;
    int nv = m_subdivisions;
    for (int j = 0; j < nv; j++) {
      for (int i = 0; i < nu; i++) {
        auto point = [&](int k, int l) { return surface.point(static_cast<float>(k) / nu, static_cast<float>(l) / nv); };
        int a = vertexIndex(i, j, nu, nv);
        int b = vertexIndex(i + 1, j, nu, nv);
        int c = vertexIndex(i, j + 1, nu, nv);
        int d = vertexIndex(i + 1, j + 1, nu, nv);
        addTriangle(a, b, c, point(i, j), point(i + 1, j), point(i, j + 1));
        addTriangle(b, d, c, point(i + 1, j), point(i + 1, j + 1), point(i, j + 1));
      }
    }
  }
  // Points of the grid which are the same on the surface have the same index
  int vertexIndex(int i, int j, int nu, int nv) const {
    Shape shape = static_cast<Shape>(m_shape);
    bool wrapsV = shape == Shape::Torus || shape == Shape::KleinBottle;
    if (i == nu) {
      i = 0;
      if (shape == Shape::MoebiusStrip || shape == Shape::KleinBottle) {
        j = nv - j;
      }
    }
    if (wrapsV) {
      j %= nv;
    }
    bool isPole = (shape == Shape::Sphere && (j == 0 || j == nv)) || (shape == Shape::Disc && j == 0);
    return j * nu + (isPole ? 0 : i);
  }
  void triangulateBlocks() {
    // A plate with two holes, made of 5x3 cubes
    constexpr int k_columns = 5;
    constexpr int k_rows = 3;
    auto isFilled = [](int x, int y, int z) {
      return x >= 0 && x < k_columns && y >= 0 && y < k_rows && z == 0 && !(y == 1 && (x == 1 || x == 3));
    };
    int n = std::max(1, m_subdivisions / 4);
    int sizeX = k_columns * n + 1;
    int sizeY = k_rows * n + 1;
    static int16_t indexes[(k_columns * 3 + 1) * (k_rows * 3 + 1) * 4];
    assert(n <= 3);
    memset(indexes, -1, sizeof(indexes));
    int numberOfVertices = 0;
    auto vertex = [&](const int * p) {
      int16_t * index = indexes + (p[2] * sizeY + p[1]) * sizeX + p[0];
      if (*index < 0) {
        *index = numberOfVertices++;
      }
      return static_cast<int>(*index);
    };
    auto point = [&](const int * p) {
      constexpr float scale = 0.4f;
      return Vector{scale * (static_cast<float>(p[0]) / n - 0.5f * k_columns), scale * (static_cast<float>(p[1]) / n - 0.5f * k_rows), scale * (static_cast<float>(p[2]) / n - 0.5f)};
    };
    for (int cube = 0; cube < k_columns * k_rows; cube++) {
      int position[3] = {cube % k_columns, cube / k_columns, 0};
      if (!isFilled(position[0], position[1], 0)) {
        continue;
      }
      for (int face = 0; face < 6; face++) {
        int axis = face / 2;
        int neighbor[3] = {position[0], position[1], position[2]};
        neighbor[axis] += face % 2 == 0 ? 1 : -1;
        if (isFilled(neighbor[0], neighbor[1], neighbor[2])) {
          continue;
        }
        int u = (axis + 1) % 3;
        int v = (axis + 2) % 3;
        for (int k = 0; k < n * n; k++) {
          int corners[4][3];
          for (int c = 0; c < 4; c++) {
            corners[c][axis] = (position[axis] + (face % 2 == 0)) * n;
            corners[c][u] = position[u] * n + k % n + c % 2;
            corners[c][v] = position[v] * n + k / n + c / 2;
          }
          int i0 = vertex(corners[0]);
          int i1 = vertex(corners[1]);
          int i2 = vertex(corners[2]);
          int i3 = vertex(corners[3]);
          addTriangle(i0, i1, i2, point(corners[0]), point(corners[1]), point(corners[2]));
          addTriangle(i1, i3, i2, point(corners[1]), point(corners[3]), point(corners[2]));
        }
      }
    }
  }
  // Really count, without any formula
  void count() {
    static bool isVertexUsed[k_maxNumberOfVertices];
    static int32_t edges[k_hashSize];
    memset(isVertexUsed, 0, sizeof(isVertexUsed));
    memset(edges, -1, sizeof(edges));
    m_vertices = 0;
    m_edges = 0;
    m_faces = numberOfDrawnTriangles();
    for (int k = 0; k < m_faces; k++) {
      for (int e = 0; e < 3; e++) {
        int a = m_triangles[k].vertices[e];
        int b = m_triangles[k].vertices[(e + 1) % 3];
        if (!isVertexUsed[a]) {
          isVertexUsed[a] = true;
          m_vertices++;
        }
        int32_t key = std::min(a, b) * k_maxNumberOfVertices + std::max(a, b);
        int slot = (key * 31) & (k_hashSize - 1);
        while (edges[slot] >= 0 && edges[slot] != key) {
          slot = (slot + 1) & (k_hashSize - 1);
        }
        if (edges[slot] < 0) {
          edges[slot] = key;
          m_edges++;
        }
      }
    }
  }
  Triangle m_triangles[k_maxNumberOfTriangles];
  Vector m_corners[k_maxNumberOfTriangles][3];
  int m_numberOfTriangles;
  int m_shape;
  int m_subdivisions;
  int m_vertices;
  int m_edges;
  int m_faces;
};

Tool * BuildEuler(void * buffer) { return Build<EulerTool>(buffer); }

/* Conformal map: f(z) | t, range */

class ConformalMapTool : public Tool {
public:
  ConformalMapTool() { m_isPlaying = true; }
  void settingsDidChange() override {
    setHalfHeight(value(1));
    // Each plane has its half of the image
    float width = 0.5f * m_size.width() - 1.0f;
    float height = m_size.height();
    float halfHeight = value(1) * std::max(1.0f, height / width) * 1.05f;
    m_left = {0.0f, 0.0f, width, height, 0.0f, 0.0f, halfHeight};
    m_right = m_left;
    m_right.left = width + 2.0f;
    m_window = m_left;
    m_x = clamp(m_x, -value(1), value(1));
    m_y = clamp(m_y, -value(1), value(1));
    // Enough room for most of the image, whatever happens near a pole
    float sum = 0.0f;
    int n = 0;
    constexpr int k_samples = 15;
    for (int i = 0; i < k_samples * k_samples; i++) {
      std::complex<float> w = f(value(1) * std::complex<float>(2.0f * (i % k_samples) / (k_samples - 1) - 1.0f, 2.0f * (i / k_samples) / (k_samples - 1) - 1.0f));
      float size = std::max(std::fabs(w.real()), std::fabs(w.imag()));
      if (std::isfinite(size)) {
        sum += std::sqrt(size);
        n++;
      }
    }
    m_imageHalfHeight = n > 0 ? clamp(2.0f * sum * sum / (n * n), 1e-3f, 1e6f) : 1.0f;
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    // The scale of the image goes along with the deformation
    Window right = m_right;
    right.halfHeight = (1.0f - value(0)) * m_left.halfHeight + value(0) * std::max(m_imageHalfHeight, 1e-3f);
    // First the image, as it can go beyond its half
    drawPlane(painter, right, value(0));
    painter->fillRect(0, 0, static_cast<int>(m_right.left), painter->height(), Color::Paper);
    drawPlane(painter, m_left, 0.0f);
    painter->fillRect(static_cast<int>(m_right.left) - 2, 0, 2, painter->height(), Color::Gray);
    painter->text("z", 4.0f, 2.0f, Color::Ink);
    painter->text("w", m_right.left + 4.0f, 2.0f, Color::Ink);
  }
  void describe(Text * text) const override {
    std::complex<float> z(m_x, m_y);
    std::complex<float> derivative = this->derivative(z);
    std::complex<float> w = f(z);
    text->add("z=").addVector(m_x, m_y).add(" w=").addVector(w.real(), w.imag()).add(" ");
    if (!std::isfinite(std::abs(w))) {
      return;
    }
    text->addValue("|w'|", std::abs(derivative), 3);
    // Measured on the image, not deduced from the derivative
    float h = step();
    std::complex<float> a = f(z + h) - f(z - h);
    std::complex<float> b = f(z + std::complex<float>(0.0f, h)) - f(z - std::complex<float>(0.0f, h));
    float angle = std::arg(b / a) * 180.0f / k_pi;
    if (std::abs(derivative) < 0.02f) {
      text->add(I18n::Message::LabNotConformal);
    } else {
      text->add(I18n::Message::LabAngle).add("=").add(angle, 3).add("°");
    }
  }
  bool moveCursor(float dx, float dy) override {
    m_x = clamp(m_x + dx / m_left.scale(), -value(1), value(1));
    m_y = clamp(m_y + dy / m_left.scale(), -value(1), value(1));
    return true;
  }
  bool animate(float seconds) override {
    if (!m_isPlaying) {
      return false;
    }
    setValue(0, m_motion.next(value(0), 0.25f * seconds));
    return true;
  }
private:
  float step() const { return 5e-3f * value(1); }
  std::complex<float> f(std::complex<float> z) const { return formula(0)->evaluate(z); }
  std::complex<float> derivative(std::complex<float> z) const { return (f(z + step()) - f(z - step())) / (2.0f * step()); }
  void drawPlane(Painter * painter, const Window & window, float t) const {
    painter->setWindow(window);
    auto image = [&](float x, float y) {
      std::complex<float> z(x, y);
      return t == 0.0f ? z : (1.0f - t) * z + t * f(z);
    };
    painter->line(window.left, window.toY(0.0f), window.left + window.width, window.toY(0.0f), Color::LightGray);
    painter->line(window.toX(0.0f), 0.0f, window.toX(0.0f), window.height, Color::LightGray);
    constexpr int k_lines = 12;
    constexpr int k_segments = 48;
    for (int direction = 0; direction < 2; direction++) {
      for (int k = 0; k <= k_lines; k++) {
        float fixed = value(1) * (2.0f * k / k_lines - 1.0f);
        std::complex<float> previous;
        for (int i = 0; i <= k_segments; i++) {
          float moving = value(1) * (2.0f * i / k_segments - 1.0f);
          std::complex<float> w = direction == 0 ? image(moving, fixed) : image(fixed, moving);
          // Do not join points on both sides of a pole or of a cut
          if (i > 0 && std::abs(w - previous) < 0.7f * window.halfHeight) {
            KDColor color = direction == 0 ? Color::Red : Color::Blue;
            painter->planeLine(previous.real(), previous.imag(), w.real(), w.imag(), 2 * k == k_lines ? color : Color::Mix(color, Color::Paper, 0.35f));
          }
          previous = w;
        }
      }
    }
    // Two orthogonal directions
    std::complex<float> center = image(m_x, m_y);
    for (int direction = 0; direction < 2; direction++) {
      float h = step();
      std::complex<float> d = direction == 0 ? image(m_x + h, m_y) - image(m_x - h, m_y) : image(m_x, m_y + h) - image(m_x, m_y - h);
      float x = window.toX(center.real());
      float y = window.toY(center.imag());
      if (std::isfinite(std::abs(d)) && std::abs(d) > 0.0f && x >= window.left && x <= window.left + window.width) {
        d *= 24.0f / std::abs(d);
        painter->arrow(x, y, x + d.real(), y - d.imag(), direction == 0 ? Color::Orange : Color::Purple, 3);
      }
    }
    painter->disc(window.toX(center.real()), window.toY(center.imag()), 3.0f, Color::Ink);
  }
  Window m_left;
  Window m_right;
  float m_imageHalfHeight;
  BackAndForth m_motion;
};

Tool * BuildConformalMap(void * buffer) { return Build<ConformalMapTool>(buffer); }

/* Knots and links: x(t), y(t), z(t) | knot, p, q, thickness, deformation */

class KnotTool : public Tool {
public:
  KnotTool() : m_numberOfMarks(0) {}
  enum class Kind {
    Torus,
    FigureEight,
    Borromean,
    Custom
  };
  static bool UsesText(const Settings * settings, int index) { return static_cast<Kind>(settings->choice(0)) == Kind::Custom; }
  static bool UsesValue(const Settings * settings, int index) { return (index != 1 && index != 2) || static_cast<Kind>(settings->choice(0)) == Kind::Torus; }
  bool isFlat() const override { return false; }
  void settingsDidChange() override {
    int p = choice(1);
    int q = choice(2);
    Kind kind = static_cast<Kind>(choice(0));
    m_numberOfComponents = 1;
    if (kind == Kind::Borromean) {
      m_numberOfComponents = 3;
    } else if (kind == Kind::Torus) {
      // The greatest common divisor
      int a = p;
      int b = q;
      while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
      }
      m_numberOfComponents = a;
    }
    // A single short curve does not need all the points
    bool isLong = kind == Kind::Torus && p * q > 15;
    m_pointsPerComponent = k_maxNumberOfPoints / std::max(isLong ? 1 : 2, m_numberOfComponents);
    float size = 1e-3f;
    Vector center = {0.0f, 0.0f, 0.0f};
    int n = m_numberOfComponents * m_pointsPerComponent;
    for (int c = 0; c < m_numberOfComponents; c++) {
      for (int i = 0; i < m_pointsPerComponent; i++) {
        m_points[c * m_pointsPerComponent + i] = curve(kind, c, 2.0f * k_pi * i / m_pointsPerComponent, p, q);
        center = center + m_points[c * m_pointsPerComponent + i] * (1.0f / n);
      }
    }
    for (int i = 0; i < n; i++) {
      m_points[i] = m_points[i] - center;
      float distance = m_points[i].norm();
      size = std::isfinite(distance) ? std::max(size, distance) : size;
    }
    // Room for the thickness of the tube
    for (int i = 0; i < n; i++) {
      m_points[i] = towardsDefaultCamera(deform(m_points[i] * (0.95f / size)));
    }
    computeTubes();
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->setWorld({0.0f, 0.0f, 0.0f}, 1.0f);
    for (int c = 0; c < m_numberOfComponents; c++) {
      constexpr KDColor colors[] = {KDColor::RGB24(0x50A0E0), KDColor::RGB24(0xF0A030), KDColor::RGB24(0x60C070), KDColor::RGB24(0xD070B0), KDColor::RGB24(0xA0A0A0), KDColor::RGB24(0xE06050)};
      KDColor color = colors[c % 6];
      for (int i = 0; i < m_pointsPerComponent; i++) {
        int a = c * m_pointsPerComponent + i;
        int b = c * m_pointsPerComponent + (i + 1) % m_pointsPerComponent;
        for (int k = 0; k < k_sides; k++) {
          int l = (k + 1) % k_sides;
          Vector p1 = m_tube[a][k];
          Vector p2 = m_tube[b][(k + m_shift[c] * (b < a)) % k_sides];
          Vector p3 = m_tube[a][l];
          Vector p4 = m_tube[b][(l + m_shift[c] * (b < a)) % k_sides];
          if (!(p1 + p2 + p3 + p4).isFinite()) {
            continue;
          }
          KDColor tile = Color::Shade(color, (p1 + p3) * 0.5f - m_points[a]);
          painter->triangle(p1, p2, p3, tile);
          painter->triangle(p2, p4, p3, tile);
        }
      }
    }
    drawCrossings(painter);
  }
  void describe(Text * text) const override {
    text->add(I18n::Message::LabCrossingsSeen).add(": ").add(m_positiveCrossings + m_negativeCrossings).add(" (+").add(m_positiveCrossings).add(" -").add(m_negativeCrossings).add(")  ");
    text->add(I18n::Message::LabWrithe).add("=").add(m_positiveCrossings - m_negativeCrossings).add("  ");
    if (m_numberOfComponents > 1) {
      text->add(I18n::Message::LabLinking).add("=").add(m_linkingCrossings / 2).add("  ").add(I18n::Message::LabComponents).add(": ").add(m_numberOfComponents);
    }
  }
  bool animate(float seconds) override {
    if (!m_isPlaying) {
      return false;
    }
    setValue(4, m_motion.next(value(4), 0.25f * seconds));
    settingsDidChange();
    return true;
  }
  I18n::Message actionName() const override { return m_isPlaying ? I18n::Message::LabPause : I18n::Message::LabDeform; }
private:
  static constexpr int k_maxNumberOfPoints = 320;
  static constexpr int k_sides = 8;

  Vector curve(Kind kind, int component, float t, int p, int q) const {
    switch (kind) {
      case Kind::Torus:
      {
        // Turns p times around the axis and q times around the tube
        float a = p * t / m_numberOfComponents;
        float b = q * t / m_numberOfComponents + 2.0f * k_pi * component / p;
        float distance = 1.0f + 0.42f * std::cos(b);
        return {distance * std::cos(a), distance * std::sin(a), 0.42f * std::sin(b)};
      }
      case Kind::FigureEight:
      {
        float distance = 2.0f + std::cos(2.0f * t);
        return {distance * std::cos(3.0f * t), distance * std::sin(3.0f * t), std::sin(4.0f * t)};
      }
      case Kind::Borromean:
      {
        // Three ellipses in orthogonal planes
        float a = 1.0f * std::cos(t);
        float b = 0.52f * std::sin(t);
        Vector v = component == 0 ? Vector{a, b, 0.0f} : (component == 1 ? Vector{0.0f, a, b} : Vector{b, 0.0f, a});
        // Seen from (1, 1, 1), where the three of them look the same
        return {(v.x - v.y) * std::sqrt(0.5f), (v.x + v.y - 2.0f * v.z) * std::sqrt(1.0f / 6.0f), (v.x + v.y + v.z) * std::sqrt(1.0f / 3.0f)};
      }
      default:
        return {evaluate(0, t), evaluate(1, t), evaluate(2, t)};
    }
  }
  /* The whole space is deformed, by a function which has an inverse: no strand
   * can go through another one. */
  Vector deform(Vector v) const {
    float t = value(4);
    // Twist around the axis, then bend
    float angle = 2.2f * t * v.z + 1.2f * t * v.norm();
    float c = std::cos(angle);
    float s = std::sin(angle);
    Vector w = {c * v.x - s * v.y, s * v.x + c * v.y, v.z};
    w.z += 0.45f * t * std::sin(2.5f * w.x);
    w.y += 0.30f * t * std::sin(3.0f * w.z);
    return w * (1.0f / (1.0f + 0.3f * t));
  }
  /* The usual picture of a knot is seen from above. Turn it, for this to be the
   * first one. */
  static Vector towardsDefaultCamera(Vector v) {
    using Camera = Graph::SurfaceCamera;
    Vector towards = {
      std::cos(Camera::k_defaultElevation) * std::cos(Camera::k_defaultAzimuth),
      std::cos(Camera::k_defaultElevation) * std::sin(Camera::k_defaultAzimuth),
      std::sin(Camera::k_defaultElevation)
    };
    Vector right = {-std::sin(Camera::k_defaultAzimuth), std::cos(Camera::k_defaultAzimuth), 0.0f};
    return right * v.x + towards.cross(right) * v.y + towards * v.z;
  }
  void computeTubes() {
    float radius = value(3) / 100.0f;
    int n = m_pointsPerComponent;
    for (int c = 0; c < m_numberOfComponents; c++) {
      const Vector * points = m_points + c * n;
      Vector normal = {0.0f, 0.0f, 0.0f};
      Vector first = normal;
      for (int i = 0; i < n; i++) {
        Vector tangent = (points[(i + 1) % n] - points[(i + n - 1) % n]).unit();
        if (i == 0) {
          normal = std::fabs(tangent.z) < 0.8f ? Vector{0.0f, 0.0f, 1.0f} : Vector{1.0f, 0.0f, 0.0f};
        }
        // The section turns as little as possible from one point to the next
        normal = (normal - tangent * normal.dot(tangent)).unit();
        if (i == 0) {
          first = normal;
        }
        Vector binormal = tangent.cross(normal);
        for (int k = 0; k < k_sides; k++) {
          float angle = 2.0f * k_pi * k / k_sides;
          m_tube[c * n + i][k] = points[i] + (normal * std::cos(angle) + binormal * std::sin(angle)) * radius;
        }
      }
      // Join the closest sides at the end
      Vector tangent = (points[1] - points[n - 1]).unit();
      normal = (normal - tangent * normal.dot(tangent)).unit();
      float angle = std::atan2(first.cross(normal).dot(tangent), first.dot(normal));
      m_shift[c] = (static_cast<int>(std::round(angle * k_sides / (2.0f * k_pi))) + k_sides) % k_sides;
    }
  }
  /* A crossing is where a strand goes over another one, seen from the camera.
   * Their number depends on the point of view, but not the linking number. */
  void lookFrom(const Painter & painter) override {
    Vector right = painter.rightwards();
    Vector up = painter.upwards();
    Vector towards = painter.towardsCamera();
    int n = m_pointsPerComponent;
    int total = n * m_numberOfComponents;
    static Vector seen[k_maxNumberOfPoints];
    for (int i = 0; i < total; i++) {
      seen[i] = {m_points[i].dot(right), m_points[i].dot(up), m_points[i].dot(towards)};
    }
    auto next = [=](int i) { return i % n == n - 1 ? i - n + 1 : i + 1; };
    m_positiveCrossings = 0;
    m_negativeCrossings = 0;
    m_linkingCrossings = 0;
    m_numberOfMarks = 0;
    for (int i = 0; i < total; i++) {
      Vector a = seen[i];
      Vector da = seen[next(i)] - a;
      for (int j = i + 1; j < total; j++) {
        if (j == next(i) || i == next(j)) {
          continue;
        }
        Vector b = seen[j];
        // Most of the segments are far from each other
        if (std::fabs(a.x - b.x) > 0.2f || std::fabs(a.y - b.y) > 0.2f) {
          continue;
        }
        Vector db = seen[next(j)] - b;
        float cross = da.x * db.y - da.y * db.x;
        if (cross == 0.0f) {
          continue;
        }
        float s = ((b.x - a.x) * db.y - (b.y - a.y) * db.x) / cross;
        float t = ((b.x - a.x) * da.y - (b.y - a.y) * da.x) / cross;
        if (s < 0.0f || s >= 1.0f || t < 0.0f || t >= 1.0f) {
          continue;
        }
        bool firstIsOver = a.z + s * da.z > b.z + t * db.z;
        bool isPositive = (cross > 0.0f) == firstIsOver;
        (isPositive ? m_positiveCrossings : m_negativeCrossings)++;
        if (i / n != j / n) {
          m_linkingCrossings += isPositive ? 1 : -1;
        }
        Vector top = firstIsOver ? m_points[i] + (m_points[next(i)] - m_points[i]) * s : m_points[j] + (m_points[next(j)] - m_points[j]) * t;
        if (m_numberOfMarks < k_maxNumberOfMarks) {
          m_marks[m_numberOfMarks++] = {top, isPositive};
        }
      }
    }
  }
  static constexpr int k_maxNumberOfMarks = 128;
  struct Mark {
    Vector position;
    bool isPositive;
  };
  void drawCrossings(Painter * painter) const {
    for (int i = 0; i < m_numberOfMarks; i++) {
      // At the same depth, what is drawn first stays on top
      painter->spaceDisc(m_marks[i].position, 4.0f, m_marks[i].isPositive ? KDColor::RGB24(0x30E060) : KDColor::RGB24(0xF04040), true);
      painter->spaceDisc(m_marks[i].position, 5.5f, Color::Ink, true);
    }
  }
  Mark m_marks[k_maxNumberOfMarks];
  int m_numberOfMarks;
  Vector m_points[k_maxNumberOfPoints];
  Vector m_tube[k_maxNumberOfPoints][k_sides];
  int m_numberOfComponents;
  int m_pointsPerComponent;
  int m_shift[k_maxNumberOfPoints];
  BackAndForth m_motion;
  int m_positiveCrossings;
  int m_negativeCrossings;
  int m_linkingCrossings;
};

Tool * BuildKnot(void * buffer) { return Build<KnotTool>(buffer); }

bool HomotopyUsesText(const Settings * settings, int index) { return HomotopyTool::UsesText(settings, index); }
bool HomotopyUsesValue(const Settings * settings, int index) { return HomotopyTool::UsesValue(settings, index); }
bool KnotUsesText(const Settings * settings, int index) { return KnotTool::UsesText(settings, index); }
bool KnotUsesValue(const Settings * settings, int index) { return KnotTool::UsesValue(settings, index); }

}
