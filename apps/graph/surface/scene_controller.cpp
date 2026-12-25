#include "scene_controller.h"
#include <ion/stereo.h>
#include <ion/timing.h>
#include <algorithm>
#include <cmath>

namespace Graph {

SceneController::SceneController(Responder * parentResponder, SurfaceCamera * camera) :
  ViewController(parentResponder),
  m_camera(camera),
  m_lastAnalogInputTime(0),
  m_isVisible(false)
{
}

void SceneController::viewWillAppear() {
  ViewController::viewWillAppear();
  m_isVisible = true;
  sceneView()->setCamera(*m_camera);
  sceneView()->setSeparation(Ion::Stereo::separation());
  Ion::Stereo::setAnalogInputEnabled(true);
}

void SceneController::viewDidDisappear() {
  m_isVisible = false;
  Ion::Stereo::setAnalogInputEnabled(false);
  Ion::Stereo::hide();
  ViewController::viewDidDisappear();
}

void SceneController::resetCamera() {
  *m_camera = SurfaceCamera();
  sceneView()->setCamera(*m_camera);
}

bool SceneController::handleAnalogInput() {
  if (!m_isVisible) {
    return false;
  }
  uint64_t now = Ion::Timing::millis();
  // Do not jump when a stick is moved after having been released for a while
  int duration = std::min<uint64_t>(k_maxFrameDuration, now - m_lastAnalogInputTime);
  m_lastAnalogInputTime = now;
  bool changed = sceneView()->setSeparation(Ion::Stereo::separation());
  Ion::Stereo::Sticks sticks = Ion::Stereo::sticks();
  if (sticks.rotateX != 0.0f || sticks.rotateY != 0.0f || sticks.zoom != 0.0f) {
    float seconds = duration / 1000.0f;
    m_camera->rotate(-k_rotationSpeed * seconds * sticks.rotateX, -k_rotationSpeed * seconds * sticks.rotateY);
    m_camera->magnify(std::exp(k_magnificationSpeed * seconds * sticks.zoom));
    sceneView()->setCamera(*m_camera);
    changed = true;
  }
  return changed;
}

bool SceneController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Left || event == Ion::Events::Right) {
    m_camera->rotate(event == Ion::Events::Left ? k_rotationStep : -k_rotationStep, 0.0f);
  } else if (event == Ion::Events::Up || event == Ion::Events::Down) {
    m_camera->rotate(0.0f, event == Ion::Events::Up ? -k_rotationStep : k_rotationStep);
  } else {
    return false;
  }
  sceneView()->setCamera(*m_camera);
  return true;
}

}
