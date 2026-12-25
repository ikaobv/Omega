#ifndef GRAPH_SURFACE_CONTROLLER_H
#define GRAPH_SURFACE_CONTROLLER_H

#include "surface_view.h"
#include <escher/alternate_empty_view_delegate.h>
#include <escher/view_controller.h>

namespace Graph {

class SurfaceController : public ViewController, public AlternateEmptyViewDefaultDelegate {
public:
  SurfaceController(Responder * parentResponder, SurfaceWindow * window, SurfaceCamera * camera);

  /* Follow the sticks and the 3D slider. Unlike other events, they are handled
   * even when the tab bar is selected. Return true if the view has changed. */
  bool handleAnalogInput();

  // ViewController
  const char * title() override { return "3D"; }
  View * view() override { return &m_view; }
  void viewWillAppear() override;
  void viewDidDisappear() override;
  TELEMETRY_ID("Surface");

  // Responder
  bool handleEvent(Ion::Events::Event event) override;

  // AlternateEmptyViewDefaultDelegate
  bool isEmpty() const override;
  I18n::Message emptyMessage() override;
  Responder * defaultController() override;
private:
  static constexpr float k_rotationStep = 0.15f; // Radians per key press
  static constexpr float k_rotationSpeed = 2.0f; // Radians per second
  static constexpr float k_magnificationSpeed = 1.5f; // Per second
  static constexpr int k_maxFrameDuration = 100; // Milliseconds
  void computeMeshes();
  float defaultHalfWidth() const;

  SurfaceView m_view;
  SurfaceWindow * m_window;
  SurfaceCamera * m_camera;
  uint64_t m_lastAnalogInputTime;
  bool m_isVisible;
};

}

#endif
