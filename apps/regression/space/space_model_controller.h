#ifndef REGRESSION_SPACE_MODEL_CONTROLLER_H
#define REGRESSION_SPACE_MODEL_CONTROLLER_H

#include "space_store.h"
#include <apps/i18n.h>
#include <escher.h>

namespace Regression {

// Lets the user choose the kind of surface

class SpaceModelController : public ViewController, public SimpleListViewDataSource, public SelectableTableViewDataSource {
public:
  SpaceModelController(Responder * parentResponder, SpaceStore * store);
  static I18n::Message ModelName(SpaceStore::Model model);
  // ViewController
  const char * title() override;
  View * view() override { return &m_selectableTableView; }
  TELEMETRY_ID("SpaceModel");
  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  // SimpleListViewDataSource
  int numberOfRows() const override { return SpaceStore::k_numberOfModels; }
  KDCoordinate cellHeight() override { return Metric::ParameterCellHeight; }
  HighlightCell * reusableCell(int index) override { return m_cells + index; }
  int reusableCellCount() const override { return SpaceStore::k_numberOfModels; }
  void willDisplayCellForIndex(HighlightCell * cell, int index) override;
private:
  SelectableTableView m_selectableTableView;
  MessageTableCellWithMessage m_cells[SpaceStore::k_numberOfModels];
  SpaceStore * m_store;
};

}

#endif
