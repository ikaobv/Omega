#ifndef GRAPH_LIST_CONTROLLER_H
#define GRAPH_LIST_CONTROLLER_H

#include <escher.h>
#include "list_parameter_controller.h"
#include "text_field_function_title_cell.h"
#include "../continuous_function_store.h"
#include "../surface/surface_function.h"
#include <apps/shared/function_expression_cell.h>
#include <apps/shared/function_list_controller.h>
#include <apps/shared/text_field_delegate.h>

namespace Graph {

class ListController : public Shared::FunctionListController, public Shared::TextFieldDelegate {
public:
  ListController(Responder * parentResponder, ButtonRowController * header, ButtonRowController * footer, InputEventHandlerDelegate * inputEventHandlerDelegate);
  const char * title() override;
  void renameSelectedFunction();
#if GRAPH_SURFACES
  // ButtonRowDelegate
  int numberOfButtons(ButtonRowController::Position position) const override;
  Button * buttonAtIndex(int index, ButtonRowController::Position position) const override;
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didEnterResponderChain(Responder * previousFirstResponder) override;
  // ExpressionModelListController
  bool editSelectedRecordWithText(const char * text) override;
  /* If a curve of the toolbox has been inserted in the function being edited,
   * the type of the function will have to be set at the end of the edition. */
  void setPlotTypeToSet(Shared::ContinuousFunction::PlotType plotType) {
    m_plotTypeToSet = plotType;
    m_hasPlotTypeToSet = true;
  }
  void resetPlotTypeToSet() { m_hasPlotTypeToSet = false; }
  bool hasPlotTypeToSet(Shared::ContinuousFunction::PlotType * plotType) const {
    *plotType = m_plotTypeToSet;
    return m_hasPlotTypeToSet;
  }
#endif
  // TextFieldDelegate
  bool textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) override;
  bool textFieldDidAbortEditing(TextField * textField) override;
  bool textFieldShouldFinishEditing(TextField * textField, Ion::Events::Event event) override;
  bool textFieldDidReceiveEvent(TextField * textField, Ion::Events::Event event) override;
private:
  constexpr static int k_maxNumberOfDisplayableRows = 5;
  Shared::ListParameterController * parameterController() override;
  int maxNumberOfDisplayableRows() override;
  Shared::FunctionTitleCell * titleCells(int index) override;
  HighlightCell * expressionCells(int index) override;
  void willDisplayTitleCellAtIndex(HighlightCell * cell, int j) override;
  void willDisplayExpressionCellAtIndex(HighlightCell * cell, int j) override;
  void setFunctionNameInTextField(Shared::ExpiringPointer<Shared::ContinuousFunction> function, TextField * textField);
  ContinuousFunctionStore * modelStore() override;
  TextFieldFunctionTitleCell m_functionTitleCells[k_maxNumberOfDisplayableRows];
  Shared::FunctionExpressionCell m_expressionCells[k_maxNumberOfDisplayableRows];
  ListParameterController m_parameterController;
#if GRAPH_SURFACES
  /* Open the 3D tab. If there is no surface to display yet, add one with an
   * example of expression. */
  void openSurfaces();
  Button m_surfacesButton;
  Shared::ContinuousFunction::PlotType m_plotTypeToSet;
  bool m_hasPlotTypeToSet;
#endif
};

}

#endif
