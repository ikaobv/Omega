#include "surface_controller.h"
#include "../app.h"
#include <poincare/preferences.h>
#include <poincare/trigonometry.h>
#include <algorithm>

using namespace Poincare;

namespace Graph {

SurfaceController::SurfaceController(Responder * parentResponder, SurfaceWindow * window, SurfaceCamera * camera) :
  SceneController(parentResponder, camera),
  m_view(),
  m_window(window)
{
}

void SurfaceController::viewWillAppear() {
  SceneController::viewWillAppear();
  computeMeshes();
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

bool SurfaceController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Plus || event == Ion::Events::Minus) {
    if (m_window->zoom(event == Ion::Events::Plus ? 0.5f : 2.0f)) {
      computeMeshes();
    }
    return true;
  }
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    *m_window = SurfaceWindow();
    computeMeshes();
    resetCamera();
    return true;
  }
  return SceneController::handleEvent(event);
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
