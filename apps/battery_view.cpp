#include "battery_view.h"
#include <poincare/integer.h>
#include <assert.h>

const uint8_t flashMask[BatteryView::k_flashHeight][BatteryView::k_flashWidth] = {
  {0xDB, 0x00, 0x00, 0xFF},
  {0xB7, 0x00, 0x6D, 0xFF},
  {0x6D, 0x00, 0xDB, 0xFF},
  {0x24, 0x00, 0x00, 0x00},
  {0x00, 0x00, 0x00, 0x24},
  {0xFF, 0xDB, 0x00, 0x6D},
  {0xFF, 0x6D, 0x00, 0xB7},
  {0xFF, 0x00, 0x00, 0xDB},
};

bool BatteryView::setPercentage(Ion::Battery::Percentage percentage) {
  if (percentage.value != m_percentage.value || percentage.isExact != m_percentage.isExact) {
    m_percentage = percentage;
    markRectAsDirty(bounds());
    return true;
  }
  return false;
}

bool BatteryView::setIsCharging(bool isCharging) {
  if (m_isCharging != isCharging) {
    m_isCharging = isCharging;
    markRectAsDirty(bounds());
    return true;
  }
  return false;
}

void BatteryView::drawRect(KDContext * ctx, KDRect rect) const {
  ctx->fillRect(bounds(), Palette::Toolbar);
  char text[k_maxTextLength + 1];
  char * c = text;
  bool isLow = false;
  if (m_percentage.value == Ion::Battery::Percentage::k_unknown) {
    *c++ = '-';
    *c++ = '-';
  } else {
    int value = m_percentage.value;
    assert(value >= 0 && value <= 100);
    isLow = value <= k_lowPercentage && !m_isCharging;
    if (!m_percentage.isExact && value > 0) {
      // "At least 61%" is ">60%"
      *c++ = '>';
      value--;
    }
    c += Poincare::Integer(value).serialize(c, text + k_maxTextLength - c);
  }
  *c++ = '%';
  *c = 0;
  KDCoordinate textLeft = bounds().width() - Font()->stringSize(text).width();
  ctx->drawString(text, KDPoint(textLeft, 0), Font(), isLow ? Palette::YellowLight : Palette::Battery, Palette::Toolbar);
  if (m_isCharging) {
    KDRect frame(textLeft - k_flashMargin - k_flashWidth, (bounds().height() - k_flashHeight) / 2, k_flashWidth, k_flashHeight);
    KDColor flashWorkingBuffer[k_flashHeight * k_flashWidth];
    ctx->blendRectWithMask(frame, Palette::Battery, (const uint8_t *)flashMask, flashWorkingBuffer);
  }
}

KDSize BatteryView::minimalSizeForOptimalDisplay() const {
  // Always the same, for the other views not to move
  KDSize glyphSize = Font()->glyphSize();
  return KDSize(k_flashWidth + k_flashMargin + k_maxTextLength * glyphSize.width(), glyphSize.height());
}
