#include "scene_view.h"
#include <ion/stereo.h>

namespace Graph {

// There is only one scene at a time on the screen
static KDColor sLeftPixels[SurfaceRenderer::k_maxWidth * SurfaceRenderer::k_maxHeight];
static KDColor sRightPixels[SurfaceRenderer::k_maxWidth * SurfaceRenderer::k_maxHeight];

SceneView::SceneView() :
  View(),
  m_separation(0.0f),
  m_imageIsValid(false)
{
}

void SceneView::setCamera(SurfaceCamera camera) {
  m_camera = camera;
  reload();
}

bool SceneView::setSeparation(float separation) {
  if (separation == m_separation) {
    return false;
  }
  m_separation = separation;
  reload();
  return true;
}

void SceneView::reload() {
  m_imageIsValid = false;
  markRectAsDirty(bounds());
}

void SceneView::render() const {
  bool stereo = m_separation > 0.0f;
  float eyeOffset = m_separation * SurfaceRenderer::k_maxEyeOffset;
  for (int eye = 0; eye < 1 + stereo; eye++) {
    SurfaceRenderer renderer(eye == 0 ? sLeftPixels : sRightPixels, bounds().size(), m_camera, eye == 0 ? -eyeOffset : eyeOffset, halfHeight());
    drawScene(&renderer);
  }
  m_imageIsValid = true;
}

void SceneView::drawRect(KDContext * ctx, KDRect rect) const {
  if (!m_imageIsValid) {
    render();
  }
  ctx->fillRectWithPixels(bounds(), sLeftPixels, nullptr);
  if (m_separation > 0.0f) {
    Ion::Stereo::show(bounds().translatedBy(ctx->origin()), sLeftPixels, sRightPixels);
  } else {
    Ion::Stereo::hide();
  }
}

}
