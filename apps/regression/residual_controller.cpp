#include "residual_controller.h"
#include <algorithm>
#include <cmath>

using namespace Shared;

namespace Regression {

ResidualController::ResidualController(Store * store) :
  PlotController(nullptr),
  m_store(store),
  m_series(0),
  m_selectedPoint(0),
  m_order{},
  m_residuals{}
{
}

bool ResidualController::setSeries(int series, Poincare::Context * context) {
  m_series = series;
  m_selectedPoint = 0;
  int numberOfPoints = m_store->numberOfPairsOfSeries(series);
  for (int i = 0; i < numberOfPoints; i++) {
    m_order[i] = i;
    double y = m_store->get(series, 1, i);
    m_residuals[i] = y - m_store->yValueForXValue(series, m_store->get(series, 0, i), context);
    if (std::fabs(m_residuals[i]) <= 1e-13 * std::fabs(y)) {
      // The curve goes through the point, this is only a rounding error
      m_residuals[i] = 0.0;
    }
    if (!std::isfinite(m_residuals[i])) {
      return false;
    }
  }
  std::sort(m_order, m_order + numberOfPoints, [this](uint8_t a, uint8_t b) {
    double xa = m_store->get(m_series, 0, a);
    double xb = m_store->get(m_series, 0, b);
    return xa < xb || (xa == xb && a < b);
  });
  return numberOfPoints > 0;
}

void ResidualController::viewWillAppear() {
  ViewController::viewWillAppear();
  int numberOfPoints = m_store->numberOfPairsOfSeries(m_series);
  double maximum = 0.0;
  for (int i = 0; i < numberOfPoints; i++) {
    maximum = std::max(maximum, std::fabs(m_residuals[i]));
  }
  // The same scale on both sides of zero
  plotView()->setRange(m_store->get(m_series, 0, m_order[0]), m_store->get(m_series, 0, m_order[numberOfPoints - 1]), -maximum, maximum);
  reloadBanner();
}

void ResidualController::reloadBanner() {
  int point = m_order[m_selectedPoint];
  char buffer[k_bannerTextSize] = "";
  int length = AppendText(buffer, 0, I18n::translate(I18n::Message::DataPoint));
  length = AppendValue(buffer, length, " ", point + 1);
  length = AppendValue(buffer, length, "  x=", m_store->get(m_series, 0, point));
  AppendValue(buffer, length, "  y=", m_store->get(m_series, 1, point));
  setBannerText(0, buffer);
  length = AppendText(buffer, 0, I18n::translate(I18n::Message::Residual));
  AppendValue(buffer, length, ": ", m_residuals[point]);
  setBannerText(1, buffer);
  plotView()->redraw();
}

void ResidualController::drawPlot(const PlotView * view, KDContext * ctx, KDRect rect) const {
  KDColor color = Store::colorOfSeriesAtIndex(m_series);
  view->drawLine(ctx, rect, PlotView::Axis::Horizontal, 0.0f, color, 1);
  int numberOfPoints = m_store->numberOfPairsOfSeries(m_series);
  for (int i = 0; i < numberOfPoints; i++) {
    float x = m_store->get(m_series, 0, i);
    view->drawHorizontalOrVerticalSegment(ctx, rect, PlotView::Axis::Vertical, x, 0.0f, m_residuals[i], Store::colorLightOfSeriesAtIndex(m_series), 1);
    view->drawDot(ctx, rect, x, m_residuals[i], color, PlotView::Size::Small);
  }
  int point = m_order[m_selectedPoint];
  view->drawDot(ctx, rect, m_store->get(m_series, 0, point), m_residuals[point], Palette::PrimaryText, PlotView::Size::Large);
}

bool ResidualController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Left || event == Ion::Events::Right) {
    int selectedPoint = m_selectedPoint + (event == Ion::Events::Left ? -1 : 1);
    if (selectedPoint >= 0 && selectedPoint < m_store->numberOfPairsOfSeries(m_series)) {
      m_selectedPoint = selectedPoint;
      reloadBanner();
    }
    return true;
  }
  return false;
}

}
