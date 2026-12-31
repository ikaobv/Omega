#include "inference.h"
#include <algorithm>
#include <assert.h>
#include <cmath>
#include <float.h>

namespace Probability {

namespace InferenceDistribution {

/* These functions are precise for the small probabilities of the tails, unlike
 * one minus the cumulative distributive functions. */

static double notNull(double x) {
  return std::fabs(x) < DBL_MIN ? DBL_MIN : x;
}

double NormalUpperTail(double z) {
  return 0.5 * std::erfc(z / std::sqrt(2.0));
}

// The continued fraction of the incomplete beta function, with Lentz's method
static double betaContinuedFraction(double a, double b, double x) {
  constexpr int maxNumberOfIterations = 10000;
  double c = 1.0;
  double d = 1.0 / notNull(1.0 - (a + b) * x / (a + 1.0));
  double result = d;
  for (int m = 1; m < maxNumberOfIterations; m++) {
    double numerator = m * (b - m) * x / ((a + 2 * m - 1.0) * (a + 2 * m));
    d = 1.0 / notNull(1.0 + numerator * d);
    c = notNull(1.0 + numerator / c);
    result *= c * d;
    numerator = -(a + m) * (a + b + m) * x / ((a + 2 * m) * (a + 2 * m + 1.0));
    d = 1.0 / notNull(1.0 + numerator * d);
    c = notNull(1.0 + numerator / c);
    result *= c * d;
    if (std::fabs(c * d - 1.0) < 2.0 * DBL_EPSILON) {
      break;
    }
  }
  return result;
}

double StudentUpperTail(double t, double degreesOfFreedom) {
  if (std::isnan(t)) {
    return NAN;
  }
  if (std::isinf(t)) {
    return t > 0.0 ? 0.0 : 1.0;
  }
  if (t == 0.0) {
    return 0.5;
  }
  /* Half of the regularized incomplete beta function I(x, a, 1/2), where
   * x=k/(k+t^2) and a=k/2. Poincare's one is only precise to 1e-8. */
  double a = degreesOfFreedom / 2.0;
  double b = 0.5;
  double ratio = t * t / degreesOfFreedom;
  double x = 1.0 / (1.0 + ratio);
  double y = ratio / (1.0 + ratio);
  double factor = std::exp(std::lgamma(a + b) - std::lgamma(a) - std::lgamma(b) - a * std::log1p(ratio) + b * std::log(y));
  double tail = 0.5 * (x < (a + 1.0) / (a + b + 2.0) ? factor * betaContinuedFraction(a, b, x) / a : 1.0 - factor * betaContinuedFraction(b, a, y) / b);
  return t > 0.0 ? tail : 1.0 - tail;
}

double ChiSquaredUpperTail(double x, double degreesOfFreedom) {
  if (std::isnan(x)) {
    return NAN;
  }
  if (x <= 0.0) {
    return 1.0;
  }
  if (std::isinf(x)) {
    return 0.0;
  }
  // The regularized incomplete gamma functions
  constexpr int maxNumberOfIterations = 10000;
  double s = degreesOfFreedom / 2.0;
  x /= 2.0;
  double factor = std::exp(s * std::log(x) - x - std::lgamma(s));
  if (x < s + 1.0) {
    // The series of the lower one
    double term = 1.0 / s;
    double sum = term;
    for (int i = 1; i < maxNumberOfIterations && term > DBL_EPSILON * sum; i++) {
      term *= x / (s + i);
      sum += term;
    }
    return 1.0 - factor * sum;
  }
  // The continued fraction of the upper one, with Lentz's method
  double b = x + 1.0 - s;
  double c = 1.0 / DBL_MIN;
  double d = 1.0 / b;
  double result = d;
  for (int i = 1; i < maxNumberOfIterations; i++) {
    double a = -i * (i - s);
    b += 2.0;
    d = 1.0 / notNull(a * d + b);
    c = notNull(b + a / c);
    double delta = c * d;
    result *= delta;
    if (std::fabs(delta - 1.0) < DBL_EPSILON) {
      break;
    }
  }
  return factor * result;
}

static double criticalValue(double probability, double degreesOfFreedom) {
  assert(probability > 0.0 && probability < 0.5);
  bool isNormal = std::isnan(degreesOfFreedom);
  double min = 0.0;
  double max = 1.0;
  while (max < 1e100 && (isNormal ? NormalUpperTail(max) : StudentUpperTail(max, degreesOfFreedom)) > probability) {
    min = max;
    max *= 2.0;
  }
  for (int i = 0; i < 100 && max - min > DBL_EPSILON * max; i++) {
    double middle = (min + max) / 2.0;
    double tail = isNormal ? NormalUpperTail(middle) : StudentUpperTail(middle, degreesOfFreedom);
    if (tail > probability) {
      min = middle;
    } else {
      max = middle;
    }
  }
  return (min + max) / 2.0;
}

double NormalCriticalValue(double probability) {
  return criticalValue(probability, NAN);
}

double StudentCriticalValue(double probability, double degreesOfFreedom) {
  return criticalValue(probability, degreesOfFreedom);
}

}

using namespace InferenceDistribution;

Inference::Inference() :
  m_parameters{0.0, 0.0, 1.0, 1.0, 1.0, 1.0, 30.0, 30.0, 15.0, 15.0, 0.0, 0.5, 0.05},
  m_series{-1, -1},
  m_test(Test::MeanZ),
  m_alternative(Alternative::Different)
{
  for (double (&table)[k_maxNumberOfRows][k_maxNumberOfColumns] : m_tables) {
    for (double (&row)[k_maxNumberOfColumns] : table) {
      std::fill(row, row + k_maxNumberOfColumns, NAN);
    }
  }
}

static bool isCount(double value) {
  return value >= 0.0 && value == std::floor(value) && value <= 1e9;
}

bool Inference::setParameter(Parameter p, double value) {
  switch (p) {
    case Parameter::Sigma1:
    case Parameter::Sigma2:
      if (!(value > 0.0)) {
        return false;
      }
      break;
    case Parameter::S1:
    case Parameter::S2:
      if (!(value >= 0.0)) {
        return false;
      }
      break;
    case Parameter::N1:
    case Parameter::N2:
      if (!isCount(value) || value < 1.0) {
        return false;
      }
      break;
    case Parameter::Successes1:
    case Parameter::Successes2:
      if (!isCount(value)) {
        return false;
      }
      break;
    case Parameter::Proportion0:
      if (!(value > 0.0 && value < 1.0)) {
        return false;
      }
      break;
    case Parameter::Significance:
      if (!(value >= 1e-10 && value <= 0.5)) {
        return false;
      }
      break;
    default:
      break;
  }
  m_parameters[static_cast<int>(p)] = value;
  return true;
}

bool Inference::setTableValue(int row, int column, double value) {
  assert(row >= 0 && row < k_maxNumberOfRows && column >= 0 && column < numberOfTableColumns());
  // Nothing can be expected 0 times
  bool isExpected = m_test == Test::GoodnessOfFit && column == 1;
  if (!(isExpected ? value > 0.0 : value >= 0.0)) {
    return false;
  }
  m_tables[m_test == Test::Independence][row][column] = value;
  return true;
}

void Inference::clearTableValue(int row, int column) {
  m_tables[m_test == Test::Independence][row][column] = NAN;
}

Inference::TableStatus Inference::tableStatus(int * numberOfRows, int * numberOfColumns) const {
  assert(usesTable());
  int rows = 0;
  while (rows < k_maxNumberOfRows && !std::isnan(tableValue(rows, 0))) {
    rows++;
  }
  int columns = 0;
  while (columns < numberOfTableColumns() && !std::isnan(tableValue(0, columns))) {
    columns++;
  }
  *numberOfRows = rows;
  *numberOfColumns = columns;
  if (rows < 2 || columns < 2) {
    return TableStatus::Incomplete;
  }
  for (int i = 0; i < k_maxNumberOfRows; i++) {
    for (int j = 0; j < numberOfTableColumns(); j++) {
      if (std::isnan(tableValue(i, j)) == (i < rows && j < columns)) {
        return TableStatus::Incomplete;
      }
    }
  }
  if (m_test == Test::GoodnessOfFit) {
    double observed = 0.0;
    double expected = 0.0;
    for (int i = 0; i < rows; i++) {
      observed += tableValue(i, 0);
      expected += tableValue(i, 1);
    }
    // The expected counts can be rounded
    if (std::fabs(observed - expected) > 1e-3 * expected) {
      return TableStatus::DifferentTotals;
    }
  }
  return TableStatus::Valid;
}

void Inference::computeTable(Result * result) const {
  int rows, columns;
  TableStatus status = tableStatus(&rows, &columns);
  assert(status == TableStatus::Valid);
  (void) status;
  constexpr double minExpected = 5.0;
  bool isIndependence = m_test == Test::Independence;
  double rowTotals[k_maxNumberOfRows] = {};
  double columnTotals[k_maxNumberOfColumns] = {};
  double total = 0.0;
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < columns; j++) {
      rowTotals[i] += tableValue(i, j);
      columnTotals[j] += tableValue(i, j);
      total += tableValue(i, j);
    }
  }
  result->statistic = 0.0;
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < (isIndependence ? columns : 1); j++) {
      // It's undefined if a whole row or column is null
      double expected = isIndependence ? rowTotals[i] * columnTotals[j] / total : tableValue(i, 1);
      double difference = tableValue(i, j) - expected;
      result->statistic += difference * difference / expected;
      result->isApproximationPoor = result->isApproximationPoor || expected < minExpected;
    }
  }
  result->degreesOfFreedom = (rows - 1) * (isIndependence ? columns - 1 : 1);
  result->pValue = ChiSquaredUpperTail(result->statistic, result->degreesOfFreedom);
}

