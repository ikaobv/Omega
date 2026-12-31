#ifndef MATRICES_APP_H
#define MATRICES_APP_H

#include "data_controller.h"
#include "solution_controller.h"
#include "../shared/shared_app.h"
#include "../shared/text_field_delegate_app.h"
#include <escher.h>

namespace Matrices {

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
    App * unpack(Container * container) override;
    void reset() override;
#if ION_SAVED_FILES
    void save(SessionText * text) override;
    bool restore(SessionLine * line) override;
#endif
    Descriptor * descriptor() override;
    MatrixStore * store() { return &m_store; }
  private:
    MatrixStore m_store;
  };
  TELEMETRY_ID("Matrices");
private:
  App(Snapshot * snapshot);
  Solution m_solution;
  DataController m_dataController;
  ButtonRowController m_dataHeader;
  StackViewController m_dataStackViewController;
  SolutionController m_resultController;
  SolutionController m_stepsController;
  TabViewController m_tabViewController;
};

}

#endif
