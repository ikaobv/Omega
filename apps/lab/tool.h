#ifndef LAB_TOOL_H
#define LAB_TOOL_H

#include "formula.h"
#include "painter.h"
#include "text.h"
#include <apps/i18n.h>

namespace Lab {

struct Settings {
  static constexpr int k_maxNumberOfTexts = 6;
  static constexpr int k_maxNumberOfValues = 6;
  static constexpr int k_textSize = 72;
  static constexpr int8_t k_noExample = -1;
  char texts[k_maxNumberOfTexts][k_textSize];
  float values[k_maxNumberOfValues];
  int8_t example; // k_noExample once the user has changed something
  int choice(int index) const { return static_cast<int>(values[index]); }
};

/* What the user can set. A value is either a number, or a choice in a list. */

struct TextDescription {
  const char * label;
  const char * variables;
};

struct ValueDescription {
  I18n::Message name;
  float minimum;
  float maximum;
  float step; // 0 for a step which depends on the value
  const I18n::Message * choices;
  bool isChoice() const { return choices != nullptr; }
};

struct Example {
  const char * name; // Null if it only has a number
  const char * texts[Settings::k_maxNumberOfTexts];
  float values[Settings::k_maxNumberOfValues];
};

class Tool;

struct ToolDescription {
  I18n::Message name;
  I18n::Message summary;
  Tool * (*build)(void * buffer);
  int numberOfTexts;
  TextDescription texts[Settings::k_maxNumberOfTexts];
  int numberOfValues;
  ValueDescription values[Settings::k_maxNumberOfValues];
  int numberOfExamples;
  const Example * examples;
  // Some settings only make sense along with others. Null if they always do.
  bool (*usesText)(const Settings * settings, int index);
  bool (*usesValue)(const Settings * settings, int index);

  bool isTextUsed(const Settings * settings, int index) const { return usesText == nullptr || usesText(settings, index); }
  bool isValueUsed(const Settings * settings, int index) const { return usesValue == nullptr || usesValue(settings, index); }
  void applyExample(Settings * settings, int index) const;
};

// All the tools, by section
constexpr int k_numberOfSections = 3;
constexpr int k_numberOfTools = 20;
extern const ToolDescription Tools[k_numberOfTools];
int FirstToolOfSection(int section); // k_numberOfTools for the end of the last one
Tool * BuildTool(int index);

/* A tool computes and draws a scene, flat or in space. */

class Tool {
public:
  void open(const ToolDescription * description, Settings * settings, Poincare::Context * context, KDSize size);

  // Drawing
  virtual bool isFlat() const { return true; }
  /* In flat scenes, what does not depend on the cursor nor on the time is only
   * drawn when needed. */
  virtual void drawBackground(Painter * painter) const {}
  virtual void draw(Painter * painter) const = 0;
  void prepare(Painter * painter) const { painter->setWindow(m_window); }
  bool backgroundIsValid() const { return m_backgroundIsValid; }
  void setBackgroundIsValid(bool valid) { m_backgroundIsValid = valid; }
  // Before 'describe', for the results which depend on the point of view
  virtual void lookFrom(const Painter & painter) {}
  // A line with the results
  virtual void describe(Text * text) const = 0;

