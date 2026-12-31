#include "box_view.h"
#include "box_controller.h"
#include <assert.h>
#include <cmath>

using namespace Shared;

namespace Statistics {

BoxView::BoxView(Store * store, int series, Shared::BannerView * bannerView, int * selectedValue, KDColor color, KDColor lightColor) :
  CurveView(&m_boxRange, nullptr, bannerView, nullptr),
  m_store(store),
  m_boxRange(BoxRange(store)),
  m_series(series),
  m_selectedValue(selectedValue),
  m_selectedHistogramColor(color),
  m_selectedHistogramLightColor(lightColor)
{
}

bool BoxView::selectValue(int selectedValue) {
  Store::BoxSummary summary;
  m_store->boxSummary(m_series, &summary);
  if (selectedValue < 0 || selectedValue >= summary.numberOfValues()) {
    return false;
  }
  if (*m_selectedValue != selectedValue) {
    *m_selectedValue = selectedValue;
    reload();
  }
  return true;
}

void BoxView::reload() {
  CurveView::reload();
  KDCoordinate minY = boxLowerBoundPixel();
  // The outliers are wider than their pixel
  markRectAsDirty(KDRect(0, minY, bounds().width(), boxUpperBoundPixel() - minY));
}

void BoxView::drawRect(KDContext * ctx, KDRect rect) const {
  ctx->fillRect(rect, Palette::BackgroundHard);

  KDCoordinate lowBoundPixel = boxLowerBoundPixel();
  KDCoordinate upBoundPixel = boxUpperBoundPixel();
  float lowBound = pixelToFloat(Axis::Vertical, upBoundPixel);
  float upBound = pixelToFloat(Axis::Vertical, lowBoundPixel);
  Store::BoxSummary summary;
  m_store->boxSummary(m_series, &summary);
  double minVal = summary.fiveNumbers(0);
  double firstQuart = summary.fiveNumbers(1);
  double thirdQuart = summary.fiveNumbers(3);
  double maxVal = summary.fiveNumbers(4);

  KDColor boxColor = isMainViewSelected() ? m_selectedHistogramLightColor : Palette::StatisticsNotSelected;
  // Draw the main box
  KDCoordinate firstQuartilePixels = std::round(floatToPixel(Axis::Horizontal, firstQuart));
  KDCoordinate thirdQuartilePixels = std::round(floatToPixel(Axis::Horizontal, thirdQuart));
  ctx->fillRect(KDRect(firstQuartilePixels, lowBoundPixel, thirdQuartilePixels - firstQuartilePixels+2,
    upBoundPixel-lowBoundPixel), boxColor);

  // Draw the horizontal lines linking the box to the extreme bounds
  KDColor horizontalColor = isMainViewSelected() ? m_selectedHistogramColor : Palette::SecondaryText;
  float segmentOrd = (lowBound + upBound)/ 2.0f;
  drawHorizontalOrVerticalSegment(ctx, rect, Axis::Horizontal, segmentOrd, minVal, firstQuart, horizontalColor);
  drawHorizontalOrVerticalSegment(ctx, rect, Axis::Horizontal, segmentOrd, thirdQuart, maxVal, horizontalColor);

  /* We then draw all the vertical lines of the box and then recolor the
   * the selected quantile (if there is one). As two quantiles can have the same
   * value, we cannot choose line colors and then color only once the vertical
   * lines. This solution could hide the highlighted line by coloring the next
   * quantile if it has the same value. */
  for (int k = 0; k < 5; k++) {
    drawHorizontalOrVerticalSegment(ctx, rect, Axis::Vertical, summary.fiveNumbers(k), lowBound, upBound, Palette::StatisticsBoxVerticalLine, k_quantileBarWidth);
  }
  for (int k = 0; k < summary.numberOfValues(); k++) {
    if (summary.isOutlier(k)) {
      drawDot(ctx, rect, summary.values[k], segmentOrd, horizontalColor, Size::Small);
    }
  }
  int selected = *m_selectedValue;
  if (isMainViewSelected() && selected >= 0 && selected < summary.numberOfValues()) {
    if (summary.isOutlier(selected)) {
      drawDot(ctx, rect, summary.values[selected], segmentOrd, Palette::StatisticsBox, Size::Large);
    } else {
      drawHorizontalOrVerticalSegment(ctx, rect, Axis::Vertical, summary.values[selected], lowBound, upBound, Palette::StatisticsBox, k_quantileBarWidth);
    }
  }
}

KDCoordinate BoxView::boxLowerBoundPixel() const {
  return bounds().height() / 2 - k_boxHeight / 2;
}

KDCoordinate BoxView::boxUpperBoundPixel() const {
  return bounds().height() / 2 + k_boxHeight / 2;
}


}
