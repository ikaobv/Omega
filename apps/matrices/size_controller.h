#ifndef MATRICES_SIZE_CONTROLLER_H
#define MATRICES_SIZE_CONTROLLER_H

#include "matrix_store.h"
#include <apps/i18n.h>
#include <escher.h>

namespace Matrices {

/* Lets the user choose the dimensions, with the left and right keys or by
 * typing a digit, and clear the matrix. */

class SizeController : public ViewController, public SimpleListViewDataSource, public SelectableTableViewDataSource {
public:
  SizeController(Responder * parentResponder, MatrixStore * store);
  // ViewController
  const char * title() override { return I18n::translate(I18n::Message::MatrixSizeInstructions); }
  View * view() override { return &m_selectableTableView; }
  void viewWillAppear() override;
  TELEMETRY_ID("MatricesSize");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  // SimpleListViewDataSource
  int numberOfRows() const override { return numberOfDimensions() + 1; }
  KDCoordinate cellHeight() override { return Metric::ParameterCellHeight; }
  HighlightCell * reusableCell(int index) override { return m_cells + index; }
  int reusableCellCount() const override { return k_maxNumberOfCells; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
private:
  static constexpr int k_maxNumberOfCells = 4;
  bool isProduct() const { return m_store->operation() == MatrixStore::Operation::Product; }
  // A square matrix only has one, and the matrices of a product share one
  int numberOfDimensions() const { return m_store->isSquare() ? 1 : isProduct() ? 3 : 2; }
  int dimension(int index) const { return index == 0 ? m_store->numberOfRows() : index == 1 ? m_store->numberOfColumns() : m_store->secondNumberOfColumns(); }
  bool setDimension(int index, int n) { return index == 0 ? m_store->setNumberOfRows(n) : index == 1 ? m_store->setNumberOfColumns(n) : m_store->setSecondNumberOfColumns(n); }
  SelectableTableView m_selectableTableView;
  MessageTableCellWithBuffer m_cells[k_maxNumberOfCells];
  MatrixStore * m_store;
};

}

#endif
