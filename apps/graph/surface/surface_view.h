#ifndef GRAPH_SURFACE_VIEW_H
#define GRAPH_SURFACE_VIEW_H

#include "equation_mesh.h"
#include "surface_mesh.h"
#include "surface_renderer.h"
#include "../continuous_function_store.h"
#include <escher/view.h>
#include <poincare/context.h>

namespace Graph {

class SurfaceView : public View {
public:
  SurfaceView();
  void drawRect(KDContext * ctx, KDRect rect) const override;

  /* Sample the active surfaces. This is the slow part, to be done only when the
   * functions or the window change. */
  void computeMeshes(ContinuousFunctionStore * store, SurfaceWindow window, Poincare::Context * context);
  void setCamera(SurfaceCamera camera);
  // The separation is between 0 and 1. Return true if the image has changed.
  bool setSeparation(float separation);
  void reload();
private:
  static constexpr int k_maxNumberOfSurfaces = 4;
  float halfHeight() const { return m_hasEquations ? SurfaceRenderer::k_cubeHalfHeight : SurfaceRenderer::k_halfHeight; }
  void render() const;

  SurfaceMesh m_meshes[k_maxNumberOfSurfaces];
  int m_numberOfMeshes;
  bool m_hasEquations;
  SurfaceWindow m_window;
  float m_zMin;
  float m_zMax;
  SurfaceCamera m_camera;
  float m_separation;
  mutable bool m_imageIsValid;
};

}

#endif
