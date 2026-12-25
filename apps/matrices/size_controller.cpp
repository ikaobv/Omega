#include "size_controller.h"

namespace Matrices {

SizeController::SizeController(Responder * parentResponder, MatrixStore * store) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this),
  m_store(store)
{
}

void SizeController::viewWillAppear() {
  ViewController::viewWillAppear();
  selectCellAtLocation(0, 0);
  m_selectableTableView.reloadData(false);
}

void SizeController::didBecomeFirstResponder() {
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool SizeController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    if (selectedRow() == numberOfDimensions()) {
      m_store->clear();
    }
    static_cast<StackViewController *>(parentResponder())->pop();
    return true;
  }
  if (selectedRow() >= numberOfDimensions()) {
    return false;
  }
  int n = dimension(selectedRow());
  if (event == Ion::Events::Left || event == Ion::Events::Minus) {
    n--;
  } else if (event == Ion::Events::Right || event == Ion::Events::Plus) {
    n++;
  } else if (event.hasText() && event.text()[0] >= '0' && event.text()[0] <= '9') {
    n = event.text()[0] - '0';
  } else {
    return false;
  }
  if (setDimension(selectedRow(), n)) {
    m_selectableTableView.reloadCellAtLocation(0, selectedRow());
  }
  return true;
}

void SizeController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  MessageTableCellWithBuffer * myCell = static_cast<MessageTableCellWithBuffer *>(cell);
  if (index == numberOfDimensions()) {
    myCell->setMessage(I18n::Message::MatrixClear);
    myCell->setAccessoryText("");
    return;
  }
  I18n::Message message = I18n::Message::MatrixRowsAndColumns;
  if (m_store->isSystem()) {
    message = index == 0 ? I18n::Message::MatrixEquations : I18n::Message::MatrixUnknowns;
  } else if (isProduct()) {
    message = index == 0 ? I18n::Message::MatrixRowsOfA : index == 1 ? I18n::Message::MatrixColumnsOfAAndRowsOfB : I18n::Message::MatrixColumnsOfB;
  } else if (!m_store->isSquare()) {
    message = index == 0 ? I18n::Message::MatrixRows : I18n::Message::MatrixColumns;
  }
  myCell->setMessage(message);
  const char text[] = {static_cast<char>('0' + dimension(index)), 0};
  myCell->setAccessoryText(text);
}

}
