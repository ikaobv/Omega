#ifndef MATRICES_OPERATION_CONTROLLER_H
#define MATRICES_OPERATION_CONTROLLER_H

#include "matrix_store.h"
#include <apps/i18n.h>
#include <escher.h>

namespace Matrices {

// Lets the user choose what to compute

class OperationController : public ViewController, public SimpleListViewDataSource, public SelectableTableViewDataSource {
public:
  OperationController(Responder * parentResponder, MatrixStore * store);
  static I18n::Message OperationName(MatrixStore::Operation operation);
  // ViewController
  const char * title() override { return I18n::translate(I18n::Message::MatrixOperation); }
  View * view() override { return &m_selectableTableView; }
  TELEMETRY_ID("MatricesOperation");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  // SimpleListViewDataSource
  int numberOfRows() const override { return MatrixStore::k_numberOfOperations; }
  KDCoordinate cellHeight() override { return Metric::ParameterCellHeight; }
  HighlightCell * reusableCell(int index) override { return m_cells + index; }
  int reusableCellCount() const override { return MatrixStore::k_numberOfOperations; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
private:
  SelectableTableView m_selectableTableView;
  MessageTableCellWithMessage m_cells[MatrixStore::k_numberOfOperations];
  MatrixStore * m_store;
};

}

#endif
