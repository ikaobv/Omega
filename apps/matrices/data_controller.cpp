#include "data_controller.h"
#include "solution_text.h"
#include <algorithm>
#include <assert.h>

using namespace Shared;

namespace Matrices {

DataController::DataController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, MatrixStore * store, ButtonRowController * header) :
  EditableCellTableViewController(parentResponder),
  ButtonRowDelegate(header, nullptr),
  m_store(store),
  m_selectableTableView(this, this, this),
  m_titleCells{},
  m_editableCells{},
  m_operationController(nullptr, store),
  m_sizeController(nullptr, store),
  m_operationButton(this, OperationController::OperationName(store->operation()), Invocation([](void * context, void * sender) {
    DataController * controller = static_cast<DataController *>(context);
    controller->stackController()->push(&controller->m_operationController);
    return true;
  }, this), KDFont::SmallFont),
  m_sizeButton(this, I18n::Message::MatrixSize, Invocation([](void * context, void * sender) {
    DataController * controller = static_cast<DataController *>(context);
    controller->stackController()->push(&controller->m_sizeController);
    return true;
  }, this), KDFont::SmallFont),
  m_matrixButton(this, I18n::Message::MatrixEditB, Invocation([](void * context, void * sender) {
    DataController * controller = static_cast<DataController *>(context);
    controller->header()->setSelectedButton(-1);
    controller->editSecondMatrix(!controller->m_store->isEditingSecondMatrix());
    return true;
  }, this), KDFont::SmallFont),
  m_solveButton(this, I18n::Message::MatrixCompute, Invocation([](void * context, void * sender) {
    static_cast<TabViewController *>(static_cast<DataController *>(context)->tabController())->setActiveTab(1);
    return true;
  }, this), KDFont::SmallFont)
{
  m_selectableTableView.setBackgroundColor(Palette::BackgroundAppsSecondary);
  m_selectableTableView.setVerticalCellOverlap(0);
  m_selectableTableView.setMargins(k_margin, k_scrollBarMargin, k_scrollBarMargin, k_margin);
  for (StoreCell & cell : m_editableCells) {
    cell.setParentResponder(&m_selectableTableView);
    cell.editableTextCell()->textField()->setDelegates(inputEventHandlerDelegate, this);
  }
}

Button * DataController::buttonAtIndex(int index, ButtonRowController::Position position) const {
  assert(position == ButtonRowController::Position::Top && index >= 0 && index < numberOfButtons(position));
  const Button * buttons[] = {&m_operationButton, &m_sizeButton, &m_matrixButton, &m_solveButton};
  bool skipMatrixButton = !m_store->hasTwoMatrices() && index == 2;
  return const_cast<Button *>(buttons[index + skipMatrixButton]);
}

void DataController::reloadHeader() {
  m_matrixButton.setMessage(m_store->isEditingSecondMatrix() ? I18n::Message::MatrixEditA : I18n::Message::MatrixEditB);
  // This also lays out the other buttons
  header()->setMessageOfButtonAtIndex(OperationController::OperationName(m_store->operation()), 0);
}

void DataController::editSecondMatrix(bool second) {
  selectableTableView()->deselectTable();
  m_store->editSecondMatrix(second);
  reloadHeader();
  selectableTableView()->setContentOffset(KDPointZero, true);
  selectCellAtLocation(0, 1);
  // This also makes the cell the first responder
  selectableTableView()->reloadData();
}

void DataController::viewWillAppear() {
  // The operation may have changed
  reloadHeader();
  // Come back to the button that displayed the previous view
  int button = header()->selectedButton();
  EditableCellTableViewController::viewWillAppear();
  if (button >= 0) {
    selectableTableView()->deselectTable();
  }
}

void DataController::didBecomeFirstResponder() {
  EditableCellTableViewController::didBecomeFirstResponder();
  int button = -1;
  if (selectedRow() == -1) {
    button = std::max(0, header()->selectedButton());
    header()->setSelectedButton(-1); // For the button to become first responder
  }
  header()->setSelectedButton(button);
}

void DataController::willExitResponderChain(Responder * nextFirstResponder) {
  EditableCellTableViewController::willExitResponderChain(nextFirstResponder);
  if (nextFirstResponder == tabController()) {
    header()->setSelectedButton(-1);
  }
}

