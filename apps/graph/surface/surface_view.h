#ifndef GRAPH_SURFACE_VIEW_H
#define GRAPH_SURFACE_VIEW_H

#include "equation_mesh.h"
#include "surface_mesh.h"
#include "scene_view.h"
#include "../continuous_function_store.h"
#include <poincare/context.h>

namespace Graph {

class SurfaceView : public SceneView {
public:
  SurfaceView();

  /* Sample the active surfaces. This is the slow part, to be done only when the
   * functions or the window change. */
  void computeMeshes(ContinuousFunctionStore * store, SurfaceWindow window, Poincare::Context * context);
private:
  static constexpr int k_maxNumberOfSurfaces = 4;
  float halfHeight() const override { return m_hasEquations ? SurfaceRenderer::k_cubeHalfHeight : SurfaceRenderer::k_halfHeight; }
  void drawScene(SurfaceRenderer * renderer) const override;

  SurfaceMesh m_meshes[k_maxNumberOfSurfaces];
  int m_numberOfMeshes;
  bool m_hasEquations;
  SurfaceWindow m_window;
  float m_zMin;
  float m_zMax;
};

}

#endif
