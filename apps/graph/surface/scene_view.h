#ifndef GRAPH_SCENE_VIEW_H
#define GRAPH_SCENE_VIEW_H

#include "surface_renderer.h"
#include <escher/view.h>

namespace Graph {

/* SceneView displays a three-dimensional scene. On devices with a stereoscopic
 * screen, it is drawn once per eye. */

class SceneView : public View {
public:
  SceneView();
  void drawRect(KDContext * ctx, KDRect rect) const override;
  void setCamera(SurfaceCamera camera);
  // The separation is between 0 and 1. Return true if the image has changed.
  bool setSeparation(float separation);
  // To be called when the scene changes
  void reload();
private:
  virtual float halfHeight() const { return SurfaceRenderer::k_halfHeight; }
  virtual void drawScene(SurfaceRenderer * renderer) const = 0;
  void render() const;

  SurfaceCamera m_camera;
  float m_separation;
  mutable bool m_imageIsValid;
};

}

#endif
