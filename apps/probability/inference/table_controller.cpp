#include "table_controller.h"
#include <apps/shared/poincare_helpers.h>
#include <algorithm>
#include <cmath>

using namespace Poincare;
using namespace Shared;

namespace Probability {

constexpr KDCoordinate InferenceTableController::k_maxColumnWidth;

void InferenceTableController::ContentView::layoutSubviews(bool force) {
  m_controller->m_selectableTableView.setFrame(KDRect(0, k_rowHeight, bounds().width(), bounds().height() - k_rowHeight), force);
}

void InferenceTableController::ContentView::drawRect(KDContext * ctx, KDRect rect) const {
  ctx->fillRect(KDRect(0, 0, bounds().width(), k_rowHeight), Palette::BackgroundAppsSecondary);
  const KDFont * font = KDFont::SmallFont;
  KDCoordinate width = m_controller->columnWidth(0);
  for (int i = 0; i < m_controller->numberOfColumns(); i++) {
    char number[] = {static_cast<char>('1' + i), 0};
    const char * title = m_controller->m_inference->test() == Inference::Test::GoodnessOfFit ? I18n::translate(i == 0 ? I18n::Message::InferenceObserved : I18n::Message::InferenceExpected) : number;
    KDCoordinate x = k_margin + (i + 1) * width - Metric::CellMargin - font->stringSize(title).width();
    ctx->drawString(title, KDPoint(x, 4), font, Palette::PrimaryText, Palette::BackgroundAppsSecondary);
  }
}

InferenceTableController::InferenceTableController(InputEventHandlerDelegate * inputEventHandlerDelegate, Inference * inference) :
  ViewController(nullptr),
  m_inference(inference),
  m_cells{},
  m_selectableTableView(this, this, this),
  m_contentView(this)
{
  m_selectableTableView.setBackgroundColor(Palette::BackgroundAppsSecondary);
  m_selectableTableView.setVerticalCellOverlap(0);
  m_selectableTableView.setMargins(0, k_margin, 0, k_margin);
  m_selectableTableView.setDecoratorType(ScrollView::Decorator::Type::None);
  for (EvenOddEditableTextCell & cell : m_cells) {
    cell.setParentResponder(&m_selectableTableView);
    cell.editableTextCell()->textField()->setDelegates(inputEventHandlerDelegate, this);
  }
}

KDCoordinate InferenceTableController::columnWidth(int i) {
  return std::min<int>(k_maxColumnWidth, (Ion::Display::Width - 2 * k_margin) / numberOfColumns());
}

void InferenceTableController::viewWillAppear() {
  ViewController::viewWillAppear();
  selectCellAtLocation(0, 0);
  m_selectableTableView.reloadData(false);
}

void InferenceTableController::didBecomeFirstResponder() {
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool InferenceTableController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Backspace) {
    m_inference->clearTableValue(selectedRow(), selectedColumn());
    m_selectableTableView.reloadCellAtLocation(selectedColumn(), selectedRow());
    return true;
  }
  return false;
}

void InferenceTableController::willDisplayCellAtLocation(HighlightCell * cell, int i, int j) {
  EvenOddEditableTextCell * myCell = static_cast<EvenOddEditableTextCell *>(cell);
  myCell->setEven(j % 2 == 0);
  constexpr int precision = Preferences::LargeNumberOfSignificantDigits;
  constexpr int bufferSize = PrintFloat::charSizeForFloatsWithPrecision(precision);
  char buffer[bufferSize] = "";
  double value = m_inference->tableValue(j, i);
  if (!std::isnan(value)) {
    PoincareHelpers::ConvertFloatToTextWithDisplayMode<double>(value, buffer, bufferSize, precision, Preferences::PrintFloatMode::Decimal);
  }
  myCell->editableTextCell()->textField()->setText(buffer);
}

bool InferenceTableController::textFieldShouldFinishEditing(TextField * textField, Ion::Events::Event event) {
  return TextFieldDelegate::textFieldShouldFinishEditing(textField, event)
    || (event == Ion::Events::Down && selectedRow() < numberOfRows() - 1)
    || (event == Ion::Events::Up && selectedRow() > 0)
    || (event == Ion::Events::Right && textField->cursorLocation() == textField->draftTextBuffer() + textField->draftTextLength() && selectedColumn() < numberOfColumns() - 1)
    || (event == Ion::Events::Left && textField->cursorLocation() == textField->draftTextBuffer() && selectedColumn() > 0);
}

bool InferenceTableController::textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) {
  double value;
  if (textFieldDelegateApp()->hasUndefinedValue(text, value)) {
    return false;
  }
  int row = selectedRow();
  int column = selectedColumn();
  if (!m_inference->setTableValue(row, column, value)) {
    Container::activeApp()->displayWarning(I18n::Message::ForbiddenValue);
    return false;
  }
  m_selectableTableView.reloadCellAtLocation(column, row);
  if (event == Ion::Events::EXE || event == Ion::Events::OK) {
    m_selectableTableView.selectCellAtLocation(column, std::min(row + 1, numberOfRows() - 1));
  } else {
    m_selectableTableView.handleEvent(event);
  }
  return true;
}

}
