#include "cumulative_controller.h"
#include <algorithm>
#include <assert.h>

using namespace Shared;

namespace Statistics {

void CumulativeData::load(const Store * store, int series) {
  numberOfValues = store->distinctValues(series, values, frequencies);
  double sum = 0.0;
  for (int i = 0; i < numberOfValues; i++) {
    sum += frequencies[i];
    cumulated[i] = sum;
  }
}

void CumulativeTableController::cellText(int i, int j, char * buffer) {
  if (j == 0) {
    constexpr I18n::Message titles[] = {I18n::Message::ValueTitle, I18n::Message::FrequencyTitle, I18n::Message::CumulatedTitle, I18n::Message::CumulatedPercentageTitle};
    strlcpy(buffer, I18n::translate(titles[i]), k_textSize);
    return;
  }
  int k = j - 1;
  PrintValue(i == 0 ? m_data->values[k] : (i == 1 ? m_data->frequencies[k] : (i == 2 ? m_data->cumulated[k] : m_data->percentage(k))), buffer);
}

CumulativeController::CumulativeController(Responder * parentResponder, ButtonRowController * header, Store * store) :
  PlotController(parentResponder),
  ButtonRowDelegate(header, nullptr),
  m_store(store),
  m_tableController(&m_data),
  m_tableButton(this, I18n::Message::CumulativeTable, Invocation([](void * context, void * sender) {
    CumulativeController * controller = static_cast<CumulativeController *>(context);
    controller->stackController()->push(&controller->m_tableController);
    return true;
  }, this), KDFont::SmallFont),
  m_series(-1),
  m_selectedValue(0)
{
}

void CumulativeController::viewWillAppear() {
  ViewController::viewWillAppear();
  if (m_series < 0 || m_store->seriesIsEmpty(m_series)) {
    m_series = m_store->indexOfKthNonEmptySeries(0);
    m_selectedValue = 0;
  }
  int selectedValue = m_selectedValue;
  selectSeries(m_series);
  m_selectedValue = std::min(selectedValue, m_data.numberOfValues - 1);
  reloadBanner();
}

void CumulativeController::selectSeries(int series) {
  m_series = series;
  m_selectedValue = 0;
  m_data.load(m_store, series);
  // The first steps need some room on the left
  plotView()->setRange(m_data.values[0], m_data.values[m_data.numberOfValues - 1], 0.0, 100.0);
  reloadBanner();
}

void CumulativeController::reloadBanner() {
  char buffer[k_bannerTextSize] = "";
  char seriesName[] = {'V', static_cast<char>('1' + m_series), '/', 'N', static_cast<char>('1' + m_series), ' ', ' ', 0};
  int length = AppendText(buffer, 0, seriesName);
  length = AppendText(buffer, length, I18n::translate(I18n::Message::ValueTitle));
  length = AppendValue(buffer, length, ": ", m_data.values[m_selectedValue]);
  length = AppendText(buffer, length, "  ");
  length = AppendText(buffer, length, I18n::translate(I18n::Message::FrequencyTitle));
  AppendValue(buffer, length, ": ", m_data.frequencies[m_selectedValue]);
  setBannerText(0, buffer);
  length = AppendText(buffer, 0, I18n::translate(I18n::Message::CumulatedTitle));
  length = AppendValue(buffer, length, ": ", m_data.cumulated[m_selectedValue]);
  length = AppendValue(buffer, length, "  (", m_data.percentage(m_selectedValue));
  AppendText(buffer, length, " %)");
  setBannerText(1, buffer);
  plotView()->redraw();
}

void CumulativeController::drawPlot(const PlotView * view, KDContext * ctx, KDRect rect) const {
  KDColor color = Store::colorOfSeriesAtIndex(m_series);
  double height = 0.0;
  float x = view->xMin();
  for (int i = 0; i < m_data.numberOfValues; i++) {
    float value = m_data.values[i];
    double newHeight = m_data.percentage(i);
    view->drawHorizontalOrVerticalSegment(ctx, rect, PlotView::Axis::Horizontal, height, x, value, color, 2);
    view->drawHorizontalOrVerticalSegment(ctx, rect, PlotView::Axis::Vertical, value, height, newHeight, color, 2);
    x = value;
    height = newHeight;
  }
  view->drawHorizontalOrVerticalSegment(ctx, rect, PlotView::Axis::Horizontal, height, x, view->xMax(), color, 2);
  // What is selected, with its share on the axis
  float value = m_data.values[m_selectedValue];
  float percentage = m_data.percentage(m_selectedValue);
  view->drawHorizontalOrVerticalSegment(ctx, rect, PlotView::Axis::Horizontal, percentage, view->xMin(), value, Palette::SecondaryText, 1, 3);
  view->drawDot(ctx, rect, value, percentage, Palette::PrimaryText, PlotView::Size::Large);
}

void CumulativeController::didBecomeFirstResponder() {
  if (header()->selectedButton() >= 0) {
    // The button has to become the first responder again
    header()->setSelectedButton(-1);
    header()->setSelectedButton(0);
  }
}

void CumulativeController::willExitResponderChain(Responder * nextFirstResponder) {
  if (nextFirstResponder == tabController()) {
    header()->setSelectedButton(-1);
  }
}

bool CumulativeController::handleEvent(Ion::Events::Event event) {
  if (header()->selectedButton() >= 0) {
    if (event == Ion::Events::Down) {
      header()->setSelectedButton(-1);
      Container::activeApp()->setFirstResponder(this);
      return true;
    }
    if (event == Ion::Events::Up) {
      header()->setSelectedButton(-1);
      Container::activeApp()->setFirstResponder(tabController());
      return true;
    }
    return false;
  }
  if (event == Ion::Events::Left || event == Ion::Events::Right) {
    int selectedValue = m_selectedValue + (event == Ion::Events::Left ? -1 : 1);
    if (selectedValue >= 0 && selectedValue < m_data.numberOfValues) {
      m_selectedValue = selectedValue;
      reloadBanner();
    }
    return true;
  }
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    stackController()->push(&m_tableController);
    return true;
  }
  if (event == Ion::Events::Up || event == Ion::Events::Down) {
    int direction = event == Ion::Events::Up ? -1 : 1;
    for (int series = m_series + direction; series >= 0 && series < Store::k_numberOfSeries; series += direction) {
      if (!m_store->seriesIsEmpty(series)) {
        selectSeries(series);
        return true;
      }
    }
    if (event == Ion::Events::Up) {
      header()->setSelectedButton(0);
    }
    return true;
  }
  return false;
}

}
