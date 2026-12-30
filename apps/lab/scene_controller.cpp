#include "scene_controller.h"
#include <apps/apps_container.h>
#include <ion/stereo.h>
#include <ion/timing.h>
#include <algorithm>
#include <assert.h>
#include <cmath>
#include <string.h>

using namespace Graph;

namespace Lab {

constexpr KDCoordinate ResultView::k_height;

void ToolView::drawScene(SurfaceRenderer * renderer) const {
  Painter painter(renderer, m_toolCamera);
  m_tool->prepare(&painter);
  if (m_tool->isFlat()) {
    static KDColor background[SurfaceRenderer::k_maxWidth * SurfaceRenderer::k_maxHeight];
    size_t size = renderer->width() * renderer->height() * sizeof(KDColor);
    if (!m_tool->backgroundIsValid()) {
      m_tool->drawBackground(&painter);
      memcpy(background, renderer->pixels(), size);
      m_tool->setBackgroundIsValid(true);
    } else {
      memcpy(renderer->pixels(), background, size);
    }
  }
  m_tool->draw(&painter);
}

void ResultView::setTexts(const Text & result, const Text & help) {
  if (strcmp(result.text(), m_result.text()) == 0 && strcmp(help.text(), m_help.text()) == 0) {
    return;
  }
  m_result = result;
  m_help = help;
  markRectAsDirty(bounds());
}

void ResultView::drawRect(KDContext * ctx, KDRect rect) const {
  ctx->fillRect(bounds(), Palette::BackgroundHard);
  ctx->fillRect(KDRect(0, 0, bounds().width(), 1), Palette::ListCellBorder);
  ctx->drawString(m_result.text(), KDPoint(3, 2), KDFont::SmallFont, Palette::PrimaryText, Palette::BackgroundHard);
  ctx->drawString(m_help.text(), KDPoint(3, 17), KDFont::SmallFont, Palette::SecondaryText, Palette::BackgroundHard);
}

void SceneController::ContentView::layoutSubviews(bool force) {
  KDCoordinate height = bounds().height() - ResultView::k_height;
  m_toolView.setFrame(KDRect(0, 0, bounds().width(), height), force);
  m_resultView.setFrame(KDRect(0, height, bounds().width(), ResultView::k_height), force);
}

SceneController::SceneController(Responder * parentResponder) :
  ViewController(parentResponder),
  m_timer(this),
  m_tool(nullptr),
  m_settings(nullptr),
  m_lastTime(0),
  m_index(0),
  m_selectedValue(-1),
  m_isVisible(false),
  m_isAnimated(false)
{
}

void SceneController::setTool(int index, Settings * settings) {
  m_index = index;
  m_settings = settings;
  m_camera = SurfaceCamera();
  // There is no frame nor labels around the scene
  m_camera.magnify(k_magnification);
  m_selectedValue = -1;
  selectNextValue();
  m_tool = nullptr;
}

void SceneController::viewWillAppear() {
  ViewController::viewWillAppear();
  // The size of the view is only known now
  if (m_tool == nullptr) {
    m_tool = BuildTool(m_index);
    m_view.toolView()->setTool(m_tool);
  }
  m_tool->open(description(), m_settings, AppsContainer::sharedAppsContainer()->globalContext(), m_view.toolView()->bounds().size());
  m_view.toolView()->setSeparation(m_tool->isFlat() ? 0.0f : Ion::Stereo::separation());
  m_isVisible = true;
  Ion::Stereo::setAnalogInputEnabled(true);
  m_isAnimated = Ion::Stereo::setAnimationEnabled(true);
  m_lastTime = Ion::Timing::millis();
  reload();
}

void SceneController::viewDidDisappear() {
  m_isVisible = false;
  Ion::Stereo::setAnimationEnabled(false);
  Ion::Stereo::setAnalogInputEnabled(false);
  Ion::Stereo::hide();
  ViewController::viewDidDisappear();
}

void SceneController::selectNextValue() {
  int n = description()->numberOfValues;
  for (int k = 1; k <= n; k++) {
    int index = (m_selectedValue + k) % n;
    if (description()->isValueUsed(m_settings, index)) {
      m_selectedValue = index;
      return;
    }
  }
}

void SceneController::changeValue(const ToolDescription * description, Settings * settings, int index, int direction) {
  const ValueDescription & d = description->values[index];
  float step = d.step;
  if (step == 0.0f) {
    // The parameters of a system can be 0.2 as well as 28
    float magnitude = std::fabs(settings->values[index]) + direction * (settings->values[index] < 0.0f ? -1e-3f : 1e-3f);
    step = magnitude < 1.0f ? 0.01f : (magnitude < 10.0f ? 0.1f : 0.5f);
  }
  float value = settings->values[index] + direction * step;
  if (d.isChoice()) {
    value = value > d.maximum ? d.minimum : (value < d.minimum ? d.maximum : value);
  } else {
    // No 0.30000001, nor 0.4999 after an animation
    value = clamp(std::round(value / step) * step, d.minimum, d.maximum);
  }
  settings->values[index] = value;
  settings->example = Settings::k_noExample;
}

#ifdef _3DS
#define LAB_VALUE_KEYS "L/R"
#define LAB_NEXT_KEY "X"
#define LAB_ACTION_KEY "A"
#define LAB_CLEAR_KEY "Y"
#else
#define LAB_VALUE_KEYS "-/+"
#define LAB_NEXT_KEY "alpha"
#define LAB_ACTION_KEY "OK"
#define LAB_CLEAR_KEY "shift"
#endif

void SceneController::reload() {
  Text result, help;
  if (m_selectedValue >= 0) {
    const ValueDescription & d = description()->values[m_selectedValue];
    help.add(LAB_VALUE_KEYS " ").add(d.name).add("=");
    if (d.isChoice()) {
      help.add(d.choices[m_settings->choice(m_selectedValue)]);
    } else {
      help.add(m_settings->values[m_selectedValue], 3);
    }
    help.add("  " LAB_NEXT_KEY " ").add(I18n::Message::LabNextValue);
  }
  if (m_tool->actionName() != (I18n::Message)0) {
    help.add("  " LAB_ACTION_KEY " ").add(m_tool->actionName());
  }
  if (m_tool->clearName() != (I18n::Message)0) {
    help.add("  " LAB_CLEAR_KEY " ").add(m_tool->clearName());
  }
  m_view.toolView()->setCamera(m_camera);
  m_tool->lookFrom(Painter(nullptr, m_camera));
  m_tool->describe(&result);
  m_view.resultView()->setTexts(result, help);
}

bool SceneController::animate(float seconds) {
  if (!m_isVisible || !m_tool->animate(seconds)) {
    return false;
  }
  reload();
  return true;
}

bool SceneController::handleAnalogInput() {
  if (!m_isVisible) {
    return false;
  }
  uint64_t now = Ion::Timing::millis();
  float seconds = std::min<uint64_t>(k_maxFrameDuration, now - m_lastTime) / 1000.0f;
  m_lastTime = now;
  bool changed = m_view.toolView()->setSeparation(m_tool->isFlat() ? 0.0f : Ion::Stereo::separation());
  Ion::Stereo::Sticks sticks = Ion::Stereo::sticks();
  if (sticks.rotateX != 0.0f || sticks.rotateY != 0.0f || sticks.zoom != 0.0f) {
    if (m_tool->isFlat()) {
      m_tool->moveCursor(k_cursorSpeed * seconds * sticks.rotateX, k_cursorSpeed * seconds * sticks.rotateY);
    } else {
      m_camera.rotate(-k_rotationSpeed * seconds * sticks.rotateX, -k_rotationSpeed * seconds * sticks.rotateY);
      m_camera.magnify(std::exp(k_magnificationSpeed * seconds * sticks.zoom));
    }
    changed = true;
  }
  changed = m_tool->animate(seconds) || changed;
  if (changed) {
    reload();
  }
  return changed;
}

bool SceneController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Left || event == Ion::Events::Right || event == Ion::Events::Up || event == Ion::Events::Down) {
    float dx = event == Ion::Events::Right ? 1.0f : (event == Ion::Events::Left ? -1.0f : 0.0f);
    float dy = event == Ion::Events::Up ? 1.0f : (event == Ion::Events::Down ? -1.0f : 0.0f);
    if (!m_tool->moveCursor(k_cursorStep * dx, k_cursorStep * dy)) {
      m_camera.rotate(-k_rotationStep * dx, -k_rotationStep * dy);
    }
  } else if (event == Ion::Events::Plus || event == Ion::Events::Minus) {
    if (m_selectedValue < 0) {
      return false;
    }
    bool wasFlat = m_tool->isFlat();
    changeValue(description(), m_settings, m_selectedValue, event == Ion::Events::Plus ? 1 : -1);
    // Other formulas may be used from now on
    m_tool->open(description(), m_settings, AppsContainer::sharedAppsContainer()->globalContext(), m_view.toolView()->bounds().size());
    if (wasFlat != m_tool->isFlat()) {
      m_view.toolView()->setSeparation(m_tool->isFlat() ? 0.0f : Ion::Stereo::separation());
    }
  } else if (event == Ion::Events::Alpha || event == Ion::Events::Shift) {
    AppsContainer::sharedAppsContainer()->setShiftAlphaStatus(Ion::Events::ShiftAlphaStatus::Default);
    if (event == Ion::Events::Alpha) {
      selectNextValue();
    } else {
      m_tool->clear();
    }
  } else if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    m_tool->action();
  } else {
    return false;
  }
  reload();
  return true;
}

}
