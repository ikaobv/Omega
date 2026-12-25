#ifndef REGRESSION_SPACE_BANNER_VIEW_H
#define REGRESSION_SPACE_BANNER_VIEW_H

#include "space_store.h"
#include <apps/i18n.h>
#include <apps/shared/banner_view.h>

namespace Regression {

// The equation of the surface

class SpaceBannerView : public Shared::BannerView {
public:
  SpaceBannerView();
  void displaySurface(const SpaceStore * store);
  void displayMessage(I18n::Message message);
private:
  class Text : public BufferTextView {
  public:
    Text() : BufferTextView(Font(), 0.5f, 0.5f, TextColor(), BackgroundColor()) {}
  };
  // The formula, the coefficients and the determination coefficient
  static constexpr int k_maxNumberOfTexts = SpaceStore::k_maxNumberOfCoefficients + 2;
  int numberOfSubviews() const override { return m_numberOfTexts; }
  View * subviewAtIndex(int index) override { return m_texts + index; }
  void setValue(int index, const char * name, double value);
  Text m_texts[k_maxNumberOfTexts];
  int m_numberOfTexts;
};

}

#endif
