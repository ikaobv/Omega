#include "tool.h"
#include <assert.h>
#include <string.h>

namespace Lab {

constexpr int8_t Settings::k_noExample;

void ToolDescription::applyExample(Settings * settings, int index) const {
  assert(index >= 0 && index < numberOfExamples);
  const Example * example = examples + index;
  for (int i = 0; i < Settings::k_maxNumberOfTexts; i++) {
    const char * text = example->texts[i] == nullptr ? "" : example->texts[i];
    assert(strlen(text) < Settings::k_textSize);
    strlcpy(settings->texts[i], text, Settings::k_textSize);
  }
  memcpy(settings->values, example->values, sizeof(settings->values));
  settings->example = index;
}

void Tool::open(const ToolDescription * description, Settings * settings, Poincare::Context * context, KDSize size) {
  m_settings = settings;
  m_size = size;
  for (int i = 0; i < description->numberOfTexts; i++) {
    if (description->isTextUsed(settings, i)) {
      m_formulas[i].parse(settings->texts[i], description->texts[i].variables, context);
    }
  }
  m_window = {0.0f, 0.0f, static_cast<float>(size.width()), static_cast<float>(size.height()), 0.0f, 0.0f, 1.0f};
  m_backgroundIsValid = false;
  settingsDidChange();
}

void Tool::setHalfHeight(float halfHeight) {
  m_window = {0.0f, 0.0f, static_cast<float>(m_size.width()), static_cast<float>(m_size.height()), 0.0f, 0.0f, halfHeight};
  m_x = clamp(m_x, xMin(), xMax());
  m_y = clamp(m_y, yMin(), yMax());
  m_backgroundIsValid = false;
}

bool Tool::moveCursor(float dx, float dy) {
  if (!isFlat()) {
    return false;
  }
  m_x = clamp(m_x + dx / m_window.scale(), xMin(), xMax());
  m_y = clamp(m_y + dy / m_window.scale(), yMin(), yMax());
  return true;
}

}
