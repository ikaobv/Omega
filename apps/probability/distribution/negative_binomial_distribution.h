#ifndef PROBABILITE_NEGATIVE_BINOMIAL_DISTRIBUTION_H
#define PROBABILITE_NEGATIVE_BINOMIAL_DISTRIBUTION_H

#include "two_parameter_distribution.h"

namespace Probability {

/* The number of trials needed to get r successes of probability p. The
 * successes are counted too, so X >= r and r=1 is the geometric distribution. */

class NegativeBinomialDistribution final : public TwoParameterDistribution {
public:
  NegativeBinomialDistribution() : TwoParameterDistribution(3.0f, 0.5f) {}
  I18n::Message title() override { return I18n::Message::NegativeBinomialDistribution; }
  Type type() const override { return Type::NegativeBinomial; }
  bool isContinuous() const override { return false; }
  I18n::Message parameterNameAtIndex(int index) override;
  I18n::Message parameterDefinitionAtIndex(int index) override;
  bool authorizedValueAtIndex(float x, int index) const override;
  float xMin() const override;
  float xMax() const override;
  float yMax() const override;
  float evaluateAtAbscissa(float x) const override { return evaluate(x); }
  double defaultComputedValue() const override { return m_parameter1; }
protected:
  double evaluateAtDiscreteAbscissa(int k) const override { return evaluate(k); }
private:
  double evaluate(double k) const;
  double maxDisplayedValue() const;
};

}

#endif
