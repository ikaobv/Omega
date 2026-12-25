#include "space_data_controller.h"
#include <algorithm>
#include <assert.h>

using namespace Poincare;
using namespace Shared;

namespace Regression {

SpaceDataController::SpaceDataController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, SpaceStore * store, Graph::SurfaceCamera * camera, ButtonRowController * header) :
  EditableCellTableViewController(parentResponder),
  ButtonRowDelegate(header, nullptr),
  m_store(store),
  m_selectableTableView(this, this, this),
  m_titleCells{},
  m_editableCells{},
  m_graphController(nullptr, store, camera),
  m_modelController(nullptr, store),
  m_columnController(nullptr, store),
  m_graphButton(this, I18n::Message::SurfacesButton, Invocation([](void * context, void * sender) {
    SpaceDataController * controller = static_cast<SpaceDataController *>(context);
    if (controller->m_store->numberOfPoints() == 0) {
      Container::activeApp()->displayWarning(I18n::Message::NoDataToPlot);
    } else {
      controller->stackController()->push(&controller->m_graphController);
    }
    return true;
  }, this), KDFont::SmallFont),
  m_modelButton(this, I18n::Message::Regression, Invocation([](void * context, void * sender) {
    SpaceDataController * controller = static_cast<SpaceDataController *>(context);
    controller->stackController()->push(&controller->m_modelController);
    return true;
  }, this), KDFont::SmallFont)
{
  m_selectableTableView.setBackgroundColor(Palette::BackgroundAppsSecondary);
  m_selectableTableView.setVerticalCellOverlap(0);
  m_selectableTableView.setMargins(k_margin, k_scrollBarMargin, k_scrollBarMargin, k_margin);
  for (int i = 0; i < k_maxNumberOfEditableCells; i++) {
    m_editableCells[i].setParentResponder(&m_selectableTableView);
    m_editableCells[i].editableTextCell()->textField()->setDelegates(inputEventHandlerDelegate, this);
  }
}

Button * SpaceDataController::buttonAtIndex(int index, ButtonRowController::Position position) const {
  assert(position == ButtonRowController::Position::Top);
  return const_cast<Button *>(index == 0 ? &m_graphButton : &m_modelButton);
}

void SpaceDataController::viewWillAppear() {
  // Come back to the button that displayed the previous view
  int button = header()->selectedButton();
  EditableCellTableViewController::viewWillAppear();
  if (button >= 0) {
    selectableTableView()->deselectTable();
  }
}

void SpaceDataController::willExitResponderChain(Responder * nextFirstResponder) {
  EditableCellTableViewController::willExitResponderChain(nextFirstResponder);
  if (nextFirstResponder == tabController()) {
    header()->setSelectedButton(-1);
  }
}

bool SpaceDataController::handleEvent(Ion::Events::Event event) {
  if (selectedRow() == -1) {
    // The header is selected
    if (event == Ion::Events::Down) {
      header()->setSelectedButton(-1);
      selectCellAtLocation(0, 0);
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
  if ((event == Ion::Events::OK || event == Ion::Events::EXE) && selectedRow() == 0) {
    m_columnController.setColumn(selectedColumn());
    stackController()->push(&m_columnController);
    return true;
  }
  if (event == Ion::Events::Backspace && selectedRow() > 0 && selectedRow() <= m_store->numberOfPoints()) {
    m_store->deletePointAtIndex(selectedRow() - 1);
    selectableTableView()->reloadData();
    return true;
  }
  return false;
}

void SpaceDataController::didBecomeFirstResponder() {
  EditableCellTableViewController::didBecomeFirstResponder();
  int button = -1;
  if (selectedRow() == -1) {
    button = std::max(0, header()->selectedButton());
    header()->setSelectedButton(-1); // For the button to become first responder
  }
  header()->setSelectedButton(button);
}

HighlightCell * SpaceDataController::reusableCell(int index, int type) {
  assert(index >= 0 && index < reusableCellCount(type));
  if (type == k_titleCellType) {
    return m_titleCells + index;
  }
  return m_editableCells + index;
}

void SpaceDataController::willDisplayCellAtLocation(HighlightCell * cell, int i, int j) {
  if (typeAtLocation(i, j) == k_titleCellType) {
    StoreTitleCell * titleCell = static_cast<StoreTitleCell *>(cell);
    titleCell->setEven(true);
    titleCell->setColor(m_store->numberOfPoints() == 0 ? Palette::SecondaryText : Palette::DataColor[0]);
    const char name[] = {static_cast<char>('X' + i), 0};
    titleCell->setText(name);
    return;
  }
  willDisplayCellAtLocationWithDisplayMode(cell, i, j, Preferences::sharedPreferences()->displayMode());
}

bool SpaceDataController::setDataAtLocation(double floatBody, int columnIndex, int rowIndex) {
  m_store->set(floatBody, columnIndex, rowIndex - 1);
  return true;
}

}