Inference::Result Inference::compute() const {
  Result result = {NAN, NAN, NAN, NAN, NAN, NAN, false};
  if (usesTable()) {
    computeTable(&result);
    return result;
  }
  double n1 = parameter(Parameter::N1);
  double n2 = parameter(Parameter::N2);
  double p1 = parameter(Parameter::Successes1) / n1;
  double p2 = parameter(Parameter::Successes2) / n2;
  double hypothesis = 0.0; // The difference is null
  // The standard errors for the interval, and if H0 is true
  double error = NAN;
  double errorUnderHypothesis = NAN;
  constexpr double minCount = 5.0;
  switch (m_test) {
    case Test::MeanZ:
    case Test::MeanT:
    {
      double deviation = parameter(m_test == Test::MeanZ ? Parameter::Sigma1 : Parameter::S1);
      result.estimate = parameter(Parameter::Mean1);
      hypothesis = parameter(Parameter::Mean0);
      error = deviation / std::sqrt(n1);
      if (m_test == Test::MeanT) {
        result.degreesOfFreedom = n1 - 1.0;
      }
      break;
    }
    case Test::TwoMeansZ:
    case Test::TwoMeansT:
    {
      bool isNormal = m_test == Test::TwoMeansZ;
      double s1 = parameter(isNormal ? Parameter::Sigma1 : Parameter::S1);
      double s2 = parameter(isNormal ? Parameter::Sigma2 : Parameter::S2);
      double variance1 = s1 * s1 / n1;
      double variance2 = s2 * s2 / n2;
      result.estimate = parameter(Parameter::Mean1) - parameter(Parameter::Mean2);
      error = std::sqrt(variance1 + variance2);
      if (!isNormal) {
        // Welch-Satterthwaite equation
        double sum = variance1 + variance2;
        result.degreesOfFreedom = sum * sum / (variance1 * variance1 / (n1 - 1.0) + variance2 * variance2 / (n2 - 1.0));
        if (n1 < 2.0 || n2 < 2.0) {
          result.degreesOfFreedom = 0.0;
        }
      }
      break;
    }
    case Test::Proportion:
      result.estimate = p1;
      hypothesis = parameter(Parameter::Proportion0);
      error = std::sqrt(p1 * (1.0 - p1) / n1);
      errorUnderHypothesis = std::sqrt(hypothesis * (1.0 - hypothesis) / n1);
      result.isApproximationPoor = n1 * std::min(hypothesis, 1.0 - hypothesis) < minCount || n1 * std::min(p1, 1.0 - p1) < minCount;
      break;
    default:
    {
      assert(m_test == Test::TwoProportions);
      double p = (parameter(Parameter::Successes1) + parameter(Parameter::Successes2)) / (n1 + n2);
      result.estimate = p1 - p2;
      error = std::sqrt(p1 * (1.0 - p1) / n1 + p2 * (1.0 - p2) / n2);
      errorUnderHypothesis = std::sqrt(p * (1.0 - p) * (1.0 / n1 + 1.0 / n2));
      result.isApproximationPoor = std::min(n1 * std::min(p1, 1.0 - p1), n2 * std::min(p2, 1.0 - p2)) < minCount;
    }
  }
  if (std::isnan(errorUnderHypothesis)) {
    errorUnderHypothesis = error;
  }
  bool isNormal = std::isnan(result.degreesOfFreedom);
  bool usesProportions = m_test == Test::Proportion || m_test == Test::TwoProportions;
  if (usesProportions && (p1 > 1.0 || (m_test == Test::TwoProportions && p2 > 1.0))) {
    // There can't be more successes than elements
    return result;
  }
  if (errorUnderHypothesis == 0.0 || (error == 0.0 && !usesProportions) || (!isNormal && !(result.degreesOfFreedom > 0.0))) {
    // All the elements are the same, or there aren't enough
    return result;
  }
  double t = (result.estimate - hypothesis) / errorUnderHypothesis;
  result.statistic = t;
  double tail = m_alternative == Alternative::Greater ? t : (m_alternative == Alternative::Less ? -t : std::fabs(t));
  result.pValue = isNormal ? NormalUpperTail(tail) : StudentUpperTail(tail, result.degreesOfFreedom);
  if (m_alternative == Alternative::Different) {
    result.pValue *= 2.0;
  }
  double halfSignificance = parameter(Parameter::Significance) / 2.0;
  double margin = error * (isNormal ? NormalCriticalValue(halfSignificance) : StudentCriticalValue(halfSignificance, result.degreesOfFreedom));
  result.lowerBound = result.estimate - margin;
  result.upperBound = result.estimate + margin;
  return result;
}

}
