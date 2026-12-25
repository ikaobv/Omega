#include "operation_controller.h"

namespace Matrices {

OperationController::OperationController(Responder * parentResponder, MatrixStore * store) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this),
  m_store(store)
{
}

I18n::Message OperationController::OperationName(MatrixStore::Operation operation) {
  constexpr I18n::Message names[] = {
    I18n::Message::MatrixSystem,
    I18n::Message::MatrixReducedForm,
    I18n::Message::MatrixDeterminant,
    I18n::Message::MatrixInverse,
    I18n::Message::MatrixSum,
    I18n::Message::MatrixProduct
  };
  static_assert(sizeof(names) / sizeof(names[0]) == MatrixStore::k_numberOfOperations, "An operation has no name");
  return names[static_cast<int>(operation)];
}

void OperationController::didBecomeFirstResponder() {
  selectCellAtLocation(0, static_cast<int>(m_store->operation()));
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool OperationController::handleEvent(Ion::Events::Event event) {
  bool choose = event == Ion::Events::OK || event == Ion::Events::EXE;
  if (choose) {
    m_store->setOperation(static_cast<MatrixStore::Operation>(selectedRow()));
  }
  if (choose || event == Ion::Events::Left) {
    static_cast<StackViewController *>(parentResponder())->pop();
    return true;
  }
  return false;
}

void OperationController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  constexpr I18n::Message descriptions[] = {
    I18n::Message::MatrixSystemDescription,
    I18n::Message::MatrixReducedFormDescription,
    I18n::Message::MatrixDeterminantDescription,
    I18n::Message::MatrixInverseDescription,
    I18n::Message::MatrixSumDescription,
    I18n::Message::MatrixProductDescription
  };
  static_assert(sizeof(descriptions) / sizeof(descriptions[0]) == MatrixStore::k_numberOfOperations, "An operation has no description");
  MessageTableCellWithMessage * myCell = static_cast<MessageTableCellWithMessage *>(cell);
  myCell->setMessage(OperationName(static_cast<MatrixStore::Operation>(index)));
  myCell->setAccessoryMessage(descriptions[index]);
}

}
