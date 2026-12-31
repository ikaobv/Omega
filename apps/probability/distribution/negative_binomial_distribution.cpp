#include "negative_binomial_distribution.h"
#include <algorithm>
#include <assert.h>
#include <cmath>

namespace Probability {

I18n::Message NegativeBinomialDistribution::parameterNameAtIndex(int index) {
  assert(index >= 0 && index < 2);
  return index == 0 ? I18n::Message::SmallR : I18n::Message::P;
}

I18n::Message NegativeBinomialDistribution::parameterDefinitionAtIndex(int index) {
  assert(index >= 0 && index < 2);
  return index == 0 ? I18n::Message::RequiredSuccessesDefinition : I18n::Message::SuccessProbability;
}

bool NegativeBinomialDistribution::authorizedValueAtIndex(float x, int index) const {
  if (index == 0) {
    return x >= 1.0f && x == std::floor(x) && x <= k_maxNumberOfOperations;
  }
  return x > 0.0f && x <= 1.0f;
}

double NegativeBinomialDistribution::maxDisplayedValue() const {
  double mean = m_parameter1 / m_parameter2;
  double standardDeviation = std::sqrt(m_parameter1 * (1.0 - m_parameter2)) / m_parameter2;
  return std::ceil(mean + 4.0 * standardDeviation + 1.0);
}

float NegativeBinomialDistribution::xMin() const {
  return -k_displayLeftMarginRatio * maxDisplayedValue();
}

float NegativeBinomialDistribution::xMax() const {
  return maxDisplayedValue() * (1.0f + k_displayRightMarginRatio);
}

float NegativeBinomialDistribution::yMax() const {
  double mode = m_parameter1 > 1.0 ? std::floor(1.0 + (m_parameter1 - 1.0) / m_parameter2) : 1.0;
  float result = evaluate(mode);
  if (!(result > 0.0f)) {
    result = 1.0f;
  }
  return result * (1.0f + k_displayTopMarginRatio);
}

double NegativeBinomialDistribution::evaluate(double k) const {
  k = std::round(k);
  double r = m_parameter1;
  double p = m_parameter2;
  if (std::isnan(k)) {
    return NAN;
  }
  if (k < r || std::isinf(k)) {
    return 0.0;
  }
  if (p == 1.0) {
    return k == r ? 1.0 : 0.0;
  }
  // binomial(k-1,r-1) * p^r * (1-p)^(k-r)
  return std::exp(std::lgamma(k) - std::lgamma(r) - std::lgamma(k - r + 1.0) + r * std::log(p) + (k - r) * std::log(1.0 - p));
}

}
