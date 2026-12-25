#include "space_view.h"
#include <apps/shared/poincare_helpers.h>
#include <escher/palette.h>
#include <algorithm>
#include <assert.h>
#include <cmath>

using namespace Graph;
using namespace Shared;

namespace Regression {

SpaceView::SpaceView(const SpaceStore * store) :
  SceneView(),
  m_store(store),
  m_hasSurface(false),
  m_ranges{{-1.0, 1.0}, {-1.0, 1.0}, {-1.0, 1.0}}
{
}

SpaceView::Range SpaceView::RangeWithBounds(double min, double max) {
  double magnitude = std::max(std::fabs(min), std::fabs(max));
  if (max - min <= 1e-6 * magnitude || max == min) {
    double margin = magnitude > 0.0 ? 0.5 * magnitude : 1.0;
    return {min - margin, max + margin};
  }
  return {min, max};
}

void SpaceView::computeScene(bool hasSurface) {
  assert(m_store->numberOfPoints() > 0);
  m_hasSurface = hasSurface;
  double min, max;
  for (int i = 0; i < 2; i++) {
    m_store->range(i, &min, &max);
    m_ranges[i] = RangeWithBounds(min, max);
  }
  m_store->range(2, &min, &max);
  if (m_hasSurface) {
    /* Show the whole surface if it does not go far away from the points. */
    double zMin = min;
    double zMax = max;
    constexpr int n = SurfaceMesh::k_numberOfPoints;
    const double xStep = (m_ranges[0].max - m_ranges[0].min) / SurfaceMesh::k_numberOfTiles;
    const double yStep = (m_ranges[1].max - m_ranges[1].min) / SurfaceMesh::k_numberOfTiles;
    for (int i = 0; i < n; i++) {
      for (int j = 0; j < n; j++) {
        double z = m_store->evaluate(m_ranges[0].min + j * xStep, m_ranges[1].min + i * yStep);
        m_mesh.row(i)[j] = z;
        zMin = std::min(zMin, z);
        zMax = std::max(zMax, z);
      }
    }
    const double margin = max - min;
    min = margin > 0.0 ? std::max(zMin, min - margin) : zMin;
    max = margin > 0.0 ? std::min(zMax, max + margin) : zMax;
  }
  m_ranges[2] = RangeWithBounds(min, max);
  if (m_hasSurface) {
    m_mesh.computeColors(Palette::DataColor[1], m_ranges[2].min, m_ranges[2].max, SurfaceRenderer::k_halfHeight);
  }
  reload();
}

void SpaceView::drawScene(SurfaceRenderer * renderer) const {
  constexpr int bufferSize = Poincare::PrintFloat::k_maxFloatCharSize;
  constexpr int precision = 3;
  char bounds[SpaceStore::k_numberOfColumns][2][bufferSize];
  for (int i = 0; i < SpaceStore::k_numberOfColumns; i++) {
    PoincareHelpers::ConvertFloatToText<float>(m_ranges[i].min, bounds[i][0], bufferSize, precision);
    PoincareHelpers::ConvertFloatToText<float>(m_ranges[i].max, bounds[i][1], bufferSize, precision);
  }
  SurfaceRenderer::Style style = {Palette::BackgroundHard, Palette::SecondaryText, Palette::PrimaryText};
  renderer->drawBackground(style, {bounds[0][0], bounds[0][1], bounds[1][0], bounds[1][1], bounds[2][0], bounds[2][1]});
  if (m_hasSurface) {
    renderer->drawMesh(&m_mesh, m_ranges[2].min, m_ranges[2].max);
  }
  for (int j = 0; j < m_store->numberOfPoints(); j++) {
    double x = m_store->get(0, j);
    double y = m_store->get(1, j);
    float px = m_ranges[0].position(x);
    float py = m_ranges[1].position(y);
    float pz = SurfaceRenderer::k_halfHeight * m_ranges[2].position(m_store->get(2, j));
    if (m_hasSurface) {
      float surface = std::max(-1.0f, std::min(1.0f, m_ranges[2].position(m_store->evaluate(x, y))));
      renderer->drawStem(px, py, pz, SurfaceRenderer::k_halfHeight * surface, Palette::DataColor[0]);
    }
    renderer->drawPoint(px, py, pz, Palette::DataColor[0]);
  }
}

}
