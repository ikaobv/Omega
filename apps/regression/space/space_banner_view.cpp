#include "space_banner_view.h"
#include <apps/shared/poincare_helpers.h>
#include <assert.h>
#include <string.h>

using namespace Poincare;
using namespace Shared;

namespace Regression {

SpaceBannerView::SpaceBannerView() :
  m_texts{},
  m_numberOfTexts(1)
{
}

void SpaceBannerView::displayMessage(I18n::Message message) {
  m_numberOfTexts = 1;
  m_texts[0].setText(I18n::translate(message));
}

void SpaceBannerView::displaySurface(const SpaceStore * store) {
  m_texts[0].setText(I18n::translate(store->model() == SpaceStore::Model::Plane ? I18n::Message::PlaneRegressionFormula : I18n::Message::QuadraticSurfaceRegressionFormula));
  int n = store->numberOfCoefficients();
  for (int i = 0; i < n; i++) {
    char name[] = {static_cast<char>('a' + i), 0};
    setValue(i + 1, name, store->coefficient(i));
  }
  setValue(n + 1, "r2", store->determinationCoefficient());
  m_numberOfTexts = n + 2;
}

void SpaceBannerView::setValue(int index, const char * name, double value) {
  assert(index < k_maxNumberOfTexts);
  constexpr int precision = Preferences::LargeNumberOfSignificantDigits;
  constexpr int bufferSize = 6 + PrintFloat::charSizeForFloatsWithPrecision(precision);
  char buffer[bufferSize];
  int length = strlcpy(buffer, " ", bufferSize);
  length += strlcpy(buffer + length, name, bufferSize - length);
  length += strlcpy(buffer + length, "=", bufferSize - length);
  length += PoincareHelpers::ConvertFloatToText<double>(value, buffer + length, bufferSize - length, precision);
  strlcpy(buffer + length, " ", bufferSize - length);
  m_texts[index].setText(buffer);
}

}
