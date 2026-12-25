#include "space_graph_controller.h"
#include <assert.h>

namespace Regression {

View * SpaceGraphController::ContentView::subviewAtIndex(int index) {
  assert(index >= 0 && index < 2);
  return index == 0 ? static_cast<View *>(&m_spaceView) : static_cast<View *>(&m_bannerView);
}

void SpaceGraphController::ContentView::layoutSubviews(bool force) {
  KDCoordinate bannerHeight = m_bannerView.minimalHeightForOptimalDisplayGivenWidth(bounds().width());
  m_spaceView.setFrame(KDRect(0, 0, bounds().width(), bounds().height() - bannerHeight), force);
  m_bannerView.setFrame(KDRect(0, bounds().height() - bannerHeight, bounds().width(), bannerHeight), force);
}

SpaceGraphController::SpaceGraphController(Responder * parentResponder, SpaceStore * store, Graph::SurfaceCamera * camera) :
  SceneController(parentResponder, camera),
  m_store(store),
  m_contentView(store)
{
}

const char * SpaceGraphController::title() {
  return I18n::translate(I18n::Message::SurfacesButton);
}

void SpaceGraphController::viewWillAppear() {
  bool hasSurface = m_store->fit();
  if (hasSurface) {
    m_contentView.bannerView()->displaySurface(m_store);
  } else {
    m_contentView.bannerView()->displayMessage(I18n::Message::DataNotSuitableForRegression);
  }
  m_contentView.spaceView()->computeScene(hasSurface);
  m_contentView.reload();
  SceneController::viewWillAppear();
}

bool SpaceGraphController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Plus || event == Ion::Events::Minus) {
    constexpr float k_magnificationStep = 1.25f;
    m_camera->magnify(event == Ion::Events::Plus ? k_magnificationStep : 1.0f / k_magnificationStep);
    sceneView()->setCamera(*m_camera);
    return true;
  }
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    resetCamera();
    return true;
  }
  return SceneController::handleEvent(event);
}

}
