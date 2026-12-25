#include "space_column_controller.h"

namespace Regression {

SpaceColumnController::SpaceColumnController(Responder * parentResponder, SpaceStore * store) :
  ViewController(parentResponder),
  m_selectableTableView(this, this, this),
  m_clearCell(I18n::Message::ClearColumn),
  m_store(store),
  m_column(0)
{
}

void SpaceColumnController::didBecomeFirstResponder() {
  selectCellAtLocation(0, 0);
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool SpaceColumnController::handleEvent(Ion::Events::Event event) {
  if (event != Ion::Events::OK && event != Ion::Events::EXE) {
    return false;
  }
  // As in the Data tab, there are no points without abscissa
  if (m_column == 0) {
    m_store->deleteAllPoints();
  } else {
    m_store->resetColumn(m_column);
  }
  static_cast<StackViewController *>(parentResponder())->pop();
  return true;
}

}
