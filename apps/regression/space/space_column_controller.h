#ifndef REGRESSION_SPACE_COLUMN_CONTROLLER_H
#define REGRESSION_SPACE_COLUMN_CONTROLLER_H

#include "space_store.h"
#include <apps/i18n.h>
#include <escher.h>

namespace Regression {

// The options of a column of data

class SpaceColumnController : public ViewController, public SimpleListViewDataSource, public SelectableTableViewDataSource {
public:
  SpaceColumnController(Responder * parentResponder, SpaceStore * store);
  void setColumn(int column) { m_column = column; }
  // ViewController
  const char * title() override { return I18n::translate(I18n::Message::ColumnOptions); }
  View * view() override { return &m_selectableTableView; }
  TELEMETRY_ID("SpaceColumn");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  // SimpleListViewDataSource
  int numberOfRows() const override { return 1; }
  KDCoordinate cellHeight() override { return Metric::ParameterCellHeight; }
  HighlightCell * reusableCell(int index) override { return &m_clearCell; }
  int reusableCellCount() const override { return 1; }
private:
  SelectableTableView m_selectableTableView;
  MessageTableCell m_clearCell;
  SpaceStore * m_store;
  int m_column;
};

}

#endif
