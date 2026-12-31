#ifndef PROBABILITE_HYPERGEOMETRIC_DISTRIBUTION_H
#define PROBABILITE_HYPERGEOMETRIC_DISTRIBUTION_H

#include "distribution.h"

namespace Probability {

/* The number of successes in n draws without replacement, from a population of
 * N elements where K are successes. */

class HypergeometricDistribution final : public Distribution {
public:
  HypergeometricDistribution() : m_parameters{50.0, 20.0, 10.0} {}
  I18n::Message title() override { return I18n::Message::HypergeometricDistribution; }
  Type type() const override { return Type::Hypergeometric; }
  bool isContinuous() const override { return false; }
  int numberOfParameter() override { return k_numberOfParameters; }
  double parameterValueAtIndex(int index) override;
  // N has to be set first: the others are reduced if they are greater
  void setParameterAtIndex(float f, int index) override;
  I18n::Message parameterNameAtIndex(int index) override;
  I18n::Message parameterDefinitionAtIndex(int index) override;
  bool authorizedValueAtIndex(float x, int index) const override;
  float xMin() const override;
  float xMax() const override;
  float yMax() const override;
  float evaluateAtAbscissa(float x) const override { return evaluate(x); }
  double cumulativeDistributiveInverseForProbability(double * probability) override;
  double rightIntegralInverseForProbability(double * probability) override;
protected:
  double evaluateAtDiscreteAbscissa(int k) const override { return evaluate(k); }
private:
  static constexpr int k_numberOfParameters = 3;
  double populationSize() const { return m_parameters[0]; }
  double populationSuccesses() const { return m_parameters[1]; }
  double draws() const { return m_parameters[2]; }
  double evaluate(double k) const;
  double minValue() const;
  double maxValue() const;
  double m_parameters[k_numberOfParameters];
};

}

#endif
