#ifndef GRAPH_LIST_EQUATION_LIBRARY_CONTROLLER_H
#define GRAPH_LIST_EQUATION_LIBRARY_CONTROLLER_H

#include "equation_library.h"
#include <escher.h>

namespace Graph {

/* The menu displayed by the paste key when a function is being edited. It gives
 * the choice between what has been copied, if any, and the usual equations. */

class EquationLibraryController : public NestedMenuController {
public:
  EquationLibraryController();

  // ViewController
  void viewWillAppear() override;
  void viewDidDisappear() override;
  TELEMETRY_ID("EquationLibrary");

  // ListViewDataSource
  int numberOfRows() const override { return m_hasCopiedText + EquationLibrary::k_numberOfEquations; }
  KDCoordinate rowHeight(int j) override { return m_rowHeights[j]; }
  int reusableCellCount(int type) override { return type == LeafCellType ? k_maxNumberOfDisplayedRows : 0; }
  int typeAtLocation(int i, int j) override { return LeafCellType; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
private:
  // The name of the equation above its layout
  class EquationCell : public MessageTableCell {
  public:
    EquationCell();
    View * accessoryView() const override { return const_cast<ExpressionView *>(&m_expressionView); }
    void setHighlighted(bool highlight) override;
    void setLayout(Poincare::Layout layout);
    static KDCoordinate Height(Poincare::Layout layout);
  private:
    ExpressionView m_expressionView;
  };
  static constexpr int k_maxNumberOfRows = 1 + EquationLibrary::k_numberOfEquations;
  static constexpr KDCoordinate k_minRowHeight = 40;
  static constexpr int k_maxNumberOfDisplayedRows = Ion::Display::Height / k_minRowHeight + 1;

  bool selectLeaf(int selectedRow) override;
  HighlightCell * leafCellAtIndex(int index) override;
  HighlightCell * nodeCellAtIndex(int index) override { return nullptr; }
  bool isCopiedText(int row) const { return m_hasCopiedText && row == 0; }
  const EquationLibrary::Equation * equationAtRow(int row) const { return EquationLibrary::EquationAtIndex(row - m_hasCopiedText); }
  Poincare::Layout layoutAtRow(int row) const;

  EquationCell m_cells[k_maxNumberOfDisplayedRows];
  // Computing a layout is too slow to be done each time a height is needed
  KDCoordinate m_rowHeights[k_maxNumberOfRows];
  bool m_hasCopiedText;
};

}

#endif
