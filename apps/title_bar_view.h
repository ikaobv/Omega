#ifndef APPS_TITLE_BAR_VIEW_H
#define APPS_TITLE_BAR_VIEW_H

#include <escher.h>
#include "battery_view.h"
#include "shift_alpha_lock_view.h"
#include <apps/i18n.h>

class TitleBarView : public View {
public:
  TitleBarView();
  void drawRect(KDContext * ctx, KDRect rect) const override;
  void setTitle(I18n::Message title);
  bool setClock(int hours, int mins, bool enabled);
  bool setChargeState(Ion::Battery::Charge chargeState);
  bool setIsCharging(bool isCharging);
  bool setIsPlugged(bool isPlugged);
  bool setShiftAlphaLockStatus(Ion::Events::ShiftAlphaStatus status);
  void refreshPreferences();
  void reload();
private:
  /* Adds the version after the name of the application. The text is composed
   * when it is read, to follow the changes of language. */
  class TitleView : public MessageTextView {
  public:
    using MessageTextView::MessageTextView;
    const char * text() const override;
  };
  constexpr static KDCoordinate k_alphaRightMargin = 5;
  constexpr static KDCoordinate k_examIconWidth = 18;
  constexpr static KDCoordinate k_examIconHeight = 9;
  constexpr static KDCoordinate k_examIconMargin = 93;
  int numberOfSubviews() const override;
  void layoutSubviews(bool force = false) override;
  View * subviewAtIndex(int index) override;
  TitleView m_titleView;
  BatteryView m_batteryView;
  ShiftAlphaLockView m_shiftAlphaLockView;
  BufferTextView m_preferenceView;
  ImageView m_examModeIconView;
  BufferTextView m_clockView;
  int m_hours;
  int m_mins;
  bool m_clockEnabled;
};

#endif
