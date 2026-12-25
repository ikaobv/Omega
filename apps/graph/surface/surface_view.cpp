#include "surface_view.h"
#include <apps/shared/poincare_helpers.h>
#include <escher/palette.h>
#include <ion/display.h>
#include <ion/stereo.h>
#include <poincare/print_float.h>
#include <algorithm>
#include <assert.h>

using namespace Shared;

namespace Graph {

constexpr int SurfaceView::k_maxNumberOfSurfaces;

static KDColor sLeftPixels[SurfaceRenderer::k_maxWidth * SurfaceRenderer::k_maxHeight];
static KDColor sRightPixels[SurfaceRenderer::k_maxWidth * SurfaceRenderer::k_maxHeight];
static EquationMesh sEquationMesh;

SurfaceView::SurfaceView() :
  View(),
  m_numberOfMeshes(0),
  m_hasEquations(false),
  m_zMin(-1.0f),
  m_zMax(1.0f),
  m_separation(0.0f),
  m_imageIsValid(false)
{
}

void SurfaceView::computeMeshes(ContinuousFunctionStore * store, SurfaceWindow window, Poincare::Context * context) {
  m_window = window;
  m_numberOfMeshes = 0;
  m_hasEquations = false;
  sEquationMesh.clear();
  KDColor colors[k_maxNumberOfSurfaces];
  bool hasRange = false;
  int numberOfSurfaces = std::min(store->numberOfActiveSurfaces(), k_maxNumberOfSurfaces);
  for (int k = 0; k < numberOfSurfaces; k++) {
    ExpiringPointer<ContinuousFunction> f = store->modelForRecord(store->activeSurfaceAtIndex(k));
    KDColor color = f->color();
    bool isEquation = f->isEquation();
    SurfaceFunction function(f.operator->(), context);
    if (isEquation) {
      m_hasEquations = true;
      sEquationMesh.append(&function, window.max(), color);
      continue;
    }
    SurfaceMesh * mesh = m_meshes + m_numberOfMeshes;
    colors[m_numberOfMeshes++] = color;
    float step = (window.max() - window.min()) / SurfaceMesh::k_numberOfTiles;
    for (int i = 0; i < SurfaceMesh::k_numberOfPoints; i++) {
      function.evaluateRow(window.min(), step, window.min() + i * step, 0.0f, mesh->row(i), SurfaceMesh::k_numberOfPoints);
    }
    float zMin, zMax;
    if (mesh->interestingRange(&zMin, &zMax)) {
      m_zMin = hasRange ? std::min(m_zMin, zMin) : zMin;
      m_zMax = hasRange ? std::max(m_zMax, zMax) : zMax;
      hasRange = true;
    }
  }
  if (m_hasEquations) {
    m_zMin = window.min();
    m_zMax = window.max();
  } else if (!hasRange) {
    m_zMin = -1.0f;
    m_zMax = 1.0f;
  }
  // Horizontal planes, up to rounding errors
  float minHeight = 1e-5f * std::max(std::fabs(m_zMin), std::fabs(m_zMax));
  if (m_zMax - m_zMin <= minHeight) {
    float margin = std::max(1.0f, std::fabs(m_zMin));
    m_zMin -= margin;
    m_zMax += margin;
  }
  for (int k = 0; k < m_numberOfMeshes; k++) {
    m_meshes[k].computeColors(colors[k], m_zMin, m_zMax, halfHeight());
  }
  reload();
}

void SurfaceView::setCamera(SurfaceCamera camera) {
  m_camera = camera;
  reload();
}

bool SurfaceView::setSeparation(float separation) {
  if (separation == m_separation) {
    return false;
  }
  m_separation = separation;
  reload();
  return true;
}

void SurfaceView::reload() {
  m_imageIsValid = false;
  markRectAsDirty(bounds());
}

void SurfaceView::render() const {
  constexpr int bufferSize = Poincare::PrintFloat::k_maxFloatCharSize;
  constexpr int precision = 3;
  char xyMin[bufferSize], xyMax[bufferSize], zMin[bufferSize], zMax[bufferSize];
  PoincareHelpers::ConvertFloatToText<float>(m_window.min(), xyMin, bufferSize, precision);
  PoincareHelpers::ConvertFloatToText<float>(m_window.max(), xyMax, bufferSize, precision);
  PoincareHelpers::ConvertFloatToText<float>(m_zMin, zMin, bufferSize, precision);
  PoincareHelpers::ConvertFloatToText<float>(m_zMax, zMax, bufferSize, precision);
  SurfaceRenderer::Style style = {Palette::BackgroundHard, Palette::SecondaryText, Palette::PrimaryText};
  SurfaceRenderer::Labels labels = {xyMin, xyMax, zMin, zMax};

  bool stereo = m_separation > 0.0f;
  float eyeOffset = m_separation * SurfaceRenderer::k_maxEyeOffset;
  for (int eye = 0; eye < 1 + stereo; eye++) {
    SurfaceRenderer renderer(eye == 0 ? sLeftPixels : sRightPixels, bounds().size(), m_camera, eye == 0 ? -eyeOffset : eyeOffset, halfHeight());
    renderer.drawBackground(style, labels);
    for (int k = 0; k < m_numberOfMeshes; k++) {
      renderer.drawMesh(m_meshes + k, m_zMin, m_zMax);
    }
    if (m_hasEquations) {
      renderer.drawMesh(&sEquationMesh);
    }
  }
  m_imageIsValid = true;
}

void SurfaceView::drawRect(KDContext * ctx, KDRect rect) const {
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
