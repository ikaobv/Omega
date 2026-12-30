#include "tools.h"
#include <algorithm>

/* Dynamical systems: streamlines, phase portraits, slope fields, attractors and
 * Poincare sections. */

namespace Lab {

static Grid sGrid;

// One step of the Runge-Kutta method of order 4
template<typename Field>
static Vector rungeKutta(Field f, Vector p, float h) {
  Vector k1 = f(p);
  Vector k2 = f(p + k1 * (0.5f * h));
  Vector k3 = f(p + k2 * (0.5f * h));
  Vector k4 = f(p + k3 * h);
  return p + (k1 + (k2 + k3) * 2.0f + k4) * (h / 6.0f);
}

static KDColor trajectoryColor(int index) {
  constexpr KDColor colors[] = {Color::Red, Color::Blue, Color::Green, Color::Orange, Color::Purple, KDColor::RGB24(0x008890)};
  return colors[index % (sizeof(colors) / sizeof(colors[0]))];
}

/* Streamlines: P, Q | range, speed */

class StreamlinesTool : public Tool {
public:
  StreamlinesTool() : m_numberOfParticles(0), m_nextParticle(0), m_isNew(true) { m_isPlaying = true; }
  void settingsDidChange() override {
    setHalfHeight(value(0));
    if (m_isNew) {
      m_isNew = false;
      m_x = 0.5f * m_window.halfHeight;
      m_y = 0.3f * m_window.halfHeight;
      action();
    }
  }
  void drawBackground(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->axes();
    drawField(painter, [this](float x, float y) { return field({x, y, 0.0f}); }, Color::Gray);
  }
  void draw(Painter * painter) const override {
    for (int k = 0; k < m_numberOfParticles; k++) {
      const Particle & p = m_particles[k];
      KDColor color = trajectoryColor(p.color);
      for (int i = 1; i < p.length; i++) {
        const float * a = p.trail[(p.start + i - 1) % k_trailLength];
        const float * b = p.trail[(p.start + i) % k_trailLength];
        painter->planeLine(a[0], a[1], b[0], b[1], color, 2);
      }
      painter->disc(painter->window().toX(p.x), painter->window().toY(p.y), 4.0f, color);
    }
    painter->cursor(m_x, m_y);
  }
  void describe(Text * text) const override {
    Vector v = field({m_x, m_y, 0.0f});
    text->addVector(m_x, m_y).add("  v=").addVector(v.x, v.y).add("  ").addValue("|v|", v.norm(), 3).add(I18n::Message::LabParticles).add(": ").add(m_numberOfParticles);
  }
  // Drop a particle. It replaces the oldest one if there are too many.
  void action() override {
    Particle & p = m_particles[m_nextParticle % k_maxNumberOfParticles];
    p.x = m_x;
    p.y = m_y;
    p.start = 0;
    p.length = 1;
    p.color = m_nextParticle;
    p.trail[0][0] = m_x;
    p.trail[0][1] = m_y;
    m_nextParticle++;
    m_numberOfParticles = std::min(m_nextParticle, k_maxNumberOfParticles);
  }
  I18n::Message actionName() const override { return I18n::Message::LabDrop; }
  void clear() override {
    m_numberOfParticles = 0;
    m_nextParticle = 0;
  }
  I18n::Message clearName() const override { return I18n::Message::LabErase; }
  bool animate(float seconds) override {
    constexpr int k_substeps = 6;
    float h = value(1) * seconds / k_substeps;
    for (int k = 0; k < m_numberOfParticles; k++) {
      Particle & p = m_particles[k];
      for (int i = 0; i < k_substeps; i++) {
        Vector next = rungeKutta([this](Vector q) { return field(q); }, {p.x, p.y, 0.0f}, h);
        if (!next.isFinite() || std::fabs(next.x) > 3.0f * m_window.halfWidth() || std::fabs(next.y) > 3.0f * m_window.halfHeight) {
          break;
        }
        p.x = next.x;
        p.y = next.y;
        // Add a point to the trail when it is far enough from the last one
        const float * last = p.trail[(p.start + p.length - 1) % k_trailLength];
        if ((std::fabs(p.x - last[0]) + std::fabs(p.y - last[1])) * m_window.scale() < 1.5f) {
          continue;
        }
        if (p.length == k_trailLength) {
          p.start = (p.start + 1) % k_trailLength;
          p.length--;
        }
        float * point = p.trail[(p.start + p.length++) % k_trailLength];
        point[0] = p.x;
        point[1] = p.y;
      }
    }
    return m_numberOfParticles > 0;
  }
private:
  static constexpr int k_maxNumberOfParticles = 24;
  static constexpr int k_trailLength = 400;
  struct Particle {
    float x;
    float y;
    int start;
    int length;
    int color;
    float trail[k_trailLength][2];
  };
  Vector field(Vector p) const { return {evaluate(0, p.x, p.y), evaluate(1, p.x, p.y), 0.0f}; }
  Particle m_particles[k_maxNumberOfParticles];
  int m_numberOfParticles;
  int m_nextParticle;
  bool m_isNew;
};

constexpr int StreamlinesTool::k_maxNumberOfParticles;

Tool * BuildStreamlines(void * buffer) { return Build<StreamlinesTool>(buffer); }

/* Phase portrait: x', y' | range */

class PhasePortraitTool : public Tool {
public:
  PhasePortraitTool() : m_numberOfEquilibria(0), m_selected(0), m_hasLimitCycle(false) {}
  void settingsDidChange() override {
    setHalfHeight(value(0));
    m_selected = 0;
    findEquilibria();
    findLimitCycle();
  }
  // There is no cursor, the equilibria are selected one after the other
  bool moveCursor(float dx, float dy) override { return true; }
  void drawBackground(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->axes();
    drawField(painter, [this](float x, float y) { return field({x, y, 0.0f}); }, Color::LightGray);
    // Some trajectories, to show the flow
    constexpr int k_columns = 7;
    constexpr int k_rows = 4;
    for (int i = 0; i < k_rows; i++) {
      for (int j = 0; j < k_columns; j++) {
        Vector start = {xMin() + (j + 0.5f) * (xMax() - xMin()) / k_columns, yMin() + (i + 0.5f) * (yMax() - yMin()) / k_rows, 0.0f};
        trajectory(painter, start, 1.0f, 160, Color::Gray, 1, true);
        trajectory(painter, start, -1.0f, 160, Color::Gray, 1, false);
      }
    }
    if (m_hasLimitCycle) {
      trajectory(painter, m_cycleStart, m_cycleDirection, m_cycleLength, Color::Purple, 3, false);
    }
    for (int k = 0; k < m_numberOfEquilibria; k++) {
      const Equilibrium & e = m_equilibria[k];
      if (e.type != Type::Saddle) {
        continue;
      }
      // The separatrices leave the saddle along its eigenvectors
      for (int branch = 0; branch < 4; branch++) {
        bool unstable = branch < 2;
        Vector v = eigenvector(e, unstable ? e.lambda1 : e.lambda2) * ((branch % 2 == 0 ? 0.01f : -0.01f) * m_window.halfHeight);
        trajectory(painter, {e.x + v.x, e.y + v.y, 0.0f}, unstable ? 1.0f : -1.0f, 1500, unstable ? Color::Red : Color::Blue, 2, false);
      }
    }
    for (int k = 0; k < m_numberOfEquilibria; k++) {
      const Equilibrium & e = m_equilibria[k];
      float x = painter->window().toX(e.x);
      float y = painter->window().toY(e.y);
      painter->disc(x, y, 5.0f, Color::Ink);
      // Full if stable, empty if not
      if (e.type != Type::Center && !e.isStable()) {
        painter->disc(x, y, 3.0f, Color::Paper);
      }
    }
  }
  void draw(Painter * painter) const override {
    if (m_numberOfEquilibria > 0) {
      const Equilibrium & e = m_equilibria[m_selected];
      painter->circle(painter->window().toX(e.x), painter->window().toY(e.y), 9.0f, Color::Orange, 2);
    }
  }
  void describe(Text * text) const override {
    if (m_numberOfEquilibria == 0) {
      text->add(I18n::Message::LabNoEquilibrium);
    } else {
      constexpr I18n::Message names[] = {I18n::Message::LabSaddle, I18n::Message::LabStableNode, I18n::Message::LabUnstableNode, I18n::Message::LabStableSpiral, I18n::Message::LabUnstableSpiral, I18n::Message::LabCenter, I18n::Message::LabDegenerate};
      const Equilibrium & e = m_equilibria[m_selected];
      text->add(m_selected + 1).add("/").add(m_numberOfEquilibria).add(" ").add(names[static_cast<int>(e.type)]).add(" ").addVector(e.x, e.y).add(" λ=").add(e.lambda1, 3);
      if (e.isComplex) {
        text->add("+/-").add(e.lambda2, 3).add("i");
      } else {
        text->add(", ").add(e.lambda2, 3);
      }
    }
    if (m_hasLimitCycle) {
      text->add(" ").add(m_cycleDirection > 0.0f ? I18n::Message::LabStableCycle : I18n::Message::LabUnstableCycle);
    }
  }
  void action() override {
    if (m_numberOfEquilibria > 0) {
      m_selected = (m_selected + 1) % m_numberOfEquilibria;
    }
  }
  I18n::Message actionName() const override { return m_numberOfEquilibria > 1 ? I18n::Message::LabNextEquilibrium : (I18n::Message)0; }
private:
  enum class Type : uint8_t {
    Saddle,
    StableNode,
    UnstableNode,
    StableSpiral,
    UnstableSpiral,
    Center,
    Degenerate
  };
  struct Equilibrium {
    float x;
    float y;
    float a, b, c, d; // The matrix of the linearized system
    // The eigenvalues, or their real and imaginary parts
    float lambda1;
    float lambda2;
    bool isComplex;
    Type type;
    bool isStable() const { return type == Type::StableNode || type == Type::StableSpiral; }
  };
  static constexpr int k_maxNumberOfEquilibria = 16;

