#include "tools.h"
#include "../parametric_surface.h"
#include <algorithm>
#include <assert.h>

/* Geometry of surfaces: geodesics, curvature, parallel transport, normals of
 * non-orientable surfaces and Morse theory. */

namespace Lab {

class SurfaceTool : public Tool {
public:
  bool isFlat() const override { return false; }
protected:
  SurfacePicture * picture() const { return SurfacePicture::sharedPicture(); }
  // Lines on the surface would be half hidden by its tiles
  Vector above(Vector p, Vector normal, const Painter * painter) const {
    float side = normal.dot(painter->towardsCamera()) >= 0.0f ? 1.0f : -1.0f;
    return p + normal * (side * 0.012f / picture()->scale());
  }
  static void moveOnSurface(const ParametricSurface * surface, float * u, float * v, float dx, float dy) {
    // dx and dy are in pixels
    constexpr float k_step = 1.0f / 320.0f;
    *u += dx * k_step;
    *v += dy * k_step;
    surface->normalize(u, v);
    if (surface->hasPoles()) {
      *v = clamp(*v, 0.02f, 0.98f);
    }
  }
  ParametricSurface m_surface;
};

/* Geodesic: z(x,y) | surface, size */

class GeodesicTool : public SurfaceTool {
public:
  GeodesicTool() : m_end(1), m_kind(-1) {}
  void settingsDidChange() override {
    m_surface.set(static_cast<ParametricSurface::Kind>(choice(0)), value(1), formula(0));
    if (choice(0) != m_kind) {
      // Two points in front of the camera
      m_kind = choice(0);
      bool isTorus = m_surface.kind() == ParametricSurface::Kind::Torus;
      bool isGraph = m_surface.kind() == ParametricSurface::Kind::Graph;
      m_u[0] = isGraph ? 0.20f : 0.68f;
      m_v[0] = isGraph ? 0.25f : (isTorus ? 0.05f : 0.35f);
      m_u[1] = isGraph ? 0.80f : 0.98f;
      m_v[1] = isGraph ? 0.55f : (isTorus ? 0.18f : 0.70f);
    }
    picture()->sample(&m_surface);
    picture()->setColors(KDColor::RGB24(0xA8C8E8));
    computePath();
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    picture()->draw(painter);
    for (int i = 0; i + 1 < k_numberOfPoints; i++) {
      painter->spaceLine(m_path[i], m_path[i + 1], Color::Red, 3);
    }
    for (int k = 0; k < 2; k++) {
      Vector p = m_path[k == 0 ? 0 : k_numberOfPoints - 1];
      painter->spaceDisc(p, k == m_end ? 6.0f : 4.5f, k == m_end ? Color::Orange : Color::Ink, true);
      if (p.isFinite()) {
        Graph::SurfaceRenderer::Point q = painter->project(p);
        painter->text(k == 0 ? "A" : "B", q.x + 7.0f, q.y - 14.0f, Color::Ink);
      }
    }
  }
  void describe(Text * text) const override {
    float length = 0.0f;
    for (int i = 0; i + 1 < k_numberOfPoints; i++) {
      length += (m_path[i + 1] - m_path[i]).norm();
    }
    text->add(I18n::Message::LabDistance).add("=").add(length).add("  ").add(I18n::Message::LabStraightLine).add("=").add((m_path[k_numberOfPoints - 1] - m_path[0]).norm());
    text->add("  ").add(I18n::Message::LabMoving).add(m_end == 0 ? " A" : " B");
  }
  bool moveCursor(float dx, float dy) override {
    moveOnSurface(&m_surface, m_u + m_end, m_v + m_end, dx, dy);
    computePath();
    return true;
  }
  void action() override { m_end = 1 - m_end; }
  I18n::Message actionName() const override { return I18n::Message::LabOtherPoint; }
private:
  static constexpr int k_numberOfPoints = 65;
  // The graph in which a first path is searched
  static constexpr int k_columns = 32;
  static constexpr int k_rows = 24;
  int nodeU(float u) const { return m_surface.wrapsU() ? static_cast<int>(std::round(u * k_columns)) % k_columns : std::min(k_columns - 1, static_cast<int>(std::round(u * (k_columns - 1)))); }
  int nodeV(float v) const { return m_surface.wrapsV() ? static_cast<int>(std::round(v * k_rows)) % k_rows : std::min(k_rows - 1, static_cast<int>(std::round(v * (k_rows - 1)))); }
  float stepU() const { return 1.0f / (m_surface.wrapsU() ? k_columns : k_columns - 1); }
  float stepV() const { return 1.0f / (m_surface.wrapsV() ? k_rows : k_rows - 1); }

