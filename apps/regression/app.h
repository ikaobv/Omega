#ifndef REGRESSION_APP_H
#define REGRESSION_APP_H

#include <escher.h>
#include "../shared/text_field_delegate_app.h"
#include "calculation_controller.h"
#include "graph_controller.h"
#include "regression_controller.h"
#include "store.h"
#include "store_controller.h"
#if REGRESSION_SURFACES
#include "space/space_data_controller.h"
#endif
#include "../shared/shared_app.h"

namespace Regression {

class App : public Shared::TextFieldDelegateApp {
public:
  class Descriptor : public ::App::Descriptor {
  public:
    I18n::Message name() override;
    I18n::Message upperName() override;
    App::Descriptor::ExaminationLevel examinationLevel() override;
    const Image * icon() override;
  };
  class Snapshot : public ::SharedApp::Snapshot, public TabViewDataSource {
  public:
    Snapshot();
    App * unpack(Container * container) override;
    void reset() override;
#if ION_SAVED_FILES
    void save(SessionText * text) override;
    bool restore(SessionLine * line) override;
#endif
    Descriptor * descriptor() override;
    Store * store() { return &m_store; }
    Shared::CurveViewCursor * cursor() { return &m_cursor; }
    int * graphSelectedDotIndex() { return &m_graphSelectedDotIndex; }
    int * selectedSeriesIndex() { return &m_selectedSeriesIndex; }
    uint32_t * rangeVersion() { return &m_rangeVersion; }
#if REGRESSION_SURFACES
    SpaceStore * spaceStore() { return &m_spaceStore; }
    Graph::SurfaceCamera * spaceCamera() { return &m_spaceCamera; }
#endif
  private:
    void tidy() override;
    Store m_store;
    Shared::CurveViewCursor m_cursor;
    int m_graphSelectedDotIndex;
    uint32_t m_rangeVersion;
    int m_selectedSeriesIndex;
#if REGRESSION_SURFACES
    SpaceStore m_spaceStore;
    Graph::SurfaceCamera m_spaceCamera;
#endif
  };
  static App * app() {
    return static_cast<App *>(Container::activeApp());
  }
  TELEMETRY_ID("Regression");
  RegressionController * regressionController() { return &m_regressionController; }
#if REGRESSION_SURFACES
  bool processEvent(Ion::Events::Event event) override;
#endif
private:
  App(Snapshot * snapshot, Poincare::Context * parentContext);
  CalculationController m_calculationController;
  AlternateEmptyViewController m_calculationAlternateEmptyViewController;
  ButtonRowController m_calculationHeader;
  GraphController m_graphController;
  AlternateEmptyViewController m_graphAlternateEmptyViewController;
  ButtonRowController m_graphHeader;
  StackViewController m_graphStackViewController;
  StoreController m_storeController;
  ButtonRowController m_storeHeader;
  StackViewController m_storeStackViewController;
#if REGRESSION_SURFACES
  SpaceDataController m_spaceDataController;
  ButtonRowController m_spaceHeader;
  StackViewController m_spaceStackViewController;
#endif
  TabViewController m_tabViewController;
  RegressionController m_regressionController;
};

}

#endif
