#ifndef REGRESSION_SPACE_DATA_CONTROLLER_H
#define REGRESSION_SPACE_DATA_CONTROLLER_H

#include "space_column_controller.h"
#include "space_graph_controller.h"
#include "space_model_controller.h"
#include "space_store.h"
#include <apps/shared/editable_cell_table_view_controller.h>
#include <apps/shared/store_cell.h>
#include <apps/shared/store_title_cell.h>

namespace Regression {

/* The table where the user enters the coordinates of the points. Its header has
 * buttons to choose the surface and to display it. */

class SpaceDataController : public Shared::EditableCellTableViewController, public ButtonRowDelegate {
public:
  SpaceDataController(Responder * parentResponder, InputEventHandlerDelegate * inputEventHandlerDelegate, SpaceStore * store, Graph::SurfaceCamera * camera, ButtonRowController * header);
  bool handleAnalogInput() { return m_graphController.handleAnalogInput(); }

  // ViewController
  const char * title() override { return "3D"; }
  void viewWillAppear() override;
  TELEMETRY_ID("SpaceData");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  void willExitResponderChain(Responder * nextFirstResponder) override;
  // ButtonRowDelegate
  int numberOfButtons(ButtonRowController::Position position) const override { return position == ButtonRowController::Position::Top ? 2 : 0; }
  Button * buttonAtIndex(int index, ButtonRowController::Position position) const override;
  // TableViewDataSource
  int numberOfColumns() const override { return SpaceStore::k_numberOfColumns; }
  KDCoordinate columnWidth(int i) override { return k_cellWidth; }
  HighlightCell * reusableCell(int index, int type) override;
  int reusableCellCount(int type) override { return type == k_titleCellType ? SpaceStore::k_numberOfColumns : k_maxNumberOfEditableCells; }
  int typeAtLocation(int i, int j) override { return j == 0 ? k_titleCellType : k_editableCellType; }
  void willDisplayCellAtLocation(HighlightCell * cell, int i, int j) override;
private:
  static constexpr int k_titleCellType = 0;
  static constexpr int k_editableCellType = 1;
  // Use the whole width of the screen
  static constexpr KDCoordinate k_cellWidth = (Ion::Display::Width - k_margin - k_scrollBarMargin) / SpaceStore::k_numberOfColumns;
  static constexpr int k_maxNumberOfEditableCells = SpaceStore::k_numberOfColumns * ((Ion::Display::Height - Metric::TitleBarHeight - Metric::TabHeight) / k_cellHeight + 2);

  StackViewController * stackController() const { return static_cast<StackViewController *>(parentResponder()->parentResponder()); }
  Responder * tabController() const override { return stackController()->parentResponder(); }
  SelectableTableView * selectableTableView() override { return &m_selectableTableView; }
  bool cellAtLocationIsEditable(int columnIndex, int rowIndex) override { return rowIndex > 0; }
  bool setDataAtLocation(double floatBody, int columnIndex, int rowIndex) override;
  double dataAtLocation(int columnIndex, int rowIndex) override { return m_store->get(columnIndex, rowIndex - 1); }
  int numberOfElementsInColumn(int columnIndex) const override { return m_store->numberOfPoints(); }
  int maxNumberOfElements() const override { return SpaceStore::k_maxNumberOfPoints; }

  SpaceStore * m_store;
  SelectableTableView m_selectableTableView;
  Shared::StoreTitleCell m_titleCells[SpaceStore::k_numberOfColumns];
  Shared::StoreCell m_editableCells[k_maxNumberOfEditableCells];
  SpaceGraphController m_graphController;
  SpaceModelController m_modelController;
  SpaceColumnController m_columnController;
  Button m_graphButton;
  Button m_modelButton;
};

}

#endif