  void computePath() {
    if (m_surface.kind() == ParametricSurface::Kind::Sphere) {
      // An arc of great circle. The coordinates are singular at the poles.
      Vector a = m_surface.point(m_u[0], m_v[0]).unit();
      Vector b = m_surface.point(m_u[1], m_v[1]).unit();
      float angle = std::atan2(a.cross(b).norm(), a.dot(b));
      Vector tangent = (b - a * a.dot(b)).unit();
      for (int i = 0; i < k_numberOfPoints; i++) {
        float t = angle * i / (k_numberOfPoints - 1);
        m_path[i] = (a * std::cos(t) + tangent * std::sin(t)) * m_surface.size();
      }
      return;
    }
    /* First, the shortest path in a graph. It chooses on which side to go
     * around holes and bumps. */
    int length = shortestPathInGraph();
    /* Then, make it straighter: move each point to the middle of its neighbors,
     * along the surface. Start with few points, as it is much faster. */
    int n = 9;
    float u[k_numberOfPoints];
    float v[k_numberOfPoints];
    resample(m_graphU, m_graphV, length, u, v, n);
    while (true) {
      straighten(u, v, n);
      if (n == k_numberOfPoints) {
        break;
      }
      float finerU[k_numberOfPoints];
      float finerV[k_numberOfPoints];
      int finer = 2 * n - 1;
      resample(u, v, n, finerU, finerV, finer);
      std::copy(finerU, finerU + finer, u);
      std::copy(finerV, finerV + finer, v);
      n = finer;
    }
    for (int i = 0; i < k_numberOfPoints; i++) {
      m_path[i] = m_surface.point(u[i], v[i]);
    }
  }
  static void resample(const float * u, const float * v, int length, float * newU, float * newV, int n) {
    for (int i = 0; i < n; i++) {
      float t = static_cast<float>(i) * (length - 1) / (n - 1);
      int k = std::min(length - 2, static_cast<int>(t));
      newU[i] = u[k] + (t - k) * (u[k + 1] - u[k]);
      newV[i] = v[k] + (t - k) * (v[k + 1] - v[k]);
    }
  }
  void straighten(float * u, float * v, int n) const {
    constexpr int k_iterations = 120;
    for (int iteration = 0; iteration < k_iterations; iteration++) {
      for (int i = 1; i < n - 1; i++) {
        Vector middle = (m_surface.point(u[i - 1], v[i - 1]) + m_surface.point(u[i + 1], v[i + 1])) * 0.5f;
        Vector d = middle - m_surface.point(u[i], v[i]);
        Vector du, dv;
        m_surface.tangents(u[i], v[i], &du, &dv);
        float E = du.dot(du);
        float F = du.dot(dv);
        float G = dv.dot(dv);
        float determinant = E * G - F * F;
        float a = d.dot(du);
        float b = d.dot(dv);
        // Go a bit further than the middle, to converge faster
        constexpr float k_relaxation = 1.5f;
        float newU = u[i] + k_relaxation * (G * a - F * b) / determinant;
        float newV = v[i] + k_relaxation * (E * b - F * a) / determinant;
        if (!std::isfinite(newU + newV)) {
          continue;
        }
        u[i] = m_surface.wrapsU() ? newU : clamp(newU, 0.0f, 1.0f);
        v[i] = m_surface.wrapsV() ? newV : clamp(newV, 0.0f, 1.0f);
      }
    }
  }
  int shortestPathInGraph() {
    // Dijkstra's algorithm, from A to B
    static Vector points[k_rows][k_columns];
    static float distances[k_rows][k_columns];
    static int16_t previous[k_rows][k_columns];
    static bool isDone[k_rows][k_columns];
    for (int j = 0; j < k_rows; j++) {
      for (int i = 0; i < k_columns; i++) {
        points[j][i] = m_surface.point(i * stepU(), j * stepV());
        distances[j][i] = INFINITY;
        previous[j][i] = -1;
        isDone[j][i] = false;
      }
    }
    int startI = nodeU(m_u[0]);
    int startJ = nodeV(m_v[0]);
    int endI = nodeU(m_u[1]);
    int endJ = nodeV(m_v[1]);
    distances[startJ][startI] = 0.0f;
    while (!isDone[endJ][endI]) {
      int bestI = -1;
      int bestJ = -1;
      float best = INFINITY;
      for (int j = 0; j < k_rows; j++) {
        for (int i = 0; i < k_columns; i++) {
          if (!isDone[j][i] && distances[j][i] < best) {
            best = distances[j][i];
            bestI = i;
            bestJ = j;
          }
        }
      }
      if (bestI < 0) {
        break;
      }
      isDone[bestJ][bestI] = true;
      for (int dj = -2; dj <= 2; dj++) {
        for (int di = -2; di <= 2; di++) {
          int i = bestI + di;
          int j = bestJ + dj;
          i = m_surface.wrapsU() ? (i + k_columns) % k_columns : i;
          j = m_surface.wrapsV() ? (j + k_rows) % k_rows : j;
          if (i < 0 || i >= k_columns || j < 0 || j >= k_rows) {
            continue;
          }
          float distance = best + (points[j][i] - points[bestJ][bestI]).norm();
          if (distance < distances[j][i]) {
            distances[j][i] = distance;
            previous[j][i] = bestJ * k_columns + bestI;
          }
        }
      }
    }
    // Go back from B to A, without jumping where the coordinates wrap around
    int length = 0;
    m_graphU[length] = m_u[1];
    m_graphV[length++] = m_v[1];
    int node = previous[endJ][endI];
    while (node >= 0 && length < k_maxGraphLength - 1) {
      int j = node / k_columns;
      int i = node % k_columns;
      if (j == startJ && i == startI) {
        break;
      }
      append(&length, i * stepU(), j * stepV());
      node = previous[j][i];
    }
    append(&length, m_u[0], m_v[0]);
    std::reverse(m_graphU, m_graphU + length);
    std::reverse(m_graphV, m_graphV + length);
    return length;
  }
  void append(int * length, float u, float v) {
    float lastU = m_graphU[*length - 1];
    float lastV = m_graphV[*length - 1];
    m_graphU[*length] = m_surface.wrapsU() ? u + std::round(lastU - u) : u;
    m_graphV[(*length)++] = m_surface.wrapsV() ? v + std::round(lastV - v) : v;
  }
  static constexpr int k_maxGraphLength = 128;
  float m_u[2];
  float m_v[2];
  int m_end;
  int m_kind;
  float m_graphU[k_maxGraphLength];
  float m_graphV[k_maxGraphLength];
  Vector m_path[k_numberOfPoints];
};

Tool * BuildGeodesic(void * buffer) { return Build<GeodesicTool>(buffer); }

/* Curvature: z(x,y) | surface, size, which one */

class CurvatureTool : public SurfaceTool {
public:
  CurvatureTool() : m_u(0.75f), m_v(0.6f) {}
  void settingsDidChange() override {
    m_surface.set(static_cast<ParametricSurface::Kind>(choice(0)), value(1), formula(0));
    picture()->sample(&m_surface);
    static float values[SurfacePicture::k_rows][SurfacePicture::k_columns];
    float sum = 0.0f;
    int n = 0;
    for (int j = 0; j < SurfacePicture::k_rows; j++) {
      for (int i = 0; i < SurfacePicture::k_columns; i++) {
        ParametricSurface::Curvature c = m_surface.curvature(SurfacePicture::TileU(i), SurfacePicture::TileV(j));
        values[j][i] = choice(2) == 0 ? c.gaussian : c.mean;
        if (std::isfinite(values[j][i])) {
          sum += std::sqrt(std::fabs(values[j][i]));
          n++;
        }
      }
    }
    float mean = n > 0 ? sum / n : 0.0f;
    // A surface which is almost flat must look flat
    float size = m_surface.size();
    float smallest = choice(2) == 0 ? 0.02f / (size * size) : 0.05f / size;
    float magnitude = std::max(smallest, 1.8f * mean * mean);
    for (int j = 0; j < SurfacePicture::k_rows; j++) {
      for (int i = 0; i < SurfacePicture::k_columns; i++) {
        picture()->setColor(i, j, Color::Diverging(values[j][i] / magnitude));
      }
    }
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    picture()->draw(painter);
    Vector p = m_surface.point(m_u, m_v);
    Vector n = m_surface.normal(m_u, m_v);
    painter->spaceArrow(p, p + n * (0.35f / picture()->scale()), Color::Ink, 2);
    painter->spaceDisc(p, 5.0f, Color::Orange, true);
  }
  void describe(Text * text) const override {
    ParametricSurface::Curvature c = m_surface.curvature(m_u, m_v);
    float root = std::sqrt(std::max(0.0f, c.mean * c.mean - c.gaussian));
    text->addValue("K", c.gaussian, 3).addValue("H", c.mean, 3).add("k1=").add(c.mean + root, 2).add(" k2=").add(c.mean - root, 2).add(" ");
    float size = m_surface.size();
    float tolerance = 0.01f / (size * size);
    if (std::fabs(c.gaussian) > tolerance) {
      text->add(c.gaussian > 0.0f ? I18n::Message::LabElliptic : I18n::Message::LabHyperbolic);
    } else {
      text->add(std::fabs(c.mean) * size > 0.02f ? I18n::Message::LabParabolic : I18n::Message::LabFlat);
    }
  }
  bool moveCursor(float dx, float dy) override {
    moveOnSurface(&m_surface, &m_u, &m_v, dx, dy);
    return true;
  }
  void action() override {}
  I18n::Message actionName() const override { return (I18n::Message)0; }
private:
  float m_u;
  float m_v;
};

Tool * BuildCurvature(void * buffer) { return Build<CurvatureTool>(buffer); }

/* Parallel transport: z(x,y) | surface, size, loop, radius */

class ParallelTransportTool : public SurfaceTool {
public:
  ParallelTransportTool() : m_kind(-1), m_progress(0.0f) { m_isPlaying = true; }
  void settingsDidChange() override {
    m_surface.set(static_cast<ParametricSurface::Kind>(choice(0)), value(1), formula(0));
    if (choice(0) != m_kind) {
      // In front of the camera
      m_kind = choice(0);
      bool isGraph = m_surface.kind() == ParametricSurface::Kind::Graph;
      m_u = isGraph ? 0.62f : 0.80f;
      m_v = isGraph ? 0.40f : (m_surface.kind() == ParametricSurface::Kind::Torus ? 0.06f : 0.62f);
    }
    picture()->sample(&m_surface);
    picture()->setColors(KDColor::RGB24(0xB8DCC0));
    transport();
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    picture()->draw(painter);
    int last = position();
    float length = 0.32f / picture()->scale();
    for (int i = 0; i < k_steps; i++) {
      painter->spaceLine(above(m_points[i], m_normals[i], painter), above(m_points[i + 1], m_normals[i + 1], painter), Color::Ink, 2);
    }
    constexpr int k_ghosts = 16;
    for (int i = 0; i <= last; i += k_steps / k_ghosts) {
      arrow(painter, i, length, Color::Mix(Color::Red, Color::Paper, 0.45f), 1);
    }
    arrow(painter, 0, length, Color::Blue, 3);
    arrow(painter, last, length, Color::Red, 3);
    painter->spaceDisc(m_points[last], 4.0f, Color::Ink);
  }
  void describe(Text * text) const override {
    constexpr float degrees = 180.0f / k_pi;
    text->add(I18n::Message::LabRotationAngle).add("=").add(m_angle * degrees).add("°  ");
    if (isCircle()) {
      // The theorem of Gauss and Bonnet
      text->add("∫K dA=").add(m_totalCurvature * degrees).add("°  ");
    }
    text->add(I18n::Message::LabLap).add(": ").add(static_cast<int>(100.0f * position() / k_steps)).add("%");
  }
  bool moveCursor(float dx, float dy) override {
    moveOnSurface(&m_surface, &m_u, &m_v, dx, dy);
    transport();
    return true;
  }
  bool animate(float seconds) override {
    if (!m_isPlaying) {
      return false;
    }
    m_progress += 0.2f * seconds;
    if (m_progress > 1.4f) {
      m_progress = 0.0f;
    }
    return true;
  }
private:
  static constexpr int k_steps = 480;
  // The parallel only closes around the surfaces of revolution
  bool isCircle() const { return choice(2) == 0 || !m_surface.wrapsU(); }
  int position() const { return static_cast<int>(std::min(1.0f, m_progress) * k_steps); }
  void arrow(Painter * painter, int i, float length, KDColor color, int thickness) const {
    Vector p = above(m_points[i], m_normals[i], painter);
    painter->spaceArrow(p, p + m_vectors[i] * length, color, thickness);
  }
  // The loop, for t between 0 and 1
  void loop(float t, float * u, float * v) const {
    if (!isCircle()) {
      *u = m_u + t;
      *v = m_v;
      return;
    }
    float angle = 2.0f * k_pi * t;
    *u = m_u + m_radiusU * std::cos(angle);
    *v = m_v + m_radiusV * std::sin(angle);
  }
  void transport() {
    // The circle is round where its center is
    Vector du, dv;
    m_surface.tangents(m_u, m_v, &du, &dv);
    float radius = value(3) * m_surface.size();
    m_radiusU = std::min(0.45f, radius / du.norm());
    m_radiusV = radius / dv.norm();
    if (!m_surface.wrapsV()) {
      float margin = m_surface.hasPoles() ? 0.02f : 0.0f;
      m_radiusV = std::min(m_radiusV, std::min(m_v, 1.0f - m_v) - margin);
    }
    if (!m_surface.wrapsU()) {
      m_radiusU = std::min(m_radiusU, std::min(m_u, 1.0f - m_u));
    }
    m_radiusV = std::max(0.0f, m_radiusV);
    m_radiusU = std::max(0.0f, m_radiusU);
    for (int i = 0; i <= k_steps; i++) {
      float u, v;
      loop(static_cast<float>(i) / k_steps, &u, &v);
      m_points[i] = m_surface.point(u, v);
      m_normals[i] = m_surface.normal(u, v);
      if (i == 0) {
        m_surface.tangents(u, v, &du, &dv);
        m_vectors[0] = du.unit();
      } else {
        /* Moving a vector without turning it, then projecting it on the tangent
         * plane, is parallel transport when the steps are small. */
        Vector w = m_vectors[i - 1];
        m_vectors[i] = (w - m_normals[i] * w.dot(m_normals[i])).unit();
      }
    }
    Vector start = m_vectors[0];
    Vector end = m_vectors[k_steps];
    m_angle = std::atan2(start.cross(end).dot(m_normals[0]), start.dot(end));
    if (!isCircle()) {
      return;
    }
    // Integral of the curvature over the disc
    constexpr int k_rings = 12;
    constexpr int k_sectors = 24;
    m_totalCurvature = 0.0f;
    for (int i = 0; i < k_rings; i++) {
      float r = (i + 0.5f) / k_rings;
      for (int j = 0; j < k_sectors; j++) {
        float angle = 2.0f * k_pi * j / k_sectors;
        float u = m_u + r * m_radiusU * std::cos(angle);
        float v = m_v + r * m_radiusV * std::sin(angle);
        m_surface.tangents(u, v, &du, &dv);
        m_totalCurvature += m_surface.curvature(u, v).gaussian * du.cross(dv).norm() * r;
      }
    }
    m_totalCurvature *= m_radiusU * m_radiusV * 2.0f * k_pi / (k_rings * k_sectors);
  }
  int m_kind;
  float m_u;
  float m_v;
  float m_radiusU;
  float m_radiusV;
  float m_progress;
  float m_angle;
  float m_totalCurvature;
  Vector m_points[k_steps + 1];
  Vector m_normals[k_steps + 1];
  Vector m_vectors[k_steps + 1];
};

Tool * BuildParallelTransport(void * buffer) { return Build<ParallelTransportTool>(buffer); }

/* Non-orientable surfaces: | surface, laps */

class NonOrientableTool : public SurfaceTool {
public:
  NonOrientableTool() : m_kind(-1), m_pause(0.0f) { m_isPlaying = true; }
  void settingsDidChange() override {
    // Only the position changes most of the time
    if (choice(0) != m_kind) {
      m_kind = choice(0);
      constexpr ParametricSurface::Kind kinds[] = {ParametricSurface::Kind::MoebiusStrip, ParametricSurface::Kind::KleinBottle, ParametricSurface::Kind::KleinFigureEight};
      m_surface.set(kinds[m_kind], 1.0f);
      picture()->sample(&m_surface);
      picture()->setColors(KDColor::RGB24(m_kind == 0 ? 0xF0C878 : 0x98C8E8));
    }
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    picture()->draw(painter, m_kind != 0);
    constexpr int k_segments = 72;
    for (int i = 0; i < k_segments; i++) {
      painter->spaceLine(point(static_cast<float>(i) / k_segments), point((i + 1.0f) / k_segments), Color::Ink, 2, true);
    }
    // Where the normal has been
    constexpr float k_ghostStep = 1.0f / 16.0f;
    for (float t = k_ghostStep; t < laps(); t += k_ghostStep) {
      normal(painter, t, t < 1.0f ? KDColor::RGB24(0xE8A0A0) : KDColor::RGB24(0xA0C8A8), 1);
    }
    normal(painter, 0.0f, Color::Blue, 3);
    normal(painter, laps(), Color::Red, 3);
    painter->spaceDisc(point(laps()), 4.0f, Color::Red, true);
  }
  void describe(Text * text) const override {
    float cosine = normalAt(0.0f).dot(normalAt(laps()));
    text->add(I18n::Message::LabLaps).add("=").add(laps(), 3).add("  n·n0=").add(cosine, 3).add("  ");
    float distance = std::fabs(laps() - std::round(laps()));
    if (distance < 0.02f && laps() > 0.5f) {
      text->add(cosine < 0.0f ? I18n::Message::LabNormalReversed : I18n::Message::LabNormalRestored);
    }
  }
  bool animate(float seconds) override {
    if (!m_isPlaying) {
      return false;
    }
    // Stop for a while after each lap
    if (m_pause > 0.0f) {
      m_pause -= seconds;
      return false;
    }
    float next = laps() + 0.15f * seconds;
    if (std::floor(next) > std::floor(laps())) {
      next = std::floor(next);
      m_pause = 1.5f;
    }
    setValue(1, laps() >= 2.0f ? 0.0f : next);
    return true;
  }
private:
  float laps() const { return value(1); }
  // A closed line: after a lap, the point is the same but not the normal
  Vector point(float laps) const { return m_surface.point(laps, m_surface.closedLine()); }
  Vector normalAt(float laps) const { return m_surface.normal(laps, m_surface.closedLine()); }
  void normal(Painter * painter, float laps, KDColor color, int thickness) const {
    Vector p = point(laps);
    painter->spaceArrow(p, p + normalAt(laps) * (0.38f / picture()->scale()), color, thickness, true);
  }
  int m_kind;
  float m_pause;
};

Tool * BuildNonOrientable(void * buffer) { return Build<NonOrientableTool>(buffer); }

/* Morse theory: z(x,y) | surface, size, height of the plane in percent */

class MorseTool : public SurfaceTool {
public:
  MorseTool() : m_numberOfPoints(0) {}
  void settingsDidChange() override {
    m_surface.set(choice(0) == 0 ? ParametricSurface::Kind::Graph : ParametricSurface::Kind::StandingTorus, value(1), formula(0));
    picture()->sample(&m_surface);
    m_minimum = INFINITY;
    m_maximum = -INFINITY;
    for (int j = 0; j <= SurfacePicture::k_rows; j++) {
      for (int i = 0; i <= SurfacePicture::k_columns; i++) {
        float z = picture()->point(i, j).z;
        if (std::isfinite(z)) {
          m_minimum = std::min(m_minimum, z);
          m_maximum = std::max(m_maximum, z);
        }
      }
    }
    findCriticalPoints();
    cut();
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    picture()->draw(painter);
    float c = level();
    Contour(SurfacePicture::k_rows + 1, SurfacePicture::k_columns + 1, c, [this](int j, int i) { return picture()->point(i, j).z; },
      [&](int j, int i, int edge1, int edge2, float x1, float y1, float x2, float y2) {
        painter->spaceLine(onSurface(x1, y1), onSurface(x2, y2), Color::Red, 3);
      });
    // The plane
    float half = 1.0f / picture()->scale();
    Vector center = (picture()->point(0, 0) + picture()->point(SurfacePicture::k_columns, SurfacePicture::k_rows)) * 0.5f;
    if (m_surface.kind() == ParametricSurface::Kind::StandingTorus) {
      center = {0.0f, 0.0f, 0.0f};
    }
    constexpr int k_lines = 6;
    for (int k = 0; k <= k_lines; k++) {
      float t = half * (2.0f * k / k_lines - 1.0f);
      KDColor color = k == 0 || k == k_lines ? Color::Ink : Color::Gray;
      painter->spaceLine({center.x + t, center.y - half, c}, {center.x + t, center.y + half, c}, color);
      painter->spaceLine({center.x - half, center.y + t, c}, {center.x + half, center.y + t, c}, color);
    }
    for (int k = 0; k < m_numberOfPoints; k++) {
      const CriticalPoint & p = m_points[k];
      Vector position = m_surface.point(p.u, p.v);
      bool isNear = std::fabs(position.z - c) < k_near * (m_maximum - m_minimum);
      // At the same depth, what is drawn first stays on top
      painter->spaceDisc(position, isNear ? 5.5f : 3.5f, indexColor(p.index), isNear);
      painter->spaceDisc(position, isNear ? 7.0f : 5.0f, Color::Ink, isNear);
    }
  }
  void describe(Text * text) const override {
    float c = level();
    text->addValue("z", c, 3).add(I18n::Message::LabCurves).add(": ").add(m_numberOfCurves).add("  ");
    // What happens at the plane
    for (int k = 0; k < m_numberOfPoints; k++) {
      const CriticalPoint & p = m_points[k];
      if (std::fabs(m_surface.point(p.u, p.v).z - c) < k_near * (m_maximum - m_minimum)) {
        text->add(p.index == 0 ? I18n::Message::LabCurveAppears : (p.index == 1 ? I18n::Message::LabCurvesMerge : I18n::Message::LabCurveVanishes));
        return;
      }
    }
    int counts[3] = {0, 0, 0};
    for (int k = 0; k < m_numberOfPoints; k++) {
      counts[m_points[k].index]++;
    }
    text->add("min ").add(counts[0]).add("  ").add(I18n::Message::LabSaddles).add(" ").add(counts[1]).add("  max ").add(counts[2]);
  }
  bool animate(float seconds) override {
    if (!m_isPlaying) {
      return false;
    }
    float next = value(2) + 12.0f * seconds;
    setValue(2, next > 100.0f ? 0.0f : next);
    cut();
    return true;
  }
private:
  struct CriticalPoint {
    float u;
    float v;
    int index; // Number of directions in which the height decreases
  };
  static constexpr int k_maxNumberOfPoints = 24;
  static constexpr float k_near = 0.025f;
  float level() const { return m_minimum + value(2) / 100.0f * (m_maximum - m_minimum); }
  static KDColor indexColor(int index) { return index == 0 ? Color::Blue : (index == 1 ? Color::Orange : Color::Red); }
  Vector onSurface(float x, float y) const {
    // Between two neighbors of the grid
    int i = static_cast<int>(std::floor(x));
    int j = static_cast<int>(std::floor(y));
    float tx = x - i;
    float ty = y - j;
    Vector p = picture()->point(i, j);
    if (tx > 0.0f) {
      return p + (picture()->point(i + 1, j) - p) * tx;
    }
    return ty > 0.0f ? p + (picture()->point(i, j + 1) - p) * ty : p;
  }
  float heightAt(float u, float v) const { return m_surface.point(u, v).z; }
  void findCriticalPoints() {
    m_numberOfPoints = 0;
    constexpr int k_columns = 20;
    constexpr int k_rows = 20;
    constexpr float h = 1e-2f;
    for (int n = 0; n < k_columns * k_rows; n++) {
      float u = (n % k_columns + 0.5f) / k_columns;
      float v = (n / k_columns + 0.5f) / k_rows;
      for (int iteration = 0; iteration < 20; iteration++) {
        float center = heightAt(u, v);
        float u1 = heightAt(u + h, v);
        float u2 = heightAt(u - h, v);
        float v1 = heightAt(u, v + h);
        float v2 = heightAt(u, v - h);
        float du = (u1 - u2) / (2.0f * h);
        float dv = (v1 - v2) / (2.0f * h);
        float duu = (u1 + u2 - 2.0f * center) / (h * h);
        float dvv = (v1 + v2 - 2.0f * center) / (h * h);
        float duv = (heightAt(u + h, v + h) - heightAt(u + h, v - h) - heightAt(u - h, v + h) + heightAt(u - h, v - h)) / (4.0f * h * h);
        float determinant = duu * dvv - duv * duv;
        float stepU = -(dvv * du - duv * dv) / determinant;
        float stepV = -(duu * dv - duv * du) / determinant;
        // Do not go to the other side of the surface
        if (!(std::fabs(stepU) + std::fabs(stepV) < 0.2f)) {
          break;
        }
        u += stepU;
        v += stepV;
        if (std::fabs(stepU) + std::fabs(stepV) < 3e-4f) {
          addCriticalPoint(u, v, determinant < 0.0f ? 1 : (duu > 0.0f ? 0 : 2));
          break;
        }
      }
    }
  }
  void addCriticalPoint(float u, float v, int index) {
    if (!m_surface.wrapsU() && (u <= 0.0f || u >= 1.0f || v <= 0.0f || v >= 1.0f)) {
      return;
    }
    Vector position = m_surface.point(u, v);
    for (int k = 0; k < m_numberOfPoints; k++) {
      if ((m_surface.point(m_points[k].u, m_points[k].v) - position).norm() < 0.03f * m_surface.size()) {
        return;
      }
    }
    if (m_numberOfPoints < k_maxNumberOfPoints) {
      m_points[m_numberOfPoints++] = {u, v, index};
    }
  }
  void cut() {
    float c = level();
    for (int j = 0; j < SurfacePicture::k_rows; j++) {
      for (int i = 0; i < SurfacePicture::k_columns; i++) {
        float z = 0.25f * (picture()->point(i, j).z + picture()->point(i + 1, j).z + picture()->point(i, j + 1).z + picture()->point(i + 1, j + 1).z);
        picture()->setColor(i, j, z < c ? KDColor::RGB24(0x80B0E8) : KDColor::RGB24(0xE8E0D0));
      }
    }
    countCurves(c);
  }
  /* Two pieces of a level curve are on the same curve if they share an edge of
   * the grid. */
  static int root(int16_t * parents, int i) {
    while (parents[i] != i) {
      parents[i] = parents[parents[i]];
      i = parents[i];
    }
    return i;
  }
  void countCurves(float c) {
    constexpr int columns = SurfacePicture::k_columns + 1;
    constexpr int rows = SurfacePicture::k_rows + 1;
    static int16_t parents[2 * rows * columns];
    static bool isUsed[2 * rows * columns];
    for (int k = 0; k < 2 * rows * columns; k++) {
      parents[k] = k;
      isUsed[k] = false;
    }
    bool wrapsU = m_surface.wrapsU();
    bool wrapsV = m_surface.wrapsV();
    // Edge 0 goes along u from (i, j), edge 1 along v from (i+1, j), etc.
    auto edgeIndex = [=](int i, int j, int edge) {
      bool alongU = edge % 2 == 0;
      int edgeI = i + (edge == 1);
      int edgeJ = j + (edge == 2);
      if (wrapsU) {
        edgeI %= SurfacePicture::k_columns;
      }
      if (wrapsV) {
        edgeJ %= SurfacePicture::k_rows;
      }
      return 2 * (edgeJ * columns + edgeI) + alongU;
    };
    Contour(rows, columns, c, [this](int j, int i) { return picture()->point(i, j).z; },
      [&](int j, int i, int edge1, int edge2, float x1, float y1, float x2, float y2) {
        int a = edgeIndex(i, j, edge1);
        int b = edgeIndex(i, j, edge2);
        isUsed[a] = true;
        isUsed[b] = true;
        parents[root(parents, a)] = root(parents, b);
      });
    m_numberOfCurves = 0;
    for (int k = 0; k < 2 * rows * columns; k++) {
      m_numberOfCurves += isUsed[k] && parents[k] == k;
    }
  }
  CriticalPoint m_points[k_maxNumberOfPoints];
  int m_numberOfPoints;
  int m_numberOfCurves;
  float m_minimum;
  float m_maximum;
};

Tool * BuildMorse(void * buffer) { return Build<MorseTool>(buffer); }

}
