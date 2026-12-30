#include "tools.h"
#include "../parametric_surface.h"
#include <algorithm>

/* Vector calculus: gradient, curl, divergence, line integrals, flux and
 * Laplacian. */

namespace Lab {

static Grid sGrid;

/* A round step, for about n intervals */
static float roundStep(float range, int n) {
  float raw = range / n;
  if (!(raw > 0.0f) || !std::isfinite(raw)) {
    return 1.0f;
  }
  float power = std::pow(10.0f, std::floor(std::log10(raw)));
  float digit = raw / power;
  return power * (digit < 1.5f ? 1.0f : (digit < 3.5f ? 2.0f : (digit < 7.5f ? 5.0f : 10.0f)));
}

/* Gradient: f(x,y) | range, number of level curves */

class GradientTool : public Tool {
public:
  GradientTool() : m_numberOfPoints(0) {}
  void settingsDidChange() override {
    setHalfHeight(value(0));
    m_numberOfPoints = 0;
  }
  void drawBackground(Painter * painter) const override {
    sampleGrid(&sGrid, [this](float x, float y) { return f(x, y); });
    float minimum, maximum;
    if (!sGrid.range(gridRows(), gridColumns(), &minimum, &maximum)) {
      minimum = 0.0f;
      maximum = 1.0f;
    }
    /* The values of a function which is almost constant only differ by rounding
     * errors: there must be few levels between them. */
    float range = std::max(maximum - minimum, 1e-6f * std::max(1.0f, std::max(std::fabs(minimum), std::fabs(maximum))));
    drawGrid(painter, &sGrid, [=](float v) { return std::isfinite(v) ? Color::Mix(Color::Paper, Color::Rainbow((v - minimum) / range), 0.35f) : Color::LightGray; });
    float step = roundStep(range, choice(1));
    float firstLevel = std::ceil(minimum / step);
    for (int i = 0; i < k_maxNumberOfLevels; i++) {
      float k = firstLevel + i;
      if (!(k * step <= maximum)) {
        break;
      }
      KDColor color = Color::Mix(Color::Rainbow((k * step - minimum) / range), KDColorBlack, 0.2f);
      drawContour(painter, &sGrid, k * step, color, 1, [=](float x, float y) { return std::fabs(f(x, y) - k * step) < 2.0f * step; });
    }
    painter->axes();
    drawField(painter, [this](float x, float y) { return gradient(x, y); }, Color::Ink);
  }
  void draw(Painter * painter) const override {
    for (int i = 0; i + 1 < m_numberOfPoints; i++) {
      painter->planeLine(m_points[i][0], m_points[i][1], m_points[i + 1][0], m_points[i + 1][1], Color::Red, 3);
    }
    Vector g = gradient(m_x, m_y);
    float norm = g.norm();
    if (norm > 0.0f && std::isfinite(norm)) {
      float length = 32.0f / (norm * painter->window().scale());
      float x = painter->window().toX(m_x);
      float y = painter->window().toY(m_y);
      painter->arrow(x, y, painter->window().toX(m_x + length * g.x), painter->window().toY(m_y + length * g.y), Color::Red, 2);
    }
    painter->cursor(m_x, m_y);
  }
  void describe(Text * text) const override {
    if (m_numberOfPoints > 0) {
      const float * end = m_points[m_numberOfPoints - 1];
      text->add(m_reachedMaximum ? I18n::Message::LabMaximum : I18n::Message::LabEndOfPath).add(" ").addVector(end[0], end[1]).add("  ").addValue("f", f(end[0], end[1]));
      return;
    }
    Vector g = gradient(m_x, m_y);
    text->add("f=").add(f(m_x, m_y), 3).add(" grad=").addVector(g.x, g.y).add(" |grad|=").add(g.norm(), 3).add(" ").addVector(m_x, m_y);
  }
  // Follow the gradient from the cursor
  void action() override {
    float step = value(0) / 100.0f;
    float x = m_x;
    float y = m_y;
    m_numberOfPoints = 0;
    m_reachedMaximum = false;
    while (m_numberOfPoints < k_maxNumberOfPoints) {
      m_points[m_numberOfPoints][0] = x;
      m_points[m_numberOfPoints++][1] = y;
      if (std::fabs(x) > 2.0f * m_window.halfWidth() || std::fabs(y) > 2.0f * m_window.halfHeight) {
        return;
      }
      Vector g = gradient(x, y).unit();
      // Slow down near the top
      float s = g.isFinite() && g.norm() > 0.5f ? step : 0.0f;
      while (s > 1e-3f * step && !(f(x + s * g.x, y + s * g.y) > f(x, y))) {
        s *= 0.5f;
      }
      if (s <= 1e-3f * step) {
        // The gradient is also null at minima and saddle points
        s = step;
        if (!wayUp(x, y, step, &g)) {
          m_reachedMaximum = std::isfinite(f(x, y));
          return;
        }
      }
      x += s * g.x;
      y += s * g.y;
    }
  }
  I18n::Message actionName() const override { return I18n::Message::LabClimb; }
  void clear() override { m_numberOfPoints = 0; }
  I18n::Message clearName() const override { return I18n::Message::LabErase; }
private:
  static constexpr int k_maxNumberOfPoints = 600;
  static constexpr int k_maxNumberOfLevels = 100;
  float f(float x, float y) const { return evaluate(0, x, y); }
  Vector gradient(float x, float y) const {
    float h = 2e-3f * value(0);
    return {(f(x + h, y) - f(x - h, y)) / (2.0f * h), (f(x, y + h) - f(x, y - h)) / (2.0f * h), 0.0f};
  }
  // The highest point around, if there is one higher than the center
  bool wayUp(float x, float y, float radius, Vector * direction) const {
    constexpr int k_directions = 16;
    float highest = f(x, y);
    highest = std::isfinite(highest) ? highest + 1e-6f * std::fabs(highest) : -INFINITY;
    bool found = false;
    for (int k = 0; k < k_directions; k++) {
      float angle = 2.0f * k_pi * k / k_directions;
      Vector d = {std::cos(angle), std::sin(angle), 0.0f};
      float height = f(x + radius * d.x, y + radius * d.y);
      if (std::isfinite(height) && height > highest) {
        highest = height;
        *direction = d;
        found = true;
      }
    }
    return found;
  }
  float m_points[k_maxNumberOfPoints][2];
  int m_numberOfPoints;
  bool m_reachedMaximum;
};

Tool * BuildGradient(void * buffer) { return Build<GradientTool>(buffer); }

/* A field of the plane, made of the first two formulas */

class PlaneFieldTool : public Tool {
protected:
  Vector field(float x, float y) const { return {evaluate(0, x, y), evaluate(1, x, y), 0.0f}; }
  float step() const { return 2e-3f * m_window.halfHeight; }
  float curl(float x, float y) const {
    float h = step();
    return (evaluate(1, x + h, y) - evaluate(1, x - h, y) - evaluate(0, x, y + h) + evaluate(0, x, y - h)) / (2.0f * h);
  }
  float divergence(float x, float y) const {
    float h = step();
    return (evaluate(0, x + h, y) - evaluate(0, x - h, y) + evaluate(1, x, y + h) - evaluate(1, x, y - h)) / (2.0f * h);
  }
};

/* Curl: P, Q, R | dimension, range */

class CurlTool : public PlaneFieldTool {
public:
  CurlTool() : m_time(0.0f) { m_isPlaying = true; }
  bool isFlat() const override { return choice(0) == 0; }
  void settingsDidChange() override { setHalfHeight(value(1)); }
  void drawBackground(Painter * painter) const override {
    sampleGrid(&sGrid, [this](float x, float y) { return curl(x, y); });
    float magnitude = sGrid.typicalMagnitude(gridRows(), gridColumns());
    drawGrid(painter, &sGrid, [=](float v) { return Color::Diverging(0.8f * v / magnitude); });
    painter->axes();
    drawField(painter, [this](float x, float y) { return field(x, y); }, Color::Gray);
  }
  void draw(Painter * painter) const override {
    if (isFlat()) {
      drawTurbines(painter);
    } else {
      drawAxes(painter);
    }
  }
  void describe(Text * text) const override {
    if (isFlat()) {
      float c = curl(m_x, m_y);
      text->addVector(m_x, m_y).add("  ").addValue("rot", c);
      if (std::fabs(c) >= 1e-3f) {
        text->add(c > 0.0f ? I18n::Message::LabCounterclockwise : I18n::Message::LabClockwise);
      } else {
        text->add(I18n::Message::LabNoRotation);
      }
      return;
    }
    Vector c = spaceCurl({0.0f, 0.0f, 0.0f});
    text->add("rot(0,0,0)=(").add(c.x, 3).add(", ").add(c.y, 3).add(", ").add(c.z, 3).add(")  ").addValue("|rot|", c.norm(), 3);
  }
  bool animate(float seconds) override {
    m_time += m_isPlaying ? seconds : 0.0f;
    return m_isPlaying;
  }
private:
  static constexpr float k_maxSpeed = 8.0f; // Radians per second
  void turbine(Painter * painter, float x, float y, float radius, KDColor color) const {
    // A small wheel in a fluid turns at half the curl
    float speed = clamp(0.5f * curl(x, y), -k_maxSpeed, k_maxSpeed);
    if (!std::isfinite(speed)) {
      return;
    }
    float px = painter->window().toX(x);
    float py = painter->window().toY(y);
    float angle = speed * m_time;
    for (int blade = 0; blade < 4; blade++) {
      float a = angle + 0.5f * k_pi * blade;
      painter->line(px, py, px + radius * std::cos(a), py - radius * std::sin(a), blade == 0 ? Color::Orange : color, 2);
    }
    painter->disc(px, py, 2.5f, color);
  }
  void drawTurbines(Painter * painter) const {
    constexpr int k_columns = 6;
    constexpr int k_rows = 3;
    for (int i = 0; i < k_rows; i++) {
      for (int j = 0; j < k_columns; j++) {
        turbine(painter, m_window.fromX((j + 0.5f) * m_size.width() / k_columns), m_window.fromY((i + 0.5f) * m_size.height() / k_rows), 9.0f, Color::Ink);
      }
    }
    painter->disc(painter->window().toX(m_x), painter->window().toY(m_y), 17.0f, Color::Paper);
    painter->circle(painter->window().toX(m_x), painter->window().toY(m_y), 17.0f, Color::Purple, 2);
    turbine(painter, m_x, m_y, 14.0f, Color::Purple);
  }
  Vector spaceField(Vector p) const { return {evaluate(0, p.x, p.y, p.z), evaluate(1, p.x, p.y, p.z), evaluate(2, p.x, p.y, p.z)}; }
  Vector spaceCurl(Vector p) const {
    float h = step();
    Vector dx = (spaceField({p.x + h, p.y, p.z}) - spaceField({p.x - h, p.y, p.z})) * (0.5f / h);
    Vector dy = (spaceField({p.x, p.y + h, p.z}) - spaceField({p.x, p.y - h, p.z})) * (0.5f / h);
    Vector dz = (spaceField({p.x, p.y, p.z + h}) - spaceField({p.x, p.y, p.z - h})) * (0.5f / h);
    return {dy.z - dz.y, dz.x - dx.z, dx.y - dy.x};
  }
  void drawAxes(Painter * painter) const {
    float range = value(1);
    painter->clear(Color::Paper);
    painter->setWorld({0.0f, 0.0f, 0.0f}, 1.0f / range);
    painter->spaceAxes();
    constexpr int k_fieldPoints = 5;
    constexpr int k_curlPoints = 3;
    float maximum = 1e-6f;
    for (int pass = 0; pass < 2; pass++) {
      for (int i = 0; i < k_fieldPoints * k_fieldPoints * k_fieldPoints; i++) {
        Vector p = position(i, k_fieldPoints, 0.9f * range);
        Vector v = spaceField(p);
        float length = std::sqrt(v.norm());
        if (!std::isfinite(length) || length == 0.0f) {
          continue;
        }
        if (pass == 0) {
          maximum = std::max(maximum, length);
        } else {
          Vector half = v * (0.2f * range / (maximum * length));
          painter->spaceArrow(p - half, p + half, Color::Mix(Color::Gray, Color::LightGray, 0.5f));
        }
      }
    }
    maximum = 1e-3f;
    for (int pass = 0; pass < 2; pass++) {
      for (int i = 0; i < k_curlPoints * k_curlPoints * k_curlPoints; i++) {
        Vector p = position(i, k_curlPoints, 0.7f * range);
        Vector c = spaceCurl(p);
        float norm = c.norm();
        if (!std::isfinite(norm) || norm < 1e-3f) {
          continue;
        }
        if (pass == 0) {
          maximum = std::max(maximum, norm);
        } else {
          rotationAxis(painter, p, c, range * (0.12f + 0.15f * norm / maximum), Color::Rainbow(norm / maximum));
        }
      }
    }
  }
  static Vector position(int index, int n, float halfWidth) {
    float step = 2.0f * halfWidth / (n - 1);
    return {-halfWidth + step * (index % n), -halfWidth + step * (index / n % n), -halfWidth + step * (index / n / n)};
  }
  void rotationAxis(Painter * painter, Vector p, Vector c, float halfLength, KDColor color) const {
    Vector axis = c.unit();
    painter->spaceArrow(p - axis * halfLength, p + axis * halfLength, color, 2);
    // A ring which turns around the axis
    Vector other = std::fabs(axis.z) < 0.9f ? Vector{0.0f, 0.0f, 1.0f} : Vector{1.0f, 0.0f, 0.0f};
    Vector a = axis.cross(other).unit() * (0.09f * value(1));
    Vector b = axis.cross(a);
    float angle = std::min(0.5f * c.norm(), k_maxSpeed) * m_time;
    constexpr int k_sides = 12;
    Vector previous = p + a * std::cos(angle) + b * std::sin(angle);
    painter->spaceDisc(previous, 2.5f, Color::Ink);
    // Not closed, for the rotation to be visible
    for (int k = 1; k < k_sides - 1; k++) {
      float t = angle - 2.0f * k_pi * k / k_sides;
      Vector next = p + a * std::cos(t) + b * std::sin(t);
      painter->spaceLine(previous, next, color, 2);
      previous = next;
    }
  }
  float m_time;
};

constexpr float CurlTool::k_maxSpeed;

Tool * BuildCurl(void * buffer) { return Build<CurlTool>(buffer); }

/* Divergence: P, Q | range */

class DivergenceTool : public PlaneFieldTool {
public:
  DivergenceTool() : m_time(0.0f) { m_isPlaying = true; }
  void settingsDidChange() override { setHalfHeight(value(0)); }
  void drawBackground(Painter * painter) const override {
    sampleGrid(&sGrid, [this](float x, float y) { return divergence(x, y); });
    float magnitude = sGrid.typicalMagnitude(gridRows(), gridColumns());
    drawGrid(painter, &sGrid, [=](float v) { return Color::Diverging(0.8f * v / magnitude); });
    painter->axes();
    drawField(painter, [this](float x, float y) { return field(x, y); }, Color::Ink);
  }
  void draw(Painter * painter) const override {
    // What becomes of a small disc carried by the field
    float d = divergence(m_x, m_y);
    float x = painter->window().toX(m_x);
    float y = painter->window().toY(m_y);
    constexpr float k_radius = 12.0f;
    painter->circle(x, y, k_radius, Color::Ink);
    if (std::isfinite(d)) {
      float phase = m_time - std::floor(m_time);
      float radius = k_radius * std::exp(clamp(0.5f * d, -1.0f, 1.0f) * phase);
      painter->circle(x, y, radius, d > 0.0f ? Color::Red : Color::Blue, 2);
    }
    painter->cursor(m_x, m_y);
  }
  void describe(Text * text) const override {
    float d = divergence(m_x, m_y);
    text->addVector(m_x, m_y).add("  ").addValue("div", d);
    text->add(std::fabs(d) < 1e-3f ? I18n::Message::LabIncompressible : (d > 0.0f ? I18n::Message::LabSource : I18n::Message::LabSink));
  }
  bool animate(float seconds) override {
    m_time += m_isPlaying ? 0.7f * seconds : 0.0f;
    return m_isPlaying;
  }
private:
  float m_time;
};

Tool * BuildDivergence(void * buffer) { return Build<DivergenceTool>(buffer); }

/* Line integral: P, Q, x(t), y(t) | range, start, end */

class LineIntegralTool : public PlaneFieldTool {
public:
  LineIntegralTool() : m_progress(1.0f), m_numberOfPoints(0), m_isDrawing(false), m_isHandDrawn(false) { m_isPlaying = true; }
  void settingsDidChange() override {
    setHalfHeight(value(0));
    if (!m_isHandDrawn) {
      sampleCurve();
    }
    integrate();
  }
  void drawBackground(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->axes();
    drawField(painter, [this](float x, float y) { return field(x, y); }, Color::Gray);
  }
  void draw(Painter * painter) const override {
    float maximum = 1e-9f;
    for (int i = 0; i + 1 < m_numberOfPoints; i++) {
      float d = std::fabs(density(i));
      float strength = field(m_points[i][0], m_points[i][1]).norm();
      // Rounding errors must not be colored where the field is orthogonal
      maximum = std::max(maximum, std::isfinite(strength) ? std::max(d, 0.1f * strength) : d);
    }
    int last = position();
    for (int i = 0; i + 1 < m_numberOfPoints; i++) {
      float d = density(i) / maximum;
      KDColor color = std::fabs(d) < 0.02f ? Color::Gray : (d > 0.0f ? Color::Green : Color::Red);
      bool isPast = i < last || m_isDrawing;
      painter->planeLine(m_points[i][0], m_points[i][1], m_points[i + 1][0], m_points[i + 1][1], isPast ? color : Color::Mix(color, Color::Paper, 0.6f), isPast ? 3 : 2);
    }
    if (m_numberOfPoints > 0 && !m_isDrawing) {
      const float * p = m_points[last];
      float x = painter->window().toX(p[0]);
      float y = painter->window().toY(p[1]);
      Vector v = field(p[0], p[1]).unit();
      if (v.isFinite()) {
        painter->arrow(x, y, x + 26.0f * v.x, y - 26.0f * v.y, Color::Blue, 2);
      }
      painter->disc(x, y, 4.0f, Color::Ink);
    }
    if (m_isDrawing || m_isHandDrawn || m_numberOfPoints == 0) {
      painter->cursor(m_x, m_y);
    }
  }
  void describe(Text * text) const override {
    if (m_isDrawing) {
      text->add(I18n::Message::LabMoveToDraw).add("  ");
    }
    float total = m_numberOfPoints > 0 ? m_work[m_numberOfPoints - 1] : 0.0f;
    float partial = m_numberOfPoints > 0 ? m_work[m_isDrawing ? m_numberOfPoints - 1 : position()] : 0.0f;
    text->add(I18n::Message::LabWork).add("=").add(total).add("  ").add(I18n::Message::LabSoFar).add("=").add(partial).add("  ");
    if (!m_isDrawing) {
      text->add(std::fabs(total) < 1e-3f ? I18n::Message::LabNoWork : (total > 0.0f ? I18n::Message::LabInFavor : I18n::Message::LabAgainst));
    }
  }
  bool moveCursor(float dx, float dy) override {
    PlaneFieldTool::moveCursor(dx, dy);
    if (m_isDrawing) {
      const float * p = m_points[m_numberOfPoints - 1];
      float distance = std::fabs(m_x - p[0]) + std::fabs(m_y - p[1]);
      if (distance * m_window.scale() >= 2.0f && m_numberOfPoints < k_maxNumberOfPoints) {
        append(m_x, m_y);
        integrate();
      }
    }
    return true;
  }
  void action() override {
    if (m_isDrawing) {
      m_isDrawing = false;
      m_progress = 0.0f;
      return;
    }
    m_isDrawing = true;
    m_isHandDrawn = true;
    m_numberOfPoints = 0;
    append(m_x, m_y);
    integrate();
  }
  I18n::Message actionName() const override { return m_isDrawing ? I18n::Message::LabFinish : I18n::Message::LabDraw; }
  // Go back to the curve given by the formulas
  void clear() override {
    m_isDrawing = false;
    m_isHandDrawn = false;
    sampleCurve();
    integrate();
  }
  I18n::Message clearName() const override { return I18n::Message::LabErase; }
  bool animate(float seconds) override {
    if (m_isDrawing) {
      return false;
    }
    // Stay at the end for a while
    m_progress += 0.2f * seconds;
    if (m_progress > 1.3f) {
      m_progress = 0.0f;
    }
    return true;
  }
private:
  static constexpr int k_maxNumberOfPoints = 401;
  int position() const { return static_cast<int>(std::min(1.0f, m_progress) * (m_numberOfPoints - 1)); }
  void append(float x, float y) {
    m_points[m_numberOfPoints][0] = x;
    m_points[m_numberOfPoints++][1] = y;
  }
  void sampleCurve() {
    m_numberOfPoints = 0;
    for (int i = 0; i < k_maxNumberOfPoints; i++) {
      float t = value(1) + (value(2) - value(1)) * i / (k_maxNumberOfPoints - 1);
      append(evaluate(2, t), evaluate(3, t));
    }
  }
  // Work along a segment, with Simpson's rule
  float work(int i) const {
    const float * p = m_points[i];
    const float * q = m_points[i + 1];
    Vector d = {q[0] - p[0], q[1] - p[1], 0.0f};
    Vector sum = field(p[0], p[1]) + field(0.5f * (p[0] + q[0]), 0.5f * (p[1] + q[1])) * 4.0f + field(q[0], q[1]);
    return sum.dot(d) / 6.0f;
  }
  float density(int i) const {
    const float * p = m_points[i];
    const float * q = m_points[i + 1];
    float length = std::sqrt((q[0] - p[0]) * (q[0] - p[0]) + (q[1] - p[1]) * (q[1] - p[1]));
    return length > 0.0f ? (m_work[i + 1] - m_work[i]) / length : 0.0f;
  }
  void integrate() {
    m_work[0] = 0.0f;
    for (int i = 0; i + 1 < m_numberOfPoints; i++) {
      float w = work(i);
      m_work[i + 1] = m_work[i] + (std::isfinite(w) ? w : 0.0f);
    }
  }
  float m_points[k_maxNumberOfPoints][2];
  float m_work[k_maxNumberOfPoints];
  float m_progress;
  int m_numberOfPoints;
  bool m_isDrawing;
  bool m_isHandDrawn;
};

Tool * BuildLineIntegral(void * buffer) { return Build<LineIntegralTool>(buffer); }

/* Flux: P, Q, R, z(x,y) | surface, size, arrows */

class FluxTool : public Tool {
public:
  bool isFlat() const override { return false; }
  void settingsDidChange() override {
    m_surface.set(static_cast<ParametricSurface::Kind>(choice(0)), value(1), formula(3));
    SurfacePicture * picture = SurfacePicture::sharedPicture();
    picture->sample(&m_surface);
    m_in = 0.0f;
    m_out = 0.0f;
    m_area = 0.0f;
    float maximum = 1e-6f;
    for (int pass = 0; pass < 2; pass++) {
      for (int j = 0; j < SurfacePicture::k_rows; j++) {
        for (int i = 0; i < SurfacePicture::k_columns; i++) {
          float u = SurfacePicture::TileU(i);
          float v = SurfacePicture::TileV(j);
          Vector du, dv;
          m_surface.tangents(u, v, &du, &dv);
          Vector area = du.cross(dv) * (1.0f / (SurfacePicture::k_rows * SurfacePicture::k_columns));
          float flux = field(m_surface.point(u, v)).dot(area);
          float density = flux / area.norm();
          if (!std::isfinite(density)) {
            continue;
          }
          if (pass == 1) {
            picture->setColor(i, j, Color::Diverging(density / maximum));
            continue;
          }
          maximum = std::max(maximum, std::fabs(density));
          (flux > 0.0f ? m_out : m_in) += flux;
          m_area += area.norm();
        }
      }
    }
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    const SurfacePicture * picture = SurfacePicture::sharedPicture();
    picture->draw(painter);
    // Normals and field at some points
    constexpr int k_step = 6;
    float length = 0.28f / picture->scale();
    float maximum = 1e-6f;
    for (int pass = 0; pass < 2; pass++) {
      for (int j = k_step / 2; j < SurfacePicture::k_rows; j += k_step) {
        for (int i = k_step / 2; i < SurfacePicture::k_columns; i += k_step) {
          float u = static_cast<float>(i) / SurfacePicture::k_columns;
          float v = static_cast<float>(j) / SurfacePicture::k_rows;
          Vector p = m_surface.point(u, v);
          Vector f = field(p);
          float norm = f.norm();
          if (!std::isfinite(norm)) {
            continue;
          }
          if (pass == 0) {
            maximum = std::max(maximum, norm);
            continue;
          }
          if (choice(2) != 1) {
            painter->spaceArrow(p, p + m_surface.normal(u, v) * (0.8f * length), Color::Ink);
          }
          if (choice(2) != 0) {
            painter->spaceArrow(p, p + f * (1.3f * length / maximum), Color::Green, 2);
          }
        }
      }
    }
  }
  void describe(Text * text) const override {
    float flux = m_in + m_out;
    if (std::fabs(flux) < 1e-4f * (m_out - m_in)) {
      // Only rounding errors
      flux = 0.0f;
    }
    text->add(I18n::Message::LabFlux).add("=").add(flux).add("  ").add(I18n::Message::LabOutgoing).add("=").add(m_out).add("  ").add(I18n::Message::LabIncoming).add("=").add(-m_in).add("  ").add(I18n::Message::LabArea).add("=").add(m_area);
  }
  void action() override {}
  I18n::Message actionName() const override { return (I18n::Message)0; }
private:
  Vector field(Vector p) const { return {evaluate(0, p.x, p.y, p.z), evaluate(1, p.x, p.y, p.z), evaluate(2, p.x, p.y, p.z)}; }
  ParametricSurface m_surface;
  float m_in;
  float m_out;
  float m_area;
};

Tool * BuildFlux(void * buffer) { return Build<FluxTool>(buffer); }

/* Laplacian: f(x,y) | range, radius of the neighborhood */

class LaplacianTool : public Tool {
public:
  void settingsDidChange() override { setHalfHeight(value(0)); }
  void drawBackground(Painter * painter) const override {
    sampleGrid(&sGrid, [this](float x, float y) { return laplacian(x, y); });
    float magnitude = sGrid.typicalMagnitude(gridRows(), gridColumns());
    drawGrid(painter, &sGrid, [=](float v) { return Color::Diverging(0.8f * v / magnitude); });
    painter->axes();
    // Where each point is equal to the average around it
    drawContour(painter, &sGrid, 0.0f, Color::Ink);
  }
  void draw(Painter * painter) const override {
    painter->circle(painter->window().toX(m_x), painter->window().toY(m_y), value(1) * painter->window().scale(), Color::Purple, 2);
    painter->cursor(m_x, m_y);
  }
  void describe(Text * text) const override {
    float center = evaluate(0, m_x, m_y);
    float l = laplacian(m_x, m_y);
    text->addValue("f", center).add(I18n::Message::LabAverage).add("=").add(average(m_x, m_y)).add("  ").add("Δf≈").add(l).add("  ");
    text->add(std::fabs(l) < 1e-2f ? I18n::Message::LabLikeAround : (l > 0.0f ? I18n::Message::LabBelowAround : I18n::Message::LabAboveAround));
  }
  void action() override {}
  I18n::Message actionName() const override { return (I18n::Message)0; }
private:
  // Average over a circle around the point
  float average(float x, float y) const {
    constexpr int n = 12;
    float sum = 0.0f;
    for (int k = 0; k < n; k++) {
      float angle = 2.0f * k_pi * k / n;
      sum += evaluate(0, x + value(1) * std::cos(angle), y + value(1) * std::sin(angle));
    }
    return sum / n;
  }
  // The average is f + r^2/4 * laplacian + O(r^4)
  float laplacian(float x, float y) const {
    float center = evaluate(0, x, y);
    float difference = average(x, y) - center;
    // Harmonic functions are equal to their average, but for rounding errors
    return std::fabs(difference) < 2e-6f * (1.0f + std::fabs(center)) ? 0.0f : 4.0f * difference / (value(1) * value(1));
  }
};

Tool * BuildLaplacian(void * buffer) { return Build<LaplacianTool>(buffer); }

}
