#ifndef REGRESSION_COMPARISON_CONTROLLER_H
#define REGRESSION_COMPARISON_CONTROLLER_H

#include "store.h"
#include <apps/shared/text_table_controller.h>

namespace Regression {

/* All the models, from the closest to the points to the farthest. OK uses the
 * selected one. */
class ComparisonController : public Shared::TextTableController {
public:
  ComparisonController(Store * store);
  void setSeries(int series, Poincare::Context * context);
  const char * title() override { return I18n::translate(I18n::Message::CompareModels); }
  int numberOfRows() const override { return 1 + Model::k_numberOfModels; }
  int numberOfColumns() const override { return 3; }
  KDCoordinate columnWidth(int i) override;
  TELEMETRY_ID("RegressionComparison");
private:
  void cellText(int i, int j, char * buffer) override;
  bool chooseRow(int j) override;
  Store * m_store;
  int m_series;
  Model::Type m_models[Model::k_numberOfModels];
  double m_determinationCoefficients[Model::k_numberOfModels];
};

}

#endif