  // Interaction
  virtual void settingsDidChange() = 0;
  /* The displacement is in pixels, upwards. Return false if there is nothing to
   * move: the camera turns instead. */
  virtual bool moveCursor(float dx, float dy);
  virtual void action() { m_isPlaying = !m_isPlaying; }
  virtual I18n::Message actionName() const { return m_isPlaying ? I18n::Message::LabPause : I18n::Message::LabPlay; }
  virtual void clear() {}
  virtual I18n::Message clearName() const { return (I18n::Message)0; }
  // Return true if the scene has changed
  virtual bool animate(float seconds) { return false; }
protected:
  Tool() : m_settings(nullptr), m_size(KDSizeZero), m_x(0.0f), m_y(0.0f), m_isPlaying(false), m_backgroundIsValid(false) {}
  float value(int index) const { return m_settings->values[index]; }
  int choice(int index) const { return m_settings->choice(index); }
  // For the values which change along with the animation
  void setValue(int index, float value) { m_settings->values[index] = value; }
  const Formula * formula(int index) const { return m_formulas + index; }
  float evaluate(int index, float x, float y = 0.0f, float z = 0.0f) const {
    float values[] = {x, y, z};
    return m_formulas[index].evaluate(values);
  }
  // Rows and columns of a grid over the whole image
  int gridRows() const { return m_size.height() / Grid::k_step + 1; }
  int gridColumns() const { return m_size.width() / Grid::k_step + 1; }
  template<typename Function> void sampleGrid(Grid * grid, Function f) const {
    for (int i = 0; i < gridRows(); i++) {
      for (int j = 0; j < gridColumns(); j++) {
        grid->values[i][j] = f(m_window.fromX(j * Grid::k_step), m_window.fromY(i * Grid::k_step));
      }
    }
  }
  template<typename ColorOf> void drawGrid(Painter * painter, const Grid * grid, ColorOf color) const {
    constexpr int n = Grid::k_step;
    KDColor * pixels = painter->pixels();
    int width = painter->width();
    for (int y = 0; y < painter->height(); y++) {
      const float * row = grid->values[y / n];
      const float * next = grid->values[y / n + (y / n + 1 < gridRows())];
      float b = static_cast<float>(y % n) / n;
      for (int x = 0; x < width; x++) {
        int j = x / n;
        int k = j + (j + 1 < gridColumns());
        float a = static_cast<float>(x % n) / n;
        pixels[y * width + x] = color((1.0f - b) * ((1.0f - a) * row[j] + a * row[k]) + b * ((1.0f - a) * next[j] + a * next[k]));
      }
    }
  }
  /* Draw the curve where the grid is equal to the level. isValid(x, y) allows to
   * skip the points where the values change sign across a pole. */
  template<typename IsValid> void drawContour(Painter * painter, const Grid * grid, float level, KDColor color, int thickness, IsValid isValid) const {
    Contour(gridRows(), gridColumns(), level, [&](int i, int j) { return grid->values[i][j]; },
      [&](int i, int j, int edge1, int edge2, float x1, float y1, float x2, float y2) {
        constexpr float n = Grid::k_step;
        if (isValid(m_window.fromX(n * x1), m_window.fromY(n * y1))) {
          painter->line(n * x1, n * y1, n * x2, n * y2, color, thickness);
        }
      });
  }
  void drawContour(Painter * painter, const Grid * grid, float level, KDColor color, int thickness = 1) const {
    drawContour(painter, grid, level, color, thickness, [](float, float) { return true; });
  }
  // Arrows of the field given by two formulas, over the whole image
  template<typename Field> void drawField(Painter * painter, Field field, KDColor color) const {
    constexpr int k_spacing = 24;
    constexpr float k_maxLength = 20.0f;
    int columns = m_size.width() / k_spacing;
    int rows = m_size.height() / k_spacing;
    float left = 0.5f * (m_size.width() - (columns - 1) * k_spacing);
    float top = 0.5f * (m_size.height() - (rows - 1) * k_spacing);
    float maximum = 0.0f;
    for (int pass = 0; pass < 2; pass++) {
      for (int i = 0; i < rows; i++) {
        for (int j = 0; j < columns; j++) {
          float px = left + j * k_spacing;
          float py = top + i * k_spacing;
          Vector v = field(m_window.fromX(px), m_window.fromY(py));
          // Smaller differences of length than of norm, to see all the arrows
          float norm = v.norm();
          float length = std::pow(norm, 0.4f);
          if (!std::isfinite(length) || length == 0.0f) {
            continue;
          }
          if (pass == 0) {
            maximum = length > maximum ? length : maximum;
          } else {
            float scale = 0.5f * k_maxLength * length / (maximum * norm);
            painter->arrow(px - scale * v.x, py + scale * v.y, px + scale * v.x, py - scale * v.y, color);
          }
        }
      }
    }
  }
  float xMin() const { return m_window.centerX - m_window.halfWidth(); }
  float xMax() const { return m_window.centerX + m_window.halfWidth(); }
  float yMin() const { return m_window.centerY - m_window.halfHeight; }
  float yMax() const { return m_window.centerY + m_window.halfHeight; }
  // To be called first by settingsDidChange in flat scenes
  void setHalfHeight(float halfHeight);

  Settings * m_settings;
  Window m_window;
  KDSize m_size;
  // The cursor, in the plane
  float m_x;
  float m_y;
  bool m_isPlaying;
private:
  bool m_backgroundIsValid;
  Formula m_formulas[Settings::k_maxNumberOfTexts];
};

}

#endif
