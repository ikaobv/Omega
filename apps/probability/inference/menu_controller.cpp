#include "menu_controller.h"

namespace Probability {

InferenceMenuController::InferenceMenuController(Responder * parentResponder, Inference * inference, InferenceFormController * formController) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this),
  m_cells{},
  m_inference(inference),
  m_formController(formController)
{
}

I18n::Message InferenceMenuController::TestName(Inference::Test test) {
  constexpr I18n::Message names[Inference::k_numberOfTests] = {
    I18n::Message::InferenceMeanZ,
    I18n::Message::InferenceMeanT,
    I18n::Message::InferenceTwoMeansZ,
    I18n::Message::InferenceTwoMeansT,
    I18n::Message::InferenceProportion,
    I18n::Message::InferenceTwoProportions,
    I18n::Message::InferenceGoodness,
    I18n::Message::InferenceIndependence
  };
  return names[static_cast<int>(test)];
}

void InferenceMenuController::viewWillAppear() {
  ViewController::viewWillAppear();
  selectCellAtLocation(0, static_cast<int>(m_inference->test()));
  m_selectableTableView.reloadData(false);
}

void InferenceMenuController::didBecomeFirstResponder() {
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool InferenceMenuController::handleEvent(Ion::Events::Event event) {
  StackViewController * stack = static_cast<StackViewController *>(parentResponder());
  if (event == Ion::Events::OK || event == Ion::Events::EXE || event == Ion::Events::Right) {
    m_inference->setTest(static_cast<Inference::Test>(selectedRow()));
    m_formController->willOpenTest();
    stack->push(m_formController, Palette::BannerSecondText, Palette::BannerSecondBackground, Palette::BannerSecondBorder);
    return true;
  }
  if (event == Ion::Events::Left) {
    stack->pop();
    return true;
  }
  return false;
}

void InferenceMenuController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  static_cast<MessageTableCellWithChevron *>(cell)->setMessage(TestName(static_cast<Inference::Test>(index)));
}

}
