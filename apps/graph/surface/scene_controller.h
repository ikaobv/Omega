#ifndef GRAPH_SCENE_CONTROLLER_H
#define GRAPH_SCENE_CONTROLLER_H

#include "scene_view.h"
#include <escher/view_controller.h>

namespace Graph {

/* SceneController lets the user turn around a SceneView with the arrows, or with
 * the sticks if the device has some. */

class SceneController : public ViewController {
public:
  SceneController(Responder * parentResponder, SurfaceCamera * camera);

  /* Follow the sticks and the 3D slider. Unlike other events, they are handled
   * even when the tab bar is selected. Return true if the view has changed. */
  bool handleAnalogInput();

  // ViewController
  View * view() override { return sceneView(); }
  void viewWillAppear() override;
  void viewDidDisappear() override;

  // Responder
  bool handleEvent(Ion::Events::Event event) override;
protected:
  virtual SceneView * sceneView() = 0;
  void resetCamera();
  SurfaceCamera * m_camera;
private:
  static constexpr float k_rotationStep = 0.15f; // Radians per key press
  static constexpr float k_rotationSpeed = 2.0f; // Radians per second
  static constexpr float k_magnificationSpeed = 1.5f; // Per second
  static constexpr int k_maxFrameDuration = 100; // Milliseconds
  uint64_t m_lastAnalogInputTime;
  bool m_isVisible;
};

}

#endif
