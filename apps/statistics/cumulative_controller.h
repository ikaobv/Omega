#ifndef STATISTICS_CUMULATIVE_CONTROLLER_H
#define STATISTICS_CUMULATIVE_CONTROLLER_H

#include "store.h"
#include <apps/shared/plot_controller.h>
#include <apps/shared/text_table_controller.h>

namespace Statistics {

// The distinct values of a series, with their frequencies added up
struct CumulativeData {
  CumulativeData() : numberOfValues(0) {}
  void load(const Store * store, int series);
  double total() const { return numberOfValues == 0 ? 0.0 : cumulated[numberOfValues - 1]; }
  double percentage(int i) const { return 100.0 * cumulated[i] / total(); }
  int numberOfValues;
  double values[Store::k_maxNumberOfPairs];
  double frequencies[Store::k_maxNumberOfPairs];
  double cumulated[Store::k_maxNumberOfPairs];
};

class CumulativeTableController : public Shared::TextTableController {
public:
  CumulativeTableController(CumulativeData * data) : TextTableController(nullptr), m_data(data) {}
  const char * title() override { return I18n::translate(I18n::Message::CumulativeTable); }
  int numberOfRows() const override { return 1 + m_data->numberOfValues; }
  int numberOfColumns() const override { return 4; }
  TELEMETRY_ID("CumulativeTable");
private:
  void cellText(int i, int j, char * buffer) override;
  CumulativeData * m_data;
};

/* The share of the population that is not above each value: a staircase, where
 * percentiles can be read. */
class CumulativeController : public Shared::PlotController, public ButtonRowDelegate, public AlternateEmptyViewDefaultDelegate {
public:
  CumulativeController(Responder * parentResponder, ButtonRowController * header, Store * store);

  // AlternateEmptyViewDefaultDelegate
  bool isEmpty() const override { return m_store->isEmpty(); }
  I18n::Message emptyMessage() override { return I18n::Message::NoDataToPlot; }
  Responder * defaultController() override { return tabController(); }

  // ButtonRowDelegate
  int numberOfButtons(ButtonRowController::Position position) const override { return position == ButtonRowController::Position::Top && !isEmpty(); }
  Button * buttonAtIndex(int index, ButtonRowController::Position position) const override { return const_cast<Button *>(&m_tableButton); }

  // ViewController
  const char * title() override { return I18n::translate(I18n::Message::CumulativeTab); }
  void viewWillAppear() override;
  TELEMETRY_ID("Cumulative");

  // Responder
  bool handleEvent(Ion::Events::Event event) override;
  void didBecomeFirstResponder() override;
  void willExitResponderChain(Responder * nextFirstResponder) override;
private:
  StackViewController * stackController() const { return static_cast<StackViewController *>(parentResponder()->parentResponder()->parentResponder()); }
  Responder * tabController() const { return stackController()->parentResponder(); }
  void drawPlot(const PlotView * view, KDContext * ctx, KDRect rect) const override;
  void selectSeries(int series);
  void reloadBanner();
  Store * m_store;
  CumulativeData m_data;
  CumulativeTableController m_tableController;
  Button m_tableButton;
  int m_series;
  int m_selectedValue;
};

}

#endif
