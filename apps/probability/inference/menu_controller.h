#ifndef PROBABILITY_INFERENCE_MENU_CONTROLLER_H
#define PROBABILITY_INFERENCE_MENU_CONTROLLER_H

#include "form_controller.h"

namespace Probability {

// The list of tests
class InferenceMenuController : public ViewController, public SimpleListViewDataSource, public SelectableTableViewDataSource {
public:
  InferenceMenuController(Responder * parentResponder, Inference * inference, InferenceFormController * formController);
  static I18n::Message TestName(Inference::Test test);
  // ViewController
  View * view() override { return &m_selectableTableView; }
  const char * title() override { return I18n::translate(I18n::Message::Inference); }
  void viewWillAppear() override;
  TELEMETRY_ID("InferenceMenu");
  // Responder
  void didBecomeFirstResponder() override;
  bool handleEvent(Ion::Events::Event event) override;
  // SimpleListViewDataSource
  int numberOfRows() const override { return Inference::k_numberOfTests; }
  KDCoordinate cellHeight() override { return Metric::ParameterCellHeight; }
  HighlightCell * reusableCell(int index) override { return m_cells + index; }
  int reusableCellCount() const override { return Inference::k_numberOfTests; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
private:
  SelectableTableView m_selectableTableView;
  MessageTableCellWithChevron m_cells[Inference::k_numberOfTests];
  Inference * m_inference;
  InferenceFormController * m_formController;
};

}

#endif
