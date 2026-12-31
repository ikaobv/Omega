#ifndef SHARED_PLOT_CONTROLLER_H
#define SHARED_PLOT_CONTROLLER_H

#include "banner_view.h"
#include "curve_view.h"
#include <escher.h>

namespace Shared {

/* A graph that a controller draws by itself, above lines of text that explain
 * what is selected. The window is always chosen by the controller. */

class PlotController : public ViewController {
public:
  PlotController(Responder * parentResponder);
  View * view() override { return &m_contentView; }
  void didBecomeFirstResponder() override {}
protected:
  static constexpr int k_numberOfBannerLines = 2;
  static constexpr int k_bannerTextSize = 128;
  static constexpr int k_precision = Poincare::Preferences::LargeNumberOfSignificantDigits;

  class PlotView : public CurveView {
  public:
    PlotView(PlotController * controller) : CurveView(&m_range), m_controller(controller) {}
    void drawRect(KDContext * ctx, KDRect rect) const override;
    // Margins are added around these bounds
    void setRange(double xMin, double xMax, double yMin, double yMax);
    void redraw();
    float xMin() const { return m_range.xMin(); }
    float xMax() const { return m_range.xMax(); }
    using CurveView::Axis;
    using CurveView::Size;
    using CurveView::drawCartesianCurve;
    using CurveView::drawDot;
    using CurveView::drawHorizontalOrVerticalSegment;
    using CurveView::drawLine;
    using CurveView::drawSegment;
  private:
    class Range : public CurveViewRange {
    public:
      Range() : m_xMin(-1.0f), m_xMax(1.0f), m_yMin(-1.0f), m_yMax(1.0f) {}
      void set(float xMin, float xMax, float yMin, float yMax);
      float xMin() const override { return m_xMin; }
      float xMax() const override { return m_xMax; }
      float yMin() const override { return m_yMin; }
      float yMax() const override { return m_yMax; }
    private:
      float m_xMin;
      float m_xMax;
      float m_yMin;
      float m_yMax;
    };
    char * label(Axis axis, int index) const override;
    Range m_range;
    PlotController * m_controller;
    char m_xLabels[k_maxNumberOfXLabels][k_labelBufferMaxSize];
    char m_yLabels[k_maxNumberOfYLabels][k_labelBufferMaxSize];
  };

  PlotView * plotView() { return m_contentView.plotView(); }
  void setBannerText(int line, const char * text) { m_contentView.bannerLine(line)->setText(text); }
  // Add a name and a number to the text. Return the new length.
  static int AppendValue(char * buffer, int length, const char * name, double value, int precision = k_precision);
  static int AppendText(char * buffer, int length, const char * text);
private:
  // Called after the axes have been drawn
  virtual void drawPlot(const PlotView * view, KDContext * ctx, KDRect rect) const = 0;

  class ContentView : public View {
  public:
    ContentView(PlotController * controller);
    PlotView * plotView() { return &m_plotView; }
    BufferTextView * bannerLine(int i) { return m_bannerLines + i; }
  private:
    static constexpr KDCoordinate k_lineHeight = 18;
    int numberOfSubviews() const override { return 1 + k_numberOfBannerLines; }
    View * subviewAtIndex(int index) override { return index == 0 ? static_cast<View *>(&m_plotView) : m_bannerLines + index - 1; }
    void layoutSubviews(bool force = false) override;
    PlotView m_plotView;
    BufferTextView m_bannerLines[k_numberOfBannerLines];
  };
  ContentView m_contentView;
};

}

#endif
