#include "text_table_controller.h"
#include "poincare_helpers.h"
#include <algorithm>

using namespace Poincare;

namespace Shared {

constexpr int TextTableController::k_textSize;
constexpr KDCoordinate TextTableController::k_margin;
constexpr KDCoordinate TextTableController::k_rightMargin;

/* Content view */

TextTableController::ContentView::ContentView(SelectableTableView * tableView) :
  m_tableView(tableView),
  m_notes{I18n::Message::Default, I18n::Message::Default},
  m_noteViews{}
{
  for (MessageTextView & note : m_noteViews) {
    note.setFont(KDFont::SmallFont);
    note.setAlignment(0.5f, 0.5f);
    note.setTextColor(Palette::SecondaryText);
    note.setBackgroundColor(Palette::BackgroundAppsSecondary);
  }
}

void TextTableController::ContentView::setNotes(I18n::Message first, I18n::Message second) {
  m_notes[0] = first;
  m_notes[1] = second;
  for (int i = 0; i < k_numberOfNotes; i++) {
    m_noteViews[i].setMessage(m_notes[i]);
  }
  layoutSubviews();
  markRectAsDirty(bounds());
}

void TextTableController::ContentView::layoutSubviews(bool force) {
  int numberOfLines = numberOfNotes();
  KDCoordinate notesHeight = numberOfLines == 0 ? 0 : numberOfLines * k_noteHeight + 4;
  KDCoordinate tableHeight = std::max(0, bounds().height() - notesHeight);
  m_tableView->setFrame(KDRect(0, 0, bounds().width(), tableHeight), force);
  for (int i = 0; i < numberOfLines; i++) {
    m_noteViews[i].setFrame(KDRect(0, tableHeight + i * k_noteHeight, bounds().width(), k_noteHeight), force);
  }
}

void TextTableController::ContentView::drawRect(KDContext * ctx, KDRect rect) const {
  ctx->fillRect(rect, Palette::BackgroundAppsSecondary);
}

/* Controller */

TextTableController::TextTableController(Responder * parentResponder) :
  ViewController(parentResponder),
  m_cells{},
  m_selectableTableView(this, this, this),
  m_contentView(&m_selectableTableView)
{
  m_selectableTableView.setBackgroundColor(Palette::BackgroundAppsSecondary);
  m_selectableTableView.setVerticalCellOverlap(0);
  m_selectableTableView.setMargins(k_margin, k_rightMargin, k_margin, k_margin);
}

void TextTableController::PrintValue(double value, char * buffer, int precision) {
  PoincareHelpers::ConvertFloatToText<double>(value, buffer, k_textSize, precision);
}

void TextTableController::viewWillAppear() {
  ViewController::viewWillAppear();
  m_selectableTableView.setContentOffset(KDPointZero, true);
  selectCellAtLocation(0, hasTitles());
  m_selectableTableView.reloadData(false);
}

void TextTableController::didBecomeFirstResponder() {
  Container::activeApp()->setFirstResponder(&m_selectableTableView);
}

bool TextTableController::handleEvent(Ion::Events::Event event) {
  return (event == Ion::Events::OK || event == Ion::Events::EXE) && chooseRow(selectedRow());
}

KDCoordinate TextTableController::columnWidth(int i) {
  return (Ion::Display::Width - k_margin - k_rightMargin) / numberOfColumns();
}

void TextTableController::willDisplayCellAtLocation(HighlightCell * cell, int i, int j) {
  EvenOddBufferTextCell * myCell = static_cast<EvenOddBufferTextCell *>(cell);
  char buffer[k_textSize] = "";
  cellText(i, j, buffer);
  bool isTitle = hasTitles() && j == 0;
  myCell->setAlignment(i == 0 ? 0.0f : 1.0f, 0.5f);
  myCell->setTextColor(isTitle || i == 0 ? Palette::PrimaryText : Palette::SecondaryText);
  myCell->setEven(j % 2 == 0);
  myCell->setText(buffer);
}

}
