#include "equation_library_controller.h"
#include "../app.h"
#include <escher/clipboard.h>
#include <algorithm>
#include <assert.h>

using namespace Poincare;

namespace Graph {

constexpr KDCoordinate EquationLibraryController::k_minRowHeight;

EquationLibraryController::EquationCell::EquationCell() :
  MessageTableCell(I18n::Message::Default, KDFont::SmallFont, Layout::Vertical),
  m_expressionView(0.0f, 0.5f, Palette::SecondaryText)
{
}

void EquationLibraryController::EquationCell::setHighlighted(bool highlight) {
  MessageTableCell::setHighlighted(highlight);
  m_expressionView.setBackgroundColor(highlight ? Palette::ListCellBackgroundSelected : Palette::ListCellBackground);
}

void EquationLibraryController::EquationCell::setLayout(Poincare::Layout layout) {
  m_expressionView.setLayout(layout);
  reloadCell();
  layoutSubviews();
}

KDCoordinate EquationLibraryController::EquationCell::Height(Poincare::Layout layout) {
  KDCoordinate layoutHeight = layout.isUninitialized() ? 0 : layout.layoutSize().height();
  return 2 * k_separatorThickness + 3 * k_verticalMargin + KDFont::SmallFont->glyphSize().height() + layoutHeight;
}

EquationLibraryController::EquationLibraryController() :
  NestedMenuController(nullptr, I18n::Message::EquationLibrary),
  m_rowHeights{},
  m_hasCopiedText(false)
{
}

void EquationLibraryController::viewWillAppear() {
  m_hasCopiedText = Clipboard::sharedClipboard()->storedText()[0] != 0;
  for (int j = 0; j < numberOfRows(); j++) {
    m_rowHeights[j] = std::max(k_minRowHeight, EquationCell::Height(layoutAtRow(j)));
  }
  NestedMenuController::viewWillAppear();
}

void EquationLibraryController::viewDidDisappear() {
  NestedMenuController::viewDidDisappear();
  // Free the pool
  for (EquationCell & cell : m_cells) {
    cell.setLayout(Layout());
  }
}

void EquationLibraryController::willDisplayCellForIndex(HighlightCell * cell, int index) {
  EquationCell * myCell = static_cast<EquationCell *>(cell);
  myCell->setMessage(isCopiedText(index) ? I18n::Message::PasteCopiedText : equationAtRow(index)->name);
  myCell->setLayout(layoutAtRow(index));
}

HighlightCell * EquationLibraryController::leafCellAtIndex(int index) {
  assert(index >= 0 && index < k_maxNumberOfDisplayedRows);
  return m_cells + index;
}

Layout EquationLibraryController::layoutAtRow(int row) const {
  const char * text = isCopiedText(row) ? Clipboard::sharedClipboard()->storedText() : equationAtRow(row)->text;
  Expression e = Expression::Parse(text, nullptr);
  // What has been copied might not be an expression
  return e.isUninitialized() ? Layout() : e.createLayout(Preferences::PrintFloatMode::Decimal, PrintFloat::k_numberOfStoredSignificantDigits);
}

bool EquationLibraryController::selectLeaf(int selectedRow) {
  m_selectableTableView.deselectTable();
  if (isCopiedText(selectedRow)) {
    sender()->handleEventWithText(Clipboard::sharedClipboard()->storedText(), false, true);
  } else {
    // An equation makes no sense inside another expression
    App::app()->inputViewController()->setTextBody(equationAtRow(selectedRow)->text);
  }
  Container::activeApp()->dismissModalViewController();
  return true;
}

}
