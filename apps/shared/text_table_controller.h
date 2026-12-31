#ifndef SHARED_TEXT_TABLE_CONTROLLER_H
#define SHARED_TEXT_TABLE_CONTROLLER_H

#include <apps/i18n.h>
#include <escher.h>
#include <poincare/preferences.h>
#include <poincare/print_float.h>

namespace Shared {

/* A table that can only be read, with an optional row of titles and up to two
 * lines of explanations below. */

class TextTableController : public ViewController, public TableViewDataSource, public SelectableTableViewDataSource {
public:
  TextTableController(Responder * parentResponder);
  View * view() override { return &m_contentView; }
  void viewWillAppear() override;
  void didBecomeFirstResponder() override;
  bool handleEvent(Ion::Events::Event event) override;

  // TableViewDataSource
  KDCoordinate columnWidth(int i) override;
  KDCoordinate rowHeight(int j) override { return k_rowHeight; }
  HighlightCell * reusableCell(int index, int type) override { return m_cells + index; }
  int reusableCellCount(int type) override { return k_numberOfCells; }
  int typeAtLocation(int i, int j) override { return 0; }
  void willDisplayCellAtLocation(HighlightCell * cell, int i, int j) override;
protected:
  static constexpr int k_textSize = 64;
  static constexpr int k_maxNumberOfColumns = 4;
  static constexpr KDCoordinate k_margin = 8;
  static constexpr KDCoordinate k_rightMargin = 14; // For the scroll bar
  static void PrintValue(double value, char * buffer, int precision = Poincare::Preferences::LargeNumberOfSignificantDigits);
  void setNotes(I18n::Message first, I18n::Message second = I18n::Message::Default) { m_contentView.setNotes(first, second); }
  SelectableTableView * selectableTableView() { return &m_selectableTableView; }
private:
  static constexpr KDCoordinate k_rowHeight = 20;
  // The rows on both sides can be partially visible
  static constexpr int k_numberOfCells = k_maxNumberOfColumns * ((Ion::Display::Height - Metric::TitleBarHeight) / k_rowHeight + 2);
  virtual void cellText(int i, int j, char * buffer) = 0; // The size is k_textSize
  virtual bool hasTitles() const { return true; }
  // What OK does. Return false if it does nothing.
  virtual bool chooseRow(int j) { return false; }

  class ContentView : public View {
  public:
    ContentView(SelectableTableView * tableView);
    void setNotes(I18n::Message first, I18n::Message second);
    void drawRect(KDContext * ctx, KDRect rect) const override;
  private:
    static constexpr int k_numberOfNotes = 2;
    static constexpr KDCoordinate k_noteHeight = 16;
    int numberOfNotes() const { return (m_notes[0] != I18n::Message::Default) + (m_notes[1] != I18n::Message::Default); }
    int numberOfSubviews() const override { return 1 + numberOfNotes(); }
    View * subviewAtIndex(int index) override { return index == 0 ? static_cast<View *>(m_tableView) : m_noteViews + index - 1; }
    void layoutSubviews(bool force = false) override;
    SelectableTableView * m_tableView;
    I18n::Message m_notes[k_numberOfNotes];
    MessageTextView m_noteViews[k_numberOfNotes];
  };

  EvenOddBufferTextCell m_cells[k_numberOfCells];
  SelectableTableView m_selectableTableView;
  ContentView m_contentView;
};

}

#endif
