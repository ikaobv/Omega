#include "plot_controller.h"
#include "poincare_helpers.h"
#include <algorithm>
#include <cmath>
#include <float.h>
#include <string.h>

using namespace Poincare;

namespace Shared {

constexpr int PlotController::k_precision;

/* Plot view */

void PlotController::PlotView::Range::set(float xMin, float xMax, float yMin, float yMax) {
  m_xMin = xMin;
  m_xMax = xMax;
  m_yMin = yMin;
  m_yMax = yMax;
}

static void addMargins(double * min, double * max, double ratio) {
  double limit = FLT_MAX / 8.0;
  *min = std::max(-limit, std::min(limit, *min));
  *max = std::max(-limit, std::min(limit, *max));
  double range = *max - *min;
  /* Floats have to tell apart the ends of the range, and those of each unit of
   * the grid. */
  double minimalRange = std::max(std::fabs(*min), std::fabs(*max)) * 1e-4;
  if (range <= minimalRange) {
    range = minimalRange == 0.0 ? 1.0 : 2.0 * minimalRange;
    double center = *min / 2.0 + *max / 2.0;
    *min = center - range / 2.0;
    *max = center + range / 2.0;
  }
  *min -= ratio * range;
  *max += ratio * range;
}

void PlotController::PlotView::setRange(double xMin, double xMax, double yMin, double yMax) {
  addMargins(&xMin, &xMax, 0.08);
  addMargins(&yMin, &yMax, 0.12);
  m_range.set(xMin, xMax, yMin, yMax);
  reload();
  redraw();
}

void PlotController::PlotView::redraw() {
  markRectAsDirty(bounds());
}

char * PlotController::PlotView::label(Axis axis, int index) const {
  return const_cast<char *>(axis == Axis::Horizontal ? m_xLabels[index] : m_yLabels[index]);
}

void PlotController::PlotView::drawRect(KDContext * ctx, KDRect rect) const {
  ctx->fillRect(rect, Palette::BackgroundHard);
  drawGrid(ctx, rect);
  drawAxes(ctx, rect);
  simpleDrawBothAxesLabels(ctx, rect);
  m_controller->drawPlot(this, ctx, rect);
}

/* Content view */

PlotController::ContentView::ContentView(PlotController * controller) :
  m_plotView(controller),
  m_bannerLines{}
{
  for (BufferTextView & line : m_bannerLines) {
    line.setFont(KDFont::SmallFont);
    line.setAlignment(0.5f, 0.5f);
    line.setTextColor(BannerView::TextColor());
    line.setBackgroundColor(BannerView::BackgroundColor());
  }
}

void PlotController::ContentView::layoutSubviews(bool force) {
  KDCoordinate plotHeight = bounds().height() - k_numberOfBannerLines * k_lineHeight;
  m_plotView.setFrame(KDRect(0, 0, bounds().width(), plotHeight), force);
  for (int i = 0; i < k_numberOfBannerLines; i++) {
    m_bannerLines[i].setFrame(KDRect(0, plotHeight + i * k_lineHeight, bounds().width(), k_lineHeight), force);
  }
}

/* Controller */

PlotController::PlotController(Responder * parentResponder) :
  ViewController(parentResponder),
  m_contentView(this)
{
}

int PlotController::AppendText(char * buffer, int length, const char * text) {
  return std::min<int>(length + strlcpy(buffer + length, text, k_bannerTextSize - length), k_bannerTextSize - 1);
}

int PlotController::AppendValue(char * buffer, int length, const char * name, double value, int precision) {
  length = AppendText(buffer, length, name);
  constexpr int valueSize = PrintFloat::charSizeForFloatsWithPrecision(k_precision);
  char text[valueSize];
  PoincareHelpers::ConvertFloatToText<double>(value, text, valueSize, precision);
  return AppendText(buffer, length, text);
}

}
