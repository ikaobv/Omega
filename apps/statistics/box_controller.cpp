#include "box_controller.h"
#include "app.h"
#include "../shared/poincare_helpers.h"
#include <algorithm>

using namespace Poincare;
using namespace Shared;

namespace Statistics {

BoxController::BoxController(Responder * parentResponder, ButtonRowController * header, Store * store, int * selectedValue, int * selectedSeriesIndex) :
  MultipleDataViewController(parentResponder, store, selectedValue, selectedSeriesIndex),
  ButtonRowDelegate(header, nullptr),
  m_view(store, selectedValue)
{
}

void BoxController::viewWillAppear() {
  // The data may have changed: there may be less outliers
  if (selectedSeriesIndex() >= 0 && !m_store->seriesIsEmpty(selectedSeriesIndex())) {
    Store::BoxSummary summary;
    m_store->boxSummary(selectedSeriesIndex(), &summary);
    *m_selectedBarIndex = std::min(*m_selectedBarIndex, summary.numberOfValues() - 1);
  } else {
    *m_selectedBarIndex = 0;
  }
  MultipleDataViewController::viewWillAppear();
}

bool BoxController::moveSelectionHorizontally(int deltaIndex) {
  BoxView * boxView = m_view.dataViewAtIndex(selectedSeriesIndex());
  if (boxView->selectValue(boxView->selectedValue() + deltaIndex)) {
    reloadBannerView();
    return true;
  }
  return false;
}

const char * BoxController::title() {
  return I18n::translate(I18n::Message::BoxTab);
}

Responder * BoxController::tabController() const {
  return (parentResponder()->parentResponder()->parentResponder());
}

void BoxController::reloadBannerView() {
  if (selectedSeriesIndex() < 0) {
    return;
  }

  Store::BoxSummary summary;
  m_store->boxSummary(selectedSeriesIndex(), &summary);
  int selectedValue = m_view.dataViewAtIndex(selectedSeriesIndex())->selectedValue();

  // Set series name
  char seriesChar = '0' + selectedSeriesIndex() + 1;
  char bufferName[] = {' ', 'V', seriesChar, '/', 'N', seriesChar, 0};
  m_view.bannerView()->seriesName()->setText(bufferName);

  // Set calculation name
  I18n::Message calculationName[5] = {
    summary.numberOfLowOutliers > 0 ? I18n::Message::LowWhisker : I18n::Message::Minimum,
    I18n::Message::FirstQuartile,
    I18n::Message::Median,
    I18n::Message::ThirdQuartile,
    summary.numberOfHighOutliers > 0 ? I18n::Message::HighWhisker : I18n::Message::Maximum
  };
  m_view.bannerView()->calculationName()->setMessage(summary.isOutlier(selectedValue) ? I18n::Message::Outlier : calculationName[selectedValue - summary.numberOfLowOutliers]);

  // Set calculation result
  assert(UTF8Decoder::CharSizeOfCodePoint(' ') == 1);
  constexpr int precision = Preferences::LargeNumberOfSignificantDigits;
  constexpr int bufferSize = PrintFloat::charSizeForFloatsWithPrecision(precision) + 1;
  char buffer[bufferSize];
  int numberOfChar = PoincareHelpers::ConvertFloatToText<double>(summary.values[selectedValue], buffer, bufferSize, precision);
  buffer[numberOfChar++] = ' ';
  assert(numberOfChar <= bufferSize - 1);
  buffer[numberOfChar] = 0;
  m_view.bannerView()->calculationValue()->setText(buffer);

  m_view.bannerView()->reload();
}

}