  Vector field(Vector p) const { return {evaluate(0, p.x, p.y), evaluate(1, p.x, p.y), 0.0f}; }
  void jacobian(float x, float y, Equilibrium * e) const {
    float h = 1e-3f * m_window.halfHeight;
    Vector dx = (field({x + h, y, 0.0f}) - field({x - h, y, 0.0f})) * (0.5f / h);
    Vector dy = (field({x, y + h, 0.0f}) - field({x, y - h, 0.0f})) * (0.5f / h);
    e->a = dx.x;
    e->b = dy.x;
    e->c = dx.y;
    e->d = dy.y;
  }
  void findEquilibria() {
    m_numberOfEquilibria = 0;
    constexpr int k_columns = 20;
    constexpr int k_rows = 11;
    for (int i = 0; i < k_rows; i++) {
      for (int j = 0; j < k_columns; j++) {
        Equilibrium e;
        // Newton's method
        e.x = xMin() + j * (xMax() - xMin()) / (k_columns - 1);
        e.y = yMin() + i * (yMax() - yMin()) / (k_rows - 1);
        bool found = false;
        for (int k = 0; k < 25 && !found; k++) {
          Vector f = field({e.x, e.y, 0.0f});
          jacobian(e.x, e.y, &e);
          float determinant = e.a * e.d - e.b * e.c;
          float dx = -(e.d * f.x - e.b * f.y) / determinant;
          float dy = -(e.a * f.y - e.c * f.x) / determinant;
          if (!std::isfinite(dx + dy) || std::fabs(e.x) > 2.0f * m_window.halfWidth() || std::fabs(e.y) > 2.0f * m_window.halfHeight) {
            break;
          }
          e.x += dx;
          e.y += dy;
          found = std::fabs(dx) + std::fabs(dy) < 1e-4f * m_window.halfHeight;
        }
        if (found && e.x >= xMin() && e.x <= xMax() && e.y >= yMin() && e.y <= yMax()) {
          addEquilibrium(e);
        }
      }
    }
  }
  void addEquilibrium(Equilibrium e) {
    for (int k = 0; k < m_numberOfEquilibria; k++) {
      if (std::fabs(m_equilibria[k].x - e.x) + std::fabs(m_equilibria[k].y - e.y) < 0.01f * m_window.halfHeight) {
        return;
      }
    }
    if (m_numberOfEquilibria == k_maxNumberOfEquilibria) {
      return;
    }
    jacobian(e.x, e.y, &e);
    float trace = e.a + e.d;
    float determinant = e.a * e.d - e.b * e.c;
    float discriminant = trace * trace - 4.0f * determinant;
    float size = std::fabs(e.a) + std::fabs(e.b) + std::fabs(e.c) + std::fabs(e.d);
    float tolerance = 2e-3f * size;
    // Rounding errors must not turn a double eigenvalue into a spiral
    e.isComplex = discriminant < -tolerance * size;
    if (e.isComplex) {
      e.lambda1 = 0.5f * trace;
      e.lambda2 = 0.5f * std::sqrt(-discriminant);
      e.type = std::fabs(trace) < tolerance ? Type::Center : (trace < 0.0f ? Type::StableSpiral : Type::UnstableSpiral);
    } else {
      float root = std::sqrt(std::max(0.0f, discriminant));
      e.lambda1 = 0.5f * (trace + root);
      e.lambda2 = 0.5f * (trace - root);
      if (std::fabs(determinant) < tolerance * size) {
        e.type = Type::Degenerate;
      } else if (determinant < 0.0f) {
        e.type = Type::Saddle;
      } else {
        e.type = trace < 0.0f ? Type::StableNode : Type::UnstableNode;
      }
    }
    m_equilibria[m_numberOfEquilibria++] = e;
  }
  static Vector eigenvector(const Equilibrium & e, float lambda) {
    // Both rows of (A-lambda) are orthogonal to it: use the longest one
    Vector v1 = {-e.b, e.a - lambda, 0.0f};
    Vector v2 = {e.d - lambda, -e.c, 0.0f};
    return (v1.norm() > v2.norm() ? v1 : v2).unit();
  }

