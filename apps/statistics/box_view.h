#ifndef STATISTICS_BOX_VIEW_H
#define STATISTICS_BOX_VIEW_H

#include <escher.h>
#include "store.h"
#include "box_range.h"
#include "../constant.h"
#include "../shared/curve_view.h"

namespace Statistics {

class BoxController;

class BoxView : public Shared::CurveView {
public:
  BoxView(Store * store, int series, Shared::BannerView * bannerView, int * selectedValue, KDColor color, KDColor lightColor);
  // The values are those of Store::BoxSummary
  int selectedValue() const { return *m_selectedValue; }
  bool selectValue(int selectedValue);
  int series() const { return m_series; }

  // CurveView
  void reload() override;

  // View
  void drawRect(KDContext * ctx, KDRect rect) const override;
private:
  static constexpr KDCoordinate k_boxHeight = 40;
  static constexpr KDCoordinate k_quantileBarWidth = 2;
  KDCoordinate boxLowerBoundPixel() const;
  KDCoordinate boxUpperBoundPixel() const;
  Store * m_store;
  BoxRange m_boxRange;
  int m_series;
  int * m_selectedValue;
  KDColor m_selectedHistogramColor;
  KDColor m_selectedHistogramLightColor;
};

}


#endif
