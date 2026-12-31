#ifndef REGRESSION_RESIDUAL_CONTROLLER_H
#define REGRESSION_RESIDUAL_CONTROLLER_H

#include "store.h"
#include <apps/shared/plot_controller.h>

namespace Regression {

// How far each point is above the regression curve
class ResidualController : public Shared::PlotController {
public:
  ResidualController(Store * store);
  // Return false if the regression is undefined
  bool setSeries(int series, Poincare::Context * context);
  const char * title() override { return I18n::translate(I18n::Message::ResidualPlot); }
  void viewWillAppear() override;
  bool handleEvent(Ion::Events::Event event) override;
  TELEMETRY_ID("RegressionResiduals");
private:
  void drawPlot(const PlotView * view, KDContext * ctx, KDRect rect) const override;
  void reloadBanner();
  Store * m_store;
  int m_series;
  int m_selectedPoint; // In the order of the abscissas
  uint8_t m_order[Store::k_maxNumberOfPairs];
  double m_residuals[Store::k_maxNumberOfPairs];
};

}

#endif
