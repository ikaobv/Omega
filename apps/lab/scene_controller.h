#ifndef LAB_SCENE_CONTROLLER_H
#define LAB_SCENE_CONTROLLER_H

#include "tool.h"
#include <apps/graph/surface/scene_view.h>
#include <escher.h>

namespace Lab {

class ToolView : public Graph::SceneView {
public:
  ToolView() : m_tool(nullptr) {}
  void setTool(Tool * tool) { m_tool = tool; }
  void setCamera(Graph::SurfaceCamera camera) {
    m_toolCamera = camera;
    SceneView::setCamera(camera);
  }
private:
  // Tools use a cube, for the three axes to have the same scale
  float halfHeight() const override { return Graph::SurfaceRenderer::k_cubeHalfHeight; }
  void drawScene(Graph::SurfaceRenderer * renderer) const override;
  Tool * m_tool;
  Graph::SurfaceCamera m_toolCamera;
};

// The results, and what the keys do

class ResultView : public View {
public:
  static constexpr KDCoordinate k_height = 32;
  void setTexts(const Text & result, const Text & help);
  void drawRect(KDContext * ctx, KDRect rect) const override;
private:
  Text m_result;
  Text m_help;
};

class SceneController : public ViewController {
public:
  SceneController(Responder * parentResponder);
  void setTool(int index, Settings * settings);
  /* Follow the sticks and the 3D slider, and animate the scene. Return true if
   * the view has changed. */
  bool handleAnalogInput();
  /* Without a smooth animation, scenes are animated by a slow timer. */
  bool needsTimer() const { return m_isVisible && !m_isAnimated; }
  Timer * timer() { return &m_timer; }
  static void changeValue(const ToolDescription * description, Settings * settings, int index, int direction);
  // ViewController
  const char * title() override { return I18n::translate(Tools[m_index].name); }
  View * view() override { return &m_view; }
  DisplayParameter displayParameter() override { return DisplayParameter::WantsMaximumSpace; }
  void viewWillAppear() override;
  void viewDidDisappear() override;
  TELEMETRY_ID("LabScene");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
private:
  class ContentView : public View {
  public:
    ToolView * toolView() { return &m_toolView; }
    ResultView * resultView() { return &m_resultView; }
  private:
    int numberOfSubviews() const override { return 2; }
    View * subviewAtIndex(int index) override { return index == 0 ? static_cast<View *>(&m_toolView) : &m_resultView; }
    void layoutSubviews(bool force = false) override;
    ToolView m_toolView;
    ResultView m_resultView;
  };
  class AnimationTimer : public Timer {
  public:
    AnimationTimer(SceneController * controller) : Timer(1), m_controller(controller) {}
  private:
    bool fire() override { return m_controller->animate(Timer::TickDuration / 1000.0f); }
    SceneController * m_controller;
  };
  static constexpr float k_magnification = 1.4f; // At first
  static constexpr float k_rotationStep = 0.15f; // Radians per key press
  static constexpr float k_rotationSpeed = 2.0f; // Radians per second
  static constexpr float k_magnificationSpeed = 1.5f; // Per second
  static constexpr float k_cursorStep = 8.0f; // Pixels per key press
  static constexpr float k_cursorSpeed = 110.0f; // Pixels per second
  static constexpr int k_maxFrameDuration = 100; // Milliseconds
  const ToolDescription * description() const { return Tools + m_index; }
  bool animate(float seconds);
  void selectNextValue();
  void reload();
  ContentView m_view;
  AnimationTimer m_timer;
  Graph::SurfaceCamera m_camera;
  Tool * m_tool;
  Settings * m_settings;
  uint64_t m_lastTime;
  int m_index;
  int m_selectedValue; // The one that plus and minus change. -1 if none.
  bool m_isVisible;
  bool m_isAnimated;
};

}

#endif
