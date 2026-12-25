#ifndef REGRESSION_SPACE_VIEW_H
#define REGRESSION_SPACE_VIEW_H

#include "space_store.h"
#include <apps/graph/surface/scene_view.h>

namespace Regression {

// Displays the points and the surface that fits them

class SpaceView : public Graph::SceneView {
public:
  SpaceView(const SpaceStore * store);
  // To be called when the data have changed
  void computeScene(bool hasSurface);
private:
  struct Range {
    double min;
    double max;
    // From -1 to 1
    float position(double value) const { return 2.0 * (value - min) / (max - min) - 1.0; }
  };
  // Make sure that the bounds are different
  static Range RangeWithBounds(double min, double max);
  void drawScene(Graph::SurfaceRenderer * renderer) const override;

  const SpaceStore * m_store;
  bool m_hasSurface;
  Range m_ranges[SpaceStore::k_numberOfColumns];
  Graph::SurfaceMesh m_mesh;
};

}

#endif
