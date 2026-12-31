#include "curve_parameter_controller.h"
#include "graph_controller.h"
#include "../app.h"
#include <assert.h>
#include <apps/i18n.h>

using namespace Shared;

namespace Sequence {

CurveParameterController::CurveParameterController(::InputEventHandlerDelegate * inputEventHandlerDelegate, GraphController * graphController, InteractiveCurveViewRange * graphRange, CurveViewCursor * cursor) :
  FunctionCurveParameterController(),
  m_goToParameterController(this, inputEventHandlerDelegate, graphRange, cursor),
  m_sumCell(I18n::Message::TermSum),
  m_cobwebCell(I18n::Message::Cobweb),
  m_limitCell(I18n::Message::LimitAndType),
  m_graphController(graphController)
{
}

const char * CurveParameterController::title() {
  return I18n::translate(I18n::Message::SequenceOptions);
}

bool CurveParameterController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::OK || event == Ion::Events::EXE || (event == Ion::Events::Right && selectedRow() > 0)) {
    switch (selectedRow()) {
      case 0:
      {
        StackViewController * stack = (StackViewController *)parentResponder();
        stack->pop();
        stack->push(m_graphController->termSumController());
        return true;
      }
      case 1:
        return handleGotoSelection();
      case 2:
        showCobweb();
        return true;
      case 3:
        showLimit();
        return true;
      default:
        return false;
    }
  }
  return false;
}

void CurveParameterController::push(ViewController * controller) {
  static_cast<StackViewController *>(parentResponder())->push(controller);
}

void CurveParameterController::showCobweb() {
  App * app = App::app();
  ExpiringPointer<Shared::Sequence> sequence = app->functionStore()->modelForRecord(m_record);
  if (m_cobwebController.setSequence(m_record, sequence.operator->(), app->localContext())) {
    push(&m_cobwebController);
  } else {
    app->displayWarning(I18n::Message::CobwebOnlyRecurrent1, I18n::Message::CobwebOnlyRecurrent2);
  }
}

void CurveParameterController::showLimit() {
  App * app = App::app();
  ExpiringPointer<Shared::Sequence> sequence = app->functionStore()->modelForRecord(m_record);
  m_limitController.setSequence(sequence.operator->(), app->localContext());
  push(&m_limitController);
}

int CurveParameterController::numberOfRows() const {
  return k_totalNumberOfCells;
};

HighlightCell * CurveParameterController::reusableCell(int index) {
  assert(index >= 0);
  assert(index < k_totalNumberOfCells);
  HighlightCell * cells[] = {&m_sumCell, &m_goToCell, &m_cobwebCell, &m_limitCell};
  return cells[index];
}

int CurveParameterController::reusableCellCount() const {
  return k_totalNumberOfCells;
}

GoToParameterController * CurveParameterController::goToParameterController() {
  return &m_goToParameterController;
}

}
