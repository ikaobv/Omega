#ifndef REGRESSION_SPACE_GRAPH_CONTROLLER_H
#define REGRESSION_SPACE_GRAPH_CONTROLLER_H

#include "space_banner_view.h"
#include "space_view.h"
#include <apps/graph/surface/scene_controller.h>

namespace Regression {

class SpaceGraphController : public Graph::SceneController {
public:
  SpaceGraphController(Responder * parentResponder, SpaceStore * store, Graph::SurfaceCamera * camera);
  // ViewController
  const char * title() override;
  View * view() override { return &m_contentView; }
  DisplayParameter displayParameter() override { return DisplayParameter::WantsMaximumSpace; }
  void viewWillAppear() override;
  TELEMETRY_ID("SpaceGraph");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
private:
  class ContentView : public View {
  public:
    ContentView(const SpaceStore * store) : m_spaceView(store) {}
    SpaceView * spaceView() { return &m_spaceView; }
    SpaceBannerView * bannerView() { return &m_bannerView; }
    void reload() { layoutSubviews(true); }
  private:
    int numberOfSubviews() const override { return 2; }
    View * subviewAtIndex(int index) override;
    void layoutSubviews(bool force = false) override;
    SpaceView m_spaceView;
    SpaceBannerView m_bannerView;
  };
  Graph::SceneView * sceneView() override { return m_contentView.spaceView(); }
  SpaceStore * m_store;
  ContentView m_contentView;
};

}

#endif
