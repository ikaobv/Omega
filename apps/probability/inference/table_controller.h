#ifndef PROBABILITY_INFERENCE_TABLE_CONTROLLER_H
#define PROBABILITY_INFERENCE_TABLE_CONTROLLER_H

#include "inference.h"
#include <apps/i18n.h>
#include <apps/shared/text_field_delegate.h>
#include <escher.h>

namespace Probability {

// The counts of the chi-squared tests
class InferenceTableController : public ViewController, public TableViewDataSource, public SelectableTableViewDataSource, public Shared::TextFieldDelegate {
public:
  InferenceTableController(InputEventHandlerDelegate * inputEventHandlerDelegate, Inference * inference);
  // ViewController
  View * view() override { return &m_contentView; }
  const char * title() override { return I18n::translate(I18n::Message::InferenceTable); }
  void viewWillAppear() override;
  TELEMETRY_ID("InferenceTable");
  // Responder
  void didBecomeFirstResponder() override;
  bool handleEvent(Ion::Events::Event event) override;
  // TextFieldDelegate
  bool textFieldShouldFinishEditing(TextField * textField, Ion::Events::Event event) override;
  bool textFieldDidFinishEditing(TextField * textField, const char * text, Ion::Events::Event event) override;
  // TableViewDataSource
  int numberOfRows() const override { return Inference::k_maxNumberOfRows; }
  int numberOfColumns() const override { return m_inference->numberOfTableColumns(); }
  KDCoordinate columnWidth(int i) override;
  KDCoordinate rowHeight(int j) override { return k_rowHeight; }
  HighlightCell * reusableCell(int index, int type) override { return m_cells + index; }
  int reusableCellCount(int type) override { return k_numberOfCells; }
  int typeAtLocation(int i, int j) override { return 0; }
  void willDisplayCellAtLocation(HighlightCell * cell, int i, int j) override;
private:
  static constexpr int k_numberOfCells = Inference::k_maxNumberOfRows * Inference::k_maxNumberOfColumns;
  static constexpr KDCoordinate k_rowHeight = 20;
  static constexpr KDCoordinate k_margin = 8;
  static constexpr KDCoordinate k_maxColumnWidth = 130;

  // The table, below the titles of its columns
  class ContentView : public View {
  public:
    ContentView(InferenceTableController * controller) : m_controller(controller) {}
    void drawRect(KDContext * ctx, KDRect rect) const override;
  private:
    int numberOfSubviews() const override { return 1; }
    View * subviewAtIndex(int index) override { return &m_controller->m_selectableTableView; }
    void layoutSubviews(bool force = false) override;
    InferenceTableController * m_controller;
  };

  Inference * m_inference;
  EvenOddEditableTextCell m_cells[k_numberOfCells];
  SelectableTableView m_selectableTableView;
  ContentView m_contentView;
};

}

#endif
