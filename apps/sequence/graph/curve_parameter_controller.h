#ifndef SEQUENCE_CURVE_PARAMETER_CONTROLLER_H
#define SEQUENCE_CURVE_PARAMETER_CONTROLLER_H

#include "../../shared/function_curve_parameter_controller.h"
#include "cobweb_controller.h"
#include "go_to_parameter_controller.h"
#include "limit_controller.h"

namespace Sequence {

class GraphController;

class CurveParameterController : public Shared::FunctionCurveParameterController {
public:
  CurveParameterController(InputEventHandlerDelegate * inputEventHandlerDelegate, GraphController * graphController, Shared::InteractiveCurveViewRange * graphRange, Shared::CurveViewCursor * cursor);
  const char * title() override;
  bool handleEvent(Ion::Events::Event event) override;
  int numberOfRows() const override;
  HighlightCell * reusableCell(int index) override;
  int reusableCellCount() const override;
private:
  constexpr static int k_totalNumberOfCells = 4;
  void push(ViewController * controller);
  void showCobweb();
  void showLimit();
  GoToParameterController * goToParameterController() override;
  CobwebController m_cobwebController;
  GoToParameterController m_goToParameterController;
  LimitController m_limitController;
  MessageTableCell m_sumCell;
  MessageTableCellWithChevron m_cobwebCell;
  MessageTableCellWithChevron m_limitCell;
  GraphController * m_graphController;
};

}

#endif