bool DataController::handleEvent(Ion::Events::Event event) {
  if (selectedRow() == -1) {
    // The header is selected
    if (event == Ion::Events::Down) {
      header()->setSelectedButton(-1);
      selectCellAtLocation(0, 1);
      Container::activeApp()->setFirstResponder(selectableTableView());
      return true;
    }
    if (event == Ion::Events::Up) {
      header()->setSelectedButton(-1);
      Container::activeApp()->setFirstResponder(tabController());
      return true;
    }
    return header()->handleEvent(event);
  }
  if (event == Ion::Events::Up) {
    selectableTableView()->deselectTable();
    header()->setSelectedButton(0);
    return true;
  }
  if (event == Ion::Events::Backspace && selectedRow() > 0) {
    m_store->setValue(selectedRow() - 1, selectedColumn(), Value(0));
    selectableTableView()->reloadCellAtLocation(selectedColumn(), selectedRow());
    return true;
  }
  return false;
}

bool DataController::textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) {
  Value value = Value::Parse(text, textFieldDelegateApp()->localContext());
  if (value.isUndefined()) {
    Container::activeApp()->displayWarning(I18n::Message::UndefinedValue);
    return false;
  }
  int column = selectedColumn();
  int row = selectedRow();
  m_store->setValue(row - 1, column, value);
  selectableTableView()->reloadCellAtLocation(column, row);
  if (event == Ion::Events::EXE || event == Ion::Events::OK) {
    // Go along the row, then to the next one
    if (column + 1 < numberOfColumns()) {
      selectableTableView()->selectCellAtLocation(column + 1, row);
    } else if (row + 1 < numberOfRows()) {
      selectableTableView()->selectCellAtLocation(0, row + 1);
    } else if (m_store->hasTwoMatrices() && !m_store->isEditingSecondMatrix()) {
      editSecondMatrix(true);
    } else {
      // Everything is entered: another press computes the result
      selectableTableView()->deselectTable();
      header()->setSelectedButton(numberOfButtons(ButtonRowController::Position::Top) - 1);
    }
  } else {
    selectableTableView()->handleEvent(event);
  }
  return true;
}

KDCoordinate DataController::columnWidth(int i) {
  int width = (Ion::Display::Width - k_margin - k_scrollBarMargin) / numberOfColumns();
  return std::max<int>(k_minimalColumnWidth, std::min<int>(k_maximalColumnWidth, width));
}

HighlightCell * DataController::reusableCell(int index, int type) {
  assert(index >= 0 && index < reusableCellCount(type));
  if (type == k_titleCellType) {
    return m_titleCells + index;
  }
  return m_editableCells + index;
}

void DataController::willDisplayCellAtLocation(HighlightCell * cell, int i, int j) {
  bool isConstant = m_store->isSystem() && i == m_store->numberOfColumns();
  if (typeAtLocation(i, j) == k_titleCellType) {
    StoreTitleCell * titleCell = static_cast<StoreTitleCell *>(cell);
    titleCell->setEven(true);
    titleCell->setSeparatorLeft(isConstant);
    titleCell->setColor(isConstant || m_store->isEditingSecondMatrix() ? Palette::DataColor[1] : Palette::DataColor[0]);
    char name[4] = {'b', 0};
    if (m_store->isSystem() && !isConstant) {
      SolutionText::SetUnknownName(i, name, sizeof(name));
    } else if (!isConstant) {
      name[0] = !m_store->hasTwoMatrices() ? 'C' : m_store->isEditingSecondMatrix() ? 'B' : 'A';
      name[1] = '1' + i;
      name[2] = 0;
    }
    titleCell->setText(name);
    return;
  }
  StoreCell * storeCell = static_cast<StoreCell *>(cell);
  storeCell->setEven(j % 2 == 0);
  storeCell->setSeparatorLeft(isConstant);
  char buffer[Value::k_textSize];
  m_store->value(j - 1, i).serialize(buffer, Value::k_textSize, Poincare::Preferences::LargeNumberOfSignificantDigits);
  storeCell->editableTextCell()->textField()->setText(buffer);
}

}
