#ifndef MATRICES_DATA_CONTROLLER_H
#define MATRICES_DATA_CONTROLLER_H

#include "operation_controller.h"
#include "size_controller.h"
#include <apps/shared/editable_cell_table_view_controller.h>
#include <apps/shared/store_cell.h>
#include <apps/shared/store_title_cell.h>

namespace Matrices {

/* The table where the user enters the coefficients. Its header has buttons to
 * choose the operation and the dimensions, and to display the result. */

class DataController : public Shared::EditableCellTableViewController, public ButtonRowDelegate {
public:
  DataController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, MatrixStore * store, ButtonRowController * header);
  // ViewController
  const char * title() override { return I18n::translate(I18n::Message::MatrixTab); }
  void viewWillAppear() override;
  TELEMETRY_ID("MatricesData");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  void willExitResponderChain(Responder * nextFirstResponder) override;
  // TextFieldDelegate
  bool textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) override;
  // ButtonRowDelegate
  int numberOfButtons(ButtonRowController::Position position) const override { return position == ButtonRowController::Position::Top ? 3 + m_store->hasTwoMatrices() : 0; }
  Button * buttonAtIndex(int index, ButtonRowController::Position position) const override;
  // TableViewDataSource
  int numberOfRows() const override { return 1 + m_store->numberOfEditableRows(); }
  int numberOfColumns() const override { return m_store->numberOfEditableColumns(); }
  KDCoordinate columnWidth(int i) override;
  HighlightCell * reusableCell(int index, int type) override;
  int reusableCellCount(int type) override { return type == k_titleCellType ? k_maxNumberOfColumns : k_maxNumberOfEditableCells; }
  int typeAtLocation(int i, int j) override { return j == 0 ? k_titleCellType : k_editableCellType; }
  void willDisplayCellAtLocation(HighlightCell * cell, int i, int j) override;
private:
  static constexpr int k_titleCellType = 0;
  static constexpr int k_editableCellType = 1;
  // All the cells exist, whatever the size of the screen is
  static constexpr int k_maxNumberOfColumns = MatrixStore::k_maxDimension + 1;
  static constexpr int k_maxNumberOfEditableCells = MatrixStore::k_maxDimension * k_maxNumberOfColumns;
  static constexpr KDCoordinate k_minimalColumnWidth = 54;
  static constexpr KDCoordinate k_maximalColumnWidth = 100;

  StackViewController * stackController() const { return static_cast<StackViewController *>(parentResponder()->parentResponder()); }
  Responder * tabController() const override { return stackController()->parentResponder(); }
  SelectableTableView * selectableTableView() override { return &m_selectableTableView; }
  void reloadHeader();
  void editSecondMatrix(bool second);
  // EditableCellTableViewController
  bool cellAtLocationIsEditable(int columnIndex, int rowIndex) override { return rowIndex > 0; }
  bool setDataAtLocation(double floatBody, int columnIndex, int rowIndex) override { assert(false); return false; }
  double dataAtLocation(int columnIndex, int rowIndex) override { return m_store->value(rowIndex - 1, columnIndex).approximation(); }
  int numberOfElementsInColumn(int columnIndex) const override { return m_store->numberOfEditableRows(); }
  int maxNumberOfElements() const override { return m_store->numberOfEditableRows(); }

  MatrixStore * m_store;
  SelectableTableView m_selectableTableView;
  Shared::StoreTitleCell m_titleCells[k_maxNumberOfColumns];
  Shared::StoreCell m_editableCells[k_maxNumberOfEditableCells];
  OperationController m_operationController;
  SizeController m_sizeController;
  Button m_operationButton;
  Button m_sizeButton;
  Button m_matrixButton; // Go from A to B, or from B to A
  Button m_solveButton;
};

}

#endif