  /* Trajectories are followed at a constant speed on the screen. Return false
   * if an equilibrium has been reached. */
  float arcStep() const { return m_window.halfHeight / 60.0f; }
  bool advance(Vector * p, float direction) const {
    Vector next = rungeKutta([this](Vector q) { return field(q).unit(); }, *p, direction * arcStep());
    // Around an equilibrium, the direction is not continuous
    bool moves = next.isFinite() && (next - *p).norm() > 0.5f * arcStep();
    if (moves) {
      *p = next;
    }
    return moves;
  }
  bool isFar(Vector p) const { return std::fabs(p.x) > 2.0f * m_window.halfWidth() || std::fabs(p.y) > 2.0f * m_window.halfHeight; }
  void trajectory(Painter * painter, Vector p, float direction, int steps, KDColor color, int thickness, bool withArrow) const {
    for (int k = 0; k < steps; k++) {
      Vector previous = p;
      if (!advance(&p, direction) || isFar(p)) {
        return;
      }
      painter->planeLine(previous.x, previous.y, p.x, p.y, color, thickness);
      if (withArrow && k == 4) {
        painter->arrow(painter->window().toX(previous.x), painter->window().toY(previous.y),
          painter->window().toX(previous.x + 4.0f * (p.x - previous.x)), painter->window().toY(previous.y + 4.0f * (p.y - previous.y)), color);
      }
    }
  }
  /* After a long time, does the trajectory come back to the same point? If so,
   * return the number of steps, else 0. */
  int loopLength(Vector * p, float direction) const {
    constexpr int k_transient = 6000;
    constexpr int k_maxLength = 2500;
    for (int k = 0; k < k_transient; k++) {
      if (!advance(p, direction) || isFar(*p)) {
        return 0;
      }
    }
    Vector q = *p;
    for (int k = 1; k <= k_maxLength; k++) {
      if (!advance(&q, direction)) {
        return 0;
      }
      if (k > 10 && (q - *p).norm() < arcStep()) {
        return k + 1;
      }
    }
    return 0;
  }
  void findLimitCycle() {
    /* Around a center there are loops everywhere. In a limit cycle, on the
     * contrary, trajectories from different points end up. */
    m_hasLimitCycle = false;
    for (int k = 0; k < m_numberOfEquilibria; k++) {
      const Equilibrium & e = m_equilibria[k];
      if (e.type == Type::Saddle || e.type == Type::Center || e.type == Type::Degenerate) {
        continue;
      }
      // Go away from the equilibrium
      float direction = e.isStable() ? -1.0f : 1.0f;
      Vector start = {e.x + 0.05f * m_window.halfHeight, e.y, 0.0f};
      Vector other = {e.x + 0.12f * m_window.halfHeight, e.y + 0.09f * m_window.halfHeight, 0.0f};
      int length = loopLength(&start, direction);
      if (length == 0 || loopLength(&other, direction) == 0) {
        continue;
      }
      Vector q = start;
      for (int i = 0; i < length; i++) {
        if ((q - other).norm() < 2.0f * arcStep()) {
          m_hasLimitCycle = true;
          m_cycleStart = start;
          m_cycleDirection = direction;
          m_cycleLength = length;
          return;
        }
        advance(&q, direction);
      }
    }
  }
  Equilibrium m_equilibria[k_maxNumberOfEquilibria];
  int m_numberOfEquilibria;
  int m_selected;
  Vector m_cycleStart;
  float m_cycleDirection;
  int m_cycleLength;
  bool m_hasLimitCycle;
};

Tool * BuildPhasePortrait(void * buffer) { return Build<PhasePortraitTool>(buffer); }

/* Slope field: y'=f(x,y) | slope of the isocline, range */

class SlopeFieldTool : public Tool {
public:
  SlopeFieldTool() : m_numberOfSolutions(0) {}
  void settingsDidChange() override { setHalfHeight(value(1)); }
  void drawBackground(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->axes();
    sampleGrid(&sGrid, [this](float x, float y) { return slope(x, y); });
    for (int c = -4; c <= 4; c++) {
      isocline(painter, static_cast<float>(c), KDColor::RGB24(0xB8D0F0), 1);
    }
    constexpr int k_spacing = 18;
    for (int y = k_spacing / 2; y < m_size.height(); y += k_spacing) {
      for (int x = k_spacing / 2; x < m_size.width(); x += k_spacing) {
        tangent(painter, m_window.fromX(x), m_window.fromY(y), 6.0f, Color::Ink, 1);
      }
    }
    isocline(painter, value(0), Color::Orange, 2);
    // On the isocline, all the tangents are parallel
    int count = 0;
    Contour(gridRows(), gridColumns(), value(0), [](int i, int j) { return sGrid.values[i][j]; },
      [&](int i, int j, int edge1, int edge2, float x1, float y1, float x2, float y2) {
        float x = m_window.fromX(x1 * Grid::k_step);
        float y = m_window.fromY(y1 * Grid::k_step);
        if (isOnIsocline(x, y, value(0)) && count++ % 6 == 0) {
          tangent(painter, x, y, 9.0f, Color::Red, 2);
        }
      });
  }
  void draw(Painter * painter) const override {
    for (int k = 0; k < m_numberOfSolutions; k++) {
      solution(painter, m_solutions[k][0], m_solutions[k][1], trajectoryColor(k + 1));
    }
    tangent(painter, m_x, m_y, 16.0f, Color::Purple, 2);
    painter->cursor(m_x, m_y);
  }
  void describe(Text * text) const override {
    text->addVector(m_x, m_y).add("  ").addValue("y'", slope(m_x, m_y)).add(I18n::Message::LabIsocline).add(": y'=").add(value(0));
  }
  // The solution which goes through the cursor
  void action() override {
    if (m_numberOfSolutions == k_maxNumberOfSolutions) {
      // Forget the oldest one
      for (int k = 1; k < k_maxNumberOfSolutions; k++) {
        m_solutions[k - 1][0] = m_solutions[k][0];
        m_solutions[k - 1][1] = m_solutions[k][1];
      }
      m_numberOfSolutions--;
    }
    m_solutions[m_numberOfSolutions][0] = m_x;
    m_solutions[m_numberOfSolutions++][1] = m_y;
  }
  I18n::Message actionName() const override { return I18n::Message::LabSolution; }
  void clear() override { m_numberOfSolutions = 0; }
  I18n::Message clearName() const override { return I18n::Message::LabErase; }
private:
  static constexpr int k_maxNumberOfSolutions = 10;
  float slope(float x, float y) const { return evaluate(0, x, y); }
  // Slopes also change sign when going through infinity
  bool isOnIsocline(float x, float y, float c) const { return std::fabs(slope(x, y) - c) < 0.5f * (1.0f + std::fabs(c)); }
  void isocline(Painter * painter, float c, KDColor color, int thickness) const {
    drawContour(painter, &sGrid, c, color, thickness, [=](float x, float y) { return isOnIsocline(x, y, c); });
  }
  void tangent(Painter * painter, float x, float y, float halfLength, KDColor color, int thickness) const {
    float s = slope(x, y);
    if (std::isnan(s)) {
      return;
    }
    float angle = std::atan(s);
    float dx = halfLength * std::cos(angle);
    float dy = halfLength * std::sin(angle);
    float px = painter->window().toX(x);
    float py = painter->window().toY(y);
    painter->line(px - dx, py + dy, px + dx, py - dy, color, thickness);
  }
  void solution(Painter * painter, float x0, float y0, KDColor color) const {
    float pixel = 1.0f / m_window.scale();
    for (float direction : {1.0f, -1.0f}) {
      Vector p = {x0, y0, 0.0f};
      constexpr int k_maxNumberOfSteps = 1500;
      for (int k = 0; k < k_maxNumberOfSteps; k++) {
        // Steps of the same length whatever the slope is
        Vector next = rungeKutta([this](Vector q) {
            float s = slope(q.x, q.y);
            float dx = 1.0f / std::sqrt(1.0f + s * s);
            return Vector{dx, s * dx, 0.0f};
          }, p, 1.5f * direction * pixel);
        // Solutions stop where their tangent becomes vertical
        if (!next.isFinite() || std::fabs(next.x - p.x) < 1e-3f * pixel || next.x < xMin() || next.x > xMax() || std::fabs(next.y) > 2.0f * m_window.halfHeight) {
          break;
        }
        painter->planeLine(p.x, p.y, next.x, next.y, color, 2);
        p = next;
      }
    }
  }
  float m_solutions[k_maxNumberOfSolutions][2];
  int m_numberOfSolutions;
};

Tool * BuildSlopeField(void * buffer) { return Build<SlopeFieldTool>(buffer); }

/* A system in space: x', y', z', which can use a, b and c */

class SpaceSystemTool : public Tool {
public:
  bool isFlat() const override { return false; }
protected:
  enum Values {
    A = 0,
    B,
    C,
    TimeStep
  };
  Vector field(Vector p) const {
    float values[] = {p.x, p.y, p.z, value(A), value(B), value(C)};
    return {formula(0)->evaluate(values), formula(1)->evaluate(values), formula(2)->evaluate(values)};
  }
  Vector next(Vector p) const { return rungeKutta([this](Vector q) { return field(q); }, p, value(TimeStep)); }
  static bool isLost(Vector p) { return !p.isFinite() || std::fabs(p.x) + std::fabs(p.y) + std::fabs(p.z) > 1e5f; }
  static Vector origin() { return {0.6f, 0.4f, 0.5f}; }
  // Return false if the trajectory goes to infinity
  bool findBox() {
    constexpr int k_transient = 1500;
    constexpr int k_steps = 5000;
    m_point = origin();
    for (int k = 0; k < k_transient; k++) {
      m_point = next(m_point);
      if (isLost(m_point)) {
        return false;
      }
    }
    Vector minimum = m_point;
    Vector maximum = m_point;
    Vector p = m_point;
    for (int k = 0; k < k_steps; k++) {
      p = next(p);
      if (isLost(p)) {
        return false;
      }
      minimum = {std::min(minimum.x, p.x), std::min(minimum.y, p.y), std::min(minimum.z, p.z)};
      maximum = {std::max(maximum.x, p.x), std::max(maximum.y, p.y), std::max(maximum.z, p.z)};
    }
    m_center = (minimum + maximum) * 0.5f;
    Vector size = maximum - minimum;
    // When everything ends up at an equilibrium, do not magnify a single point
    m_halfWidth = 0.55f * std::max(0.1f, std::max(size.x, std::max(size.y, size.z)));
    return true;
  }
  Vector m_point;
  Vector m_center = {0.0f, 0.0f, 0.0f};
  float m_halfWidth = 1.0f;
};

/* Attractor: x', y', z' | a, b, c, step, speed */

class AttractorTool : public SpaceSystemTool {
public:
  AttractorTool() { m_isPlaying = true; }
  void settingsDidChange() override {
    m_isLost = !findBox();
    m_length = 0;
    m_start = 0;
    while (!m_isLost && m_length < k_maxLength) {
      advance();
    }
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    painter->setWorld(m_center, 1.0f / m_halfWidth);
    for (int i = 1; i < m_length; i++) {
      Vector a = m_trail[(m_start + i - 1) % k_maxLength];
      Vector b = m_trail[(m_start + i) % k_maxLength];
      float height = 0.5f + 0.5f * (b.z - m_center.z) / m_halfWidth;
      // The oldest points vanish
      float age = 1.0f - static_cast<float>(i) / m_length;
      painter->spaceLine(a, b, Color::Mix(Color::Rainbow(height), Color::Paper, 0.75f * age * age));
    }
    if (!m_isLost) {
      painter->spaceDisc(m_point, 4.0f, Color::Ink, true);
    }
  }
  void describe(Text * text) const override {
    if (m_isLost) {
      text->add(I18n::Message::LabDiverges);
      return;
    }
    text->add("(").add(m_point.x, 3).add(", ").add(m_point.y, 3).add(", ").add(m_point.z, 3).add(")");
  }
  bool animate(float seconds) override {
    if (!m_isPlaying || m_isLost) {
      return false;
    }
    int steps = std::max(1, static_cast<int>(value(4) * seconds * 60.0f));
    for (int k = 0; k < steps && !m_isLost; k++) {
      advance();
    }
    return true;
  }
  void clear() override { settingsDidChange(); }
  I18n::Message clearName() const override { return I18n::Message::LabRestart; }
private:
  static constexpr int k_maxLength = 5000;
  void advance() {
    m_point = next(m_point);
    m_isLost = isLost(m_point);
    if (m_isLost) {
      return;
    }
    if (m_length == k_maxLength) {
      m_start = (m_start + 1) % k_maxLength;
      m_length--;
    }
    m_trail[(m_start + m_length++) % k_maxLength] = m_point;
  }
  Vector m_trail[k_maxLength];
  int m_length;
  int m_start;
  bool m_isLost;
};

Tool * BuildAttractor(void * buffer) { return Build<AttractorTool>(buffer); }

/* Poincare section: x', y', z' | a, b, c, step, axis, position of the plane */

class PoincareSectionTool : public SpaceSystemTool {
public:
  PoincareSectionTool() { m_isPlaying = true; }
  void settingsDidChange() override {
    m_isLost = !findBox();
    m_numberOfPoints = 0;
    m_length = 0;
    m_start = 0;
    constexpr int k_initialSteps = 12000;
    for (int k = 0; k < k_initialSteps && !m_isLost; k++) {
      advance();
    }
  }
  void draw(Painter * painter) const override {
    painter->clear(Color::Paper);
    painter->spaceAxes();
    painter->setWorld(m_center, 1.0f / m_halfWidth);
    for (int i = 1; i < m_length; i++) {
      Vector a = m_trail[(m_start + i - 1) % k_maxLength];
      Vector b = m_trail[(m_start + i) % k_maxLength];
      bool isBefore = coordinate(b, axis()) < level();
      painter->spaceLine(a, b, isBefore ? KDColor::RGB24(0x80A8E0) : KDColor::RGB24(0xE0A080));
    }
    // The plane, as a grid to see through it
    int u = (axis() + 1) % 3;
    int v = (axis() + 2) % 3;
    constexpr int k_lines = 8;
    for (int k = 0; k <= k_lines; k++) {
      float t = m_halfWidth * (2.0f * k / k_lines - 1.0f);
      KDColor color = k == 0 || k == k_lines ? Color::Ink : Color::LightGray;
      painter->spaceLine(planePoint(u, v, t, -m_halfWidth), planePoint(u, v, t, m_halfWidth), color);
      painter->spaceLine(planePoint(u, v, -m_halfWidth, t), planePoint(u, v, m_halfWidth, t), color);
    }
    for (int k = 0; k < m_numberOfPoints; k++) {
      painter->spaceDisc(planePoint(u, v, m_points[k][0], m_points[k][1]), 1.5f, Color::Red, true);
    }
    drawSection(painter, u, v);
  }
  void describe(Text * text) const override {
    if (m_isLost) {
      text->add(I18n::Message::LabDiverges);
      return;
    }
    text->add(I18n::Message::LabPlane).add(" ").add(axisName(axis())).add("=").add(level()).add("  ").add(I18n::Message::LabCrossings).add(": ").add(m_numberOfPoints);
  }
  bool animate(float seconds) override {
    if (!m_isPlaying || m_isLost) {
      return false;
    }
    constexpr int k_stepsPerFrame = 150;
    for (int k = 0; k < k_stepsPerFrame && !m_isLost; k++) {
      advance();
    }
    return true;
  }
  void clear() override { settingsDidChange(); }
  I18n::Message clearName() const override { return I18n::Message::LabRestart; }
private:
  static constexpr int k_maxLength = 1500;
  static constexpr int k_maxNumberOfPoints = 1500;
  static const char * axisName(int axis) { return axis == 0 ? "x" : (axis == 1 ? "y" : "z"); }
  static float coordinate(Vector p, int axis) { return axis == 0 ? p.x : (axis == 1 ? p.y : p.z); }
  int axis() const { return choice(4); }
  // The plane moves across the box of the attractor
  float level() const { return coordinate(m_center, axis()) + m_halfWidth * (value(5) / 50.0f - 1.0f); }
  // From coordinates relative to the center of the box
  Vector planePoint(int u, int v, float a, float b) const {
    float p[3];
    p[axis()] = level();
    p[u] = coordinate(m_center, u) + a;
    p[v] = coordinate(m_center, v) + b;
    return {p[0], p[1], p[2]};
  }
  void advance() {
    Vector previous = m_point;
    m_point = next(m_point);
    m_isLost = isLost(m_point);
    if (m_isLost) {
      return;
    }
    if (m_length == k_maxLength) {
      m_start = (m_start + 1) % k_maxLength;
      m_length--;
    }
    m_trail[(m_start + m_length++) % k_maxLength] = m_point;
    // Only count the crossings in one direction
    float before = coordinate(previous, axis()) - level();
    float after = coordinate(m_point, axis()) - level();
    if (before < 0.0f && after >= 0.0f && m_numberOfPoints < k_maxNumberOfPoints) {
      Vector p = previous + (m_point - previous) * (before / (before - after)) - m_center;
      m_points[m_numberOfPoints][0] = coordinate(p, (axis() + 1) % 3);
      m_points[m_numberOfPoints++][1] = coordinate(p, (axis() + 2) % 3);
    }
  }
  void drawSection(Painter * painter, int u, int v) const {
    // What the plane looks like from the front
    constexpr int k_size = 112;
    int left = painter->width() - k_size - 6;
    constexpr int top = 6;
    painter->fillRect(left - 1, top - 1, k_size + 2, k_size + 2, Color::Gray);
    painter->fillRect(left, top, k_size, k_size, Color::Paper);
    float minimum[2] = {m_halfWidth, m_halfWidth};
    float maximum[2] = {-m_halfWidth, -m_halfWidth};
    for (int k = 0; k < m_numberOfPoints; k++) {
      for (int c = 0; c < 2; c++) {
        minimum[c] = std::min(minimum[c], m_points[k][c]);
        maximum[c] = std::max(maximum[c], m_points[k][c]);
      }
    }
    float size = std::max(0.05f * m_halfWidth, std::max(maximum[0] - minimum[0], maximum[1] - minimum[1]));
    float scale = 0.88f * k_size / size;
    for (int k = 0; k < m_numberOfPoints; k++) {
      float x = left + 0.5f * k_size + scale * (m_points[k][0] - 0.5f * (minimum[0] + maximum[0]));
      float y = top + 0.5f * k_size - scale * (m_points[k][1] - 0.5f * (minimum[1] + maximum[1]));
      painter->fillRect(static_cast<int>(x), static_cast<int>(y), 2, 2, Color::Red);
    }
    painter->text(axisName(u), left + k_size - 10, top + k_size - 16, Color::Ink);
    painter->text(axisName(v), left + 3, top + 1, Color::Ink);
  }
  Vector m_trail[k_maxLength];
  float m_points[k_maxNumberOfPoints][2];
  int m_length;
  int m_start;
  int m_numberOfPoints;
  bool m_isLost;
};

Tool * BuildPoincareSection(void * buffer) { return Build<PoincareSectionTool>(buffer); }

}
