#ifndef APPS_BATTERY_VIEW_H
#define APPS_BATTERY_VIEW_H

#include <escher.h>

// The percentage, after a flash when the battery is charging

class BatteryView : public TransparentView {
public:
  BatteryView() :
    m_percentage{Ion::Battery::Percentage::k_unknown, false},
    m_isCharging(false)
  {}
  // These return true if the view has changed
  bool setPercentage(Ion::Battery::Percentage percentage);
  bool setIsCharging(bool isCharging);
  void drawRect(KDContext * ctx, KDRect rect) const override;
  KDSize minimalSizeForOptimalDisplay() const override;
  constexpr static int k_flashHeight = 8;
  constexpr static int k_flashWidth = 4;
private:
  constexpr static int k_maxTextLength = 4; // "100%"
  constexpr static int k_lowPercentage = 10;
  constexpr static KDCoordinate k_flashMargin = 2;
  static const KDFont * Font() { return KDFont::SmallFont; }
  Ion::Battery::Percentage m_percentage;
  bool m_isCharging;
};

#endif
