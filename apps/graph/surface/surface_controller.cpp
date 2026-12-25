#include "surface_controller.h"
#include "../app.h"
#include <ion/stereo.h>
#include <ion/timing.h>
#include <poincare/preferences.h>
#include <poincare/trigonometry.h>
#include <algorithm>
#include <cmath>

using namespace Poincare;

namespace Graph {

SurfaceController::SurfaceController(Responder * parentResponder, SurfaceWindow * window, SurfaceCamera * camera) :
  ViewController(parentResponder),
  m_view(),
  m_window(window),
  m_camera(camera),
  m_lastAnalogInputTime(0),
  m_isVisible(false)
{
}

void SurfaceController::viewWillAppear() {
  ViewController::viewWillAppear();
  m_isVisible = true;
  m_view.setCamera(*m_camera);
  m_view.setSeparation(Ion::Stereo::separation());
  computeMeshes();
  Ion::Stereo::setAnalogInputEnabled(true);
}

void SurfaceController::viewDidDisappear() {
  m_isVisible = false;
  Ion::Stereo::setAnalogInputEnabled(false);
  Ion::Stereo::hide();
  ViewController::viewDidDisappear();
}

void SurfaceController::computeMeshes() {
  App * app = App::app();
  if (m_window->isAutomatic()) {
    m_window->halfWidth = defaultHalfWidth();
  }
  m_view.computeMeshes(app->functionStore(), *m_window, app->localContext());
}

float SurfaceController::defaultHalfWidth() const {
  Preferences::AngleUnit angleUnit = Preferences::sharedPreferences()->angleUnit();
  App * app = App::app();
  ContinuousFunctionStore * store = app->functionStore();
  int numberOfSurfaces = store->numberOfActiveSurfaces();
  float result = 0.0f;
  for (int i = 0; i < numberOfSurfaces; i++) {
    Shared::ExpiringPointer<Shared::ContinuousFunction> f = store->modelForRecord(store->activeSurfaceAtIndex(i));
    bool isTrigonometric = f->expressionReduced(app->localContext()).hasExpression([](const Expression e, const void * context) {
      return e.type() == ExpressionNode::Type::Sine
          || e.type() == ExpressionNode::Type::Cosine
          || e.type() == ExpressionNode::Type::Tangent;
    }, nullptr);
    if (isTrigonometric && angleUnit != Preferences::AngleUnit::Radian) {
      /* sin(x) looks flat between -5° and 5°. Display a whole number of periods
       * if there are trigonometric functions. */
      return 2.0f * Trigonometry::PiInAngleUnit(angleUnit);
    }
    if (f->isEquation()) {
      SurfaceFunction function(f.operator->(), app->localContext());
      result = std::max(result, EquationMesh::InterestingHalfWidth(&function));
    }
  }
  constexpr float k_defaultHalfWidth = 5.0f;
  return result > 0.0f ? result : k_defaultHalfWidth;
}

bool SurfaceController::handleAnalogInput() {
  if (!m_isVisible) {
    return false;
  }
  uint64_t now = Ion::Timing::millis();
  // Do not jump when a stick is moved after having been released for a while
  int duration = std::min<uint64_t>(k_maxFrameDuration, now - m_lastAnalogInputTime);
  m_lastAnalogInputTime = now;
  bool changed = m_view.setSeparation(Ion::Stereo::separation());
  Ion::Stereo::Sticks sticks = Ion::Stereo::sticks();
  if (sticks.rotateX != 0.0f || sticks.rotateY != 0.0f || sticks.zoom != 0.0f) {
    float seconds = duration / 1000.0f;
    m_camera->rotate(-k_rotationSpeed * seconds * sticks.rotateX, -k_rotationSpeed * seconds * sticks.rotateY);
    m_camera->magnify(std::exp(k_magnificationSpeed * seconds * sticks.zoom));
    m_view.setCamera(*m_camera);
    changed = true;
  }
  return changed;
}

bool SurfaceController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Left || event == Ion::Events::Right) {
    m_camera->rotate(event == Ion::Events::Left ? k_rotationStep : -k_rotationStep, 0.0f);
  } else if (event == Ion::Events::Up || event == Ion::Events::Down) {
    m_camera->rotate(0.0f, event == Ion::Events::Up ? -k_rotationStep : k_rotationStep);
  } else if (event == Ion::Events::Plus || event == Ion::Events::Minus) {
    if (m_window->zoom(event == Ion::Events::Plus ? 0.5f : 2.0f)) {
      computeMeshes();
    }
    return true;
  } else if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    *m_camera = SurfaceCamera();
    *m_window = SurfaceWindow();
    computeMeshes();
  } else {
    return false;
  }
  m_view.setCamera(*m_camera);
  return true;
}

bool SurfaceController::isEmpty() const {
  return App::app()->functionStore()->numberOfActiveSurfaces() == 0;
}

I18n::Message SurfaceController::emptyMessage() {
  return I18n::Message::NoActivatedSurface;
}

Responder * SurfaceController::defaultController() {
  // The AlternateEmptyViewController is directly inside the TabViewController
  return parentResponder()->parentResponder();
}

}
