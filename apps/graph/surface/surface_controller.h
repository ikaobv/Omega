#ifndef GRAPH_SURFACE_CONTROLLER_H
#define GRAPH_SURFACE_CONTROLLER_H

#include "scene_controller.h"
#include "surface_view.h"
#include <escher/alternate_empty_view_delegate.h>

namespace Graph {

class SurfaceController : public SceneController, public AlternateEmptyViewDefaultDelegate {
public:
  SurfaceController(Responder * parentResponder, SurfaceWindow * window, SurfaceCamera * camera);

  // ViewController
  const char * title() override { return "3D"; }
  void viewWillAppear() override;
  TELEMETRY_ID("Surface");

  // Responder
  bool handleEvent(Ion::Events::Event event) override;

  // AlternateEmptyViewDefaultDelegate
  bool isEmpty() const override;
  I18n::Message emptyMessage() override;
  Responder * defaultController() override;
private:
  SceneView * sceneView() override { return &m_view; }
  void computeMeshes();
  float defaultHalfWidth() const;

  SurfaceView m_view;
  SurfaceWindow * m_window;
};

}

#endif
