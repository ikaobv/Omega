#include "hypergeometric_distribution.h"
#include <algorithm>
#include <assert.h>
#include <cmath>

namespace Probability {

double HypergeometricDistribution::parameterValueAtIndex(int index) {
  assert(index >= 0 && index < k_numberOfParameters);
  return m_parameters[index];
}

void HypergeometricDistribution::setParameterAtIndex(float f, int index) {
  assert(index >= 0 && index < k_numberOfParameters);
  m_parameters[index] = f;
  if (index == 0) {
    m_parameters[1] = std::min(m_parameters[1], populationSize());
    m_parameters[2] = std::min(m_parameters[2], populationSize());
  }
}

I18n::Message HypergeometricDistribution::parameterNameAtIndex(int index) {
  assert(index >= 0 && index < k_numberOfParameters);
  constexpr I18n::Message names[] = {I18n::Message::CapitalN, I18n::Message::CapitalK, I18n::Message::N};
  return names[index];
}

I18n::Message HypergeometricDistribution::parameterDefinitionAtIndex(int index) {
  assert(index >= 0 && index < k_numberOfParameters);
  constexpr I18n::Message definitions[] = {I18n::Message::PopulationSizeDefinition, I18n::Message::PopulationSuccessesDefinition, I18n::Message::DrawsDefinition};
  return definitions[index];
}

bool HypergeometricDistribution::authorizedValueAtIndex(float x, int index) const {
  if (!(x >= 0.0f) || x != std::floor(x)) {
    return false;
  }
  return index == 0 ? x >= 1.0f && x <= k_maxNumberOfOperations : x <= populationSize();
}

double HypergeometricDistribution::minValue() const {
  return std::max(0.0, draws() + populationSuccesses() - populationSize());
}

double HypergeometricDistribution::maxValue() const {
  return std::min(draws(), populationSuccesses());
}

float HypergeometricDistribution::xMin() const {
  float max = std::max(1.0, maxValue());
  return -k_displayLeftMarginRatio * max;
}

float HypergeometricDistribution::xMax() const {
  float max = std::max(1.0, maxValue());
  return max + k_displayRightMarginRatio * max;
}

float HypergeometricDistribution::yMax() const {
  double mode = std::floor((draws() + 1.0) * (populationSuccesses() + 1.0) / (populationSize() + 2.0));
  float result = evaluate(mode);
  if (!(result > 0.0f)) {
    result = 1.0f;
  }
  return result * (1.0f + k_displayTopMarginRatio);
}

static double lnBinomialCoefficient(double n, double k) {
  return std::lgamma(n + 1.0) - std::lgamma(k + 1.0) - std::lgamma(n - k + 1.0);
}

double HypergeometricDistribution::evaluate(double k) const {
  k = std::round(k);
  if (std::isnan(k)) {
    return NAN;
  }
  if (k < minValue() || k > maxValue()) {
    return 0.0;
  }
  return std::exp(lnBinomialCoefficient(populationSuccesses(), k)
      + lnBinomialCoefficient(populationSize() - populationSuccesses(), draws() - k)
      - lnBinomialCoefficient(populationSize(), draws()));
}

double HypergeometricDistribution::cumulativeDistributiveInverseForProbability(double * probability) {
  if (*probability >= 1.0) {
    return maxValue();
  }
  return Distribution::cumulativeDistributiveInverseForProbability(probability);
}

double HypergeometricDistribution::rightIntegralInverseForProbability(double * probability) {
  if (*probability <= 0.0) {
    return maxValue();
  }
  return Distribution::rightIntegralInverseForProbability(probability);
}

}
