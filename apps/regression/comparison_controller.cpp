#include "comparison_controller.h"
#include "regression_controller.h"
#include <cmath>
#include <string.h>

using namespace Shared;

namespace Regression {

ComparisonController::ComparisonController(Store * store) :
  TextTableController(nullptr),
  m_store(store),
  m_series(0),
  m_models{},
  m_determinationCoefficients{}
{
  setNotes(I18n::Message::CompareModelsNote1, I18n::Message::CompareModelsNote2);
}

void ComparisonController::setSeries(int series, Poincare::Context * context) {
  m_series = series;
  for (int i = 0; i < Model::k_numberOfModels; i++) {
    Model::Type model = static_cast<Model::Type>(i);
    double r2 = m_store->determinationCoefficientWithModel(series, model, context);
    // Insertion sort. The undefined ones are the last ones.
    int j = i;
    while (j > 0 && !std::isnan(r2) && !(m_determinationCoefficients[j - 1] >= r2)) {
      m_models[j] = m_models[j - 1];
      m_determinationCoefficients[j] = m_determinationCoefficients[j - 1];
      j--;
    }
    m_models[j] = model;
    m_determinationCoefficients[j] = r2;
  }
}

KDCoordinate ComparisonController::columnWidth(int i) {
  constexpr KDCoordinate width = Ion::Display::Width - k_margin - k_rightMargin;
  return i == 0 ? width - 2 * (width / 3) : width / 3;
}

void ComparisonController::cellText(int i, int j, char * buffer) {
  if (j == 0) {
    const char * titles[] = {I18n::translate(I18n::Message::Regression), "R2", I18n::translate(I18n::Message::NumberOfCoefficients)};
    strlcpy(buffer, titles[i], k_textSize);
    return;
  }
  Model::Type model = m_models[j - 1];
  if (i == 0) {
    strlcpy(buffer, I18n::translate(RegressionController::ModelName(model)), k_textSize);
  } else if (i == 1 && std::isnan(m_determinationCoefficients[j - 1])) {
    strlcpy(buffer, "-", k_textSize);
  } else {
    PrintValue(i == 1 ? m_determinationCoefficients[j - 1] : m_store->regressionModel(model)->numberOfCoefficients(), buffer);
  }
}

bool ComparisonController::chooseRow(int j) {
  if (j < 1) {
    return false;
  }
  if (std::isnan(m_determinationCoefficients[j - 1])) {
    Container::activeApp()->displayWarning(I18n::Message::DataNotSuitableForRegression);
    return true;
  }
  m_store->setSeriesRegressionType(m_series, m_models[j - 1]);
  // Back to the graph, to see it
  StackViewController * stack = static_cast<StackViewController *>(parentResponder());
  stack->pop();
  stack->pop();
  return true;
}

}
