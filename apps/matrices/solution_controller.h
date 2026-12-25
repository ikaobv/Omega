#ifndef MATRICES_SOLUTION_CONTROLLER_H
#define MATRICES_SOLUTION_CONTROLLER_H

#include "solution_cell.h"
#include <escher.h>

namespace Matrices {

// The tab of the result and the tab of the steps

class SolutionController : public ViewController, public ListViewDataSource, public SelectableTableViewDataSource {
public:
  enum class Content : uint8_t {
    Result,
    Steps
  };
  SolutionController(Responder * parentResponder, Content content, const MatrixStore * store, Solution * solution);
  // ViewController
  const char * title() override { return I18n::translate(m_content == Content::Result ? I18n::Message::MatrixResultTab : I18n::Message::MatrixStepsTab); }
  View * view() override { return &m_selectableTableView; }
  void viewWillAppear() override;
  TELEMETRY_ID("MatricesSolution");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  void willExitResponderChain(Responder * nextFirstResponder) override;
  // ListViewDataSource
  int numberOfRows() const override { return m_numberOfRows; }
  KDCoordinate rowHeight(int j) override { return m_rowHeights[j]; }
  HighlightCell * reusableCell(int index, int type) override { return m_cells + index; }
  int reusableCellCount(int type) override { return k_maxNumberOfCells; }
  int typeAtLocation(int i, int j) override { return 0; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
private:
  static constexpr int k_maxNumberOfRows = MatrixStore::k_maxDimension * (MatrixStore::k_maxDimension + 1) + 2;
  static constexpr KDCoordinate k_minimalRowHeight = 24;
  static constexpr int k_maxNumberOfCells = (Ion::Display::Height - Metric::TitleBarHeight - Metric::TabHeight) / k_minimalRowHeight + 2;
  static constexpr KDCoordinate k_scrollStep = 40;
  void setItem(int index, SolutionItem * item) const;
  SelectableTableView m_selectableTableView;
  SolutionCell m_cells[k_maxNumberOfCells];
  const MatrixStore * m_store;
  Solution * m_solution;
  KDCoordinate m_rowHeights[k_maxNumberOfRows];
  int m_numberOfRows;
  int m_contentWidth;
  int m_offset;
  Content m_content;
};

}

#endif
