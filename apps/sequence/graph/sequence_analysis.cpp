#include "sequence_analysis.h"
#include <algorithm>
#include <cmath>
#include <float.h>

namespace Sequence {

constexpr int SequenceAnalysis::k_maxNumberOfTerms;

SequenceAnalysis::SequenceAnalysis(const double * terms, int numberOfTerms, int firstRank) :
  m_kind(Kind::Unknown),
  m_variation(Variation::Unknown),
  m_limitType(Limit::Unknown),
  m_parameter(NAN),
  m_limit(NAN),
  m_limitError(NAN)
{
  // Some sequences aren't defined at their first ranks, such as 1/n
  constexpr int maxNumberOfSkippedTerms = 10;
  int numberOfSkippedTerms = 0;
  for (int i = 0; i < std::min(maxNumberOfSkippedTerms, numberOfTerms); i++) {
    if (!std::isfinite(terms[i])) {
      numberOfSkippedTerms = i + 1;
    }
  }
  if (numberOfSkippedTerms < std::min(maxNumberOfSkippedTerms, numberOfTerms)) {
    terms += numberOfSkippedTerms;
    numberOfTerms -= numberOfSkippedTerms;
    firstRank += numberOfSkippedTerms;
  }
  // The terms can also become too big
  int numberOfFiniteTerms = 0;
  while (numberOfFiniteTerms < numberOfTerms && std::isfinite(terms[numberOfFiniteTerms])) {
    numberOfFiniteTerms++;
  }
  constexpr int minNumberOfTerms = 4;
  if (numberOfFiniteTerms < minNumberOfTerms) {
    return;
  }
  findKind(terms, numberOfFiniteTerms);
  findVariation(terms, numberOfFiniteTerms);
  if (findLimitOfAffineRecurrence(terms, numberOfFiniteTerms)) {
    return;
  }
  if (numberOfFiniteTerms < numberOfTerms) {
    double last = terms[numberOfFiniteTerms - 1];
    double previous = terms[numberOfFiniteTerms - 2];
    if (std::fabs(last) > 1e30 && std::fabs(last) > std::fabs(previous)) {
      m_limitType = (last > 0.0) != (previous > 0.0) ? Limit::None : (last > 0.0 ? Limit::PlusInfinity : Limit::MinusInfinity);
    }
    return;
  }
  findLimit(terms, numberOfFiniteTerms, firstRank);
}

void SequenceAnalysis::findKind(const double * terms, int numberOfTerms) {
  constexpr double tolerance = 1e-10;
  numberOfTerms = std::min(numberOfTerms, 30);
  double difference = terms[1] - terms[0];
  double ratio = terms[1] / terms[0];
  bool isConstant = true;
  bool isArithmetic = true;
  bool isGeometric = terms[0] != 0.0 && std::isfinite(ratio);
  for (int i = 1; i < numberOfTerms; i++) {
    double scale = std::max(std::fabs(terms[i]), std::fabs(terms[i - 1]));
    isConstant = isConstant && terms[i] == terms[0];
    isArithmetic = isArithmetic && std::fabs(terms[i] - terms[i - 1] - difference) <= tolerance * std::max(scale, std::fabs(difference));
    if (scale > DBL_MIN / DBL_EPSILON) {
      isGeometric = isGeometric && std::fabs(terms[i] - ratio * terms[i - 1]) <= tolerance * std::fabs(terms[i]);
    }
  }
  /* When the terms are close to a limit, their differences are all negligible:
   * the first ones, that aren't, have already been compared. */
  if (isConstant || (isArithmetic && isGeometric)) {
    m_kind = Kind::Constant;
  } else if (isArithmetic) {
    m_kind = Kind::Arithmetic;
    m_parameter = (terms[numberOfTerms - 1] - terms[0]) / (numberOfTerms - 1);
  } else if (isGeometric) {
    m_kind = Kind::Geometric;
    m_parameter = ratio;
  } else {
    m_kind = Kind::Other;
  }
}

static bool isAbove(double a, double b) {
  // Rounding errors are not a variation
  return a - b > 1e-13 * std::max(std::fabs(a), std::fabs(b));
}

void SequenceAnalysis::findVariation(const double * terms, int numberOfTerms) {
  bool increases = false;
  bool decreases = false;
  for (int i = 1; i < numberOfTerms; i++) {
    increases = increases || isAbove(terms[i], terms[i - 1]);
    decreases = decreases || isAbove(terms[i - 1], terms[i]);
  }
  m_variation = increases ? (decreases ? Variation::NotMonotonic : Variation::Increasing) : (decreases ? Variation::Decreasing : Variation::Constant);
}

/* Aitken's delta-squared process, applied to its own results. If the distance
 * to the limit is like 1/n^p, it's a geometric sequence on powers of two, which
 * is what this process handles well. The array is modified. */
static bool extrapolate(double * values, int numberOfValues, double * limit, double * error) {
  *error = INFINITY;
  while (numberOfValues >= 4) {
    for (int i = 0; i < numberOfValues - 2; i++) {
      double d1 = values[i + 1] - values[i];
      double d2 = values[i + 2] - values[i + 1];
      if (std::fabs(d2) <= 1e-14 * std::fabs(values[i + 2])) {
        values[i] = values[i + 2];
      } else {
        // This isn't finite if both differences are the same
        values[i] = values[i + 2] - d2 * d2 / (d2 - d1);
      }
    }
    numberOfValues -= 2;
    double currentError = std::fabs(values[numberOfValues - 1] - values[numberOfValues - 2]);
    if (currentError < *error) {
      *error = currentError;
      *limit = values[numberOfValues - 1];
    }
  }
  return std::isfinite(*error);
}

void SequenceAnalysis::setFiniteLimit(double limit, double error, double scale) {
  // The last changes tend to be smaller than the error
  m_limitType = Limit::Finite;
  m_limitError = std::max(3.0 * error, DBL_EPSILON * std::fabs(limit));
  m_limit = std::fabs(limit) <= std::max(m_limitError, 1e-13 * scale) ? 0.0 : limit;
}

/* If u(n+1)=q*u(n)+r, the differences are a geometric sequence and the limit is
 * known. Arithmetic and geometric sequences are particular cases. */
bool SequenceAnalysis::findLimitOfAffineRecurrence(const double * terms, int numberOfTerms) {
  constexpr int maxSpacing = 10;
  numberOfTerms = std::min(numberOfTerms, 2 * maxSpacing + 1);
  double firstDifference = terms[1] - terms[0];
  double scale = std::max(std::fabs(terms[0]), std::fabs(terms[1]));
  if (numberOfTerms < 6 || std::fabs(firstDifference) <= 1e-7 * scale) {
    return false;
  }
  double q = (terms[2] - terms[1]) / firstDifference;
  if (m_kind == Kind::Arithmetic) {
    q = 1.0;
  } else if (m_kind == Kind::Geometric) {
    q = m_parameter;
  } else {
    for (int i = 2; i < numberOfTerms; i++) {
      double difference = terms[i] - terms[i - 1];
      double previousDifference = terms[i - 1] - terms[i - 2];
      scale = std::max(scale, std::fabs(terms[i]));
      if (std::fabs(difference - q * previousDifference) > 1e-10 * std::fabs(previousDifference) + 8.0 * DBL_EPSILON * (1.0 + std::fabs(q)) * scale) {
        return false;
      }
    }
  }
  constexpr double tolerance = 1e-8;
  if (q >= 1.0 - tolerance) {
    if (q < 1.0 && m_kind != Kind::Arithmetic) {
      return false;
    }
    m_limitType = firstDifference > 0.0 ? Limit::PlusInfinity : Limit::MinusInfinity;
    return true;
  }
  if (q <= -1.0 + tolerance) {
    m_limitType = Limit::None;
    return true;
  }
  if (m_kind == Kind::Geometric) {
    setFiniteLimit(0.0, 0.0, 0.0);
    return true;
  }
  // Terms that are far apart are less sensitive to rounding errors
  double limits[2];
  for (int i = 0; i < 2; i++) {
    int spacing = (numberOfTerms - 1) / 2 - i;
    double d1 = terms[spacing] - terms[0];
    double d2 = terms[2 * spacing] - terms[spacing];
    limits[i] = d2 == d1 ? NAN : terms[2 * spacing] - d2 * d2 / (d2 - d1);
  }
  double error = std::fabs(limits[1] - limits[0]);
  if (!(error <= 1e-4 * std::fabs(firstDifference / (1.0 - q)))) {
    return false;
  }
  setFiniteLimit(limits[0], error, scale);
  return true;
}

static void findBounds(const double * terms, int start, int end, double * min, double * max) {
  *min = INFINITY;
  *max = -INFINITY;
  for (int i = start; i < end; i++) {
    *min = std::min(*min, terms[i]);
    *max = std::max(*max, terms[i]);
  }
}

void SequenceAnalysis::findLimit(const double * terms, int numberOfTerms, int firstRank) {
  double min, max;
  findBounds(terms, 0, numberOfTerms, &min, &max);
  double scale = std::max(std::fabs(min), std::fabs(max));

  // The last terms are the same
  int start = numberOfTerms - numberOfTerms / 4;
  findBounds(terms, start, numberOfTerms, &min, &max);
  double last = terms[numberOfTerms - 1];
  if (m_kind == Kind::Constant || max - min <= 1e-13 * scale) {
    if (numberOfTerms >= 16 || m_kind == Kind::Constant) {
      setFiniteLimit(last, max - min, scale);
    }
    return;
  }

  // The last power of two whose next rank is known
  constexpr int maxNumberOfPowers = 10;
  int numberOfPowers = 0;
  while (numberOfPowers < maxNumberOfPowers && (1 << numberOfPowers) + 1 - firstRank < numberOfTerms) {
    numberOfPowers++;
  }
  constexpr int minNumberOfPowers = 5;
  if (numberOfPowers < minNumberOfPowers) {
    return;
  }
  int octave = 1 << (numberOfPowers - 1); // The rank of the last term used
  int firstPower = 0;
  while ((1 << firstPower) < firstRank) {
    firstPower++;
  }
  if (numberOfPowers - firstPower < minNumberOfPowers) {
    return;
  }
  double values[2][maxNumberOfPowers];
  int numberOfValues = numberOfPowers - firstPower;
  for (int i = 0; i < numberOfValues; i++) {
    int index = (1 << (firstPower + i)) - firstRank;
    values[0][i] = terms[index];
    values[1][i] = terms[index + 1];
  }

  // It goes to infinity if doubling the rank always adds as much, or more
  double d1 = values[0][numberOfValues - 2] - values[0][numberOfValues - 3];
  double d2 = values[0][numberOfValues - 1] - values[0][numberOfValues - 2];
  double lateMin, lateMax, earlyMin, earlyMax;
  findBounds(terms, octave - octave / 8 - firstRank, octave + 1 - firstRank, &lateMin, &lateMax);
  findBounds(terms, octave / 4 - firstRank, octave / 4 + octave / 8 - firstRank, &earlyMin, &earlyMax);
  double d0 = values[0][numberOfValues - 3] - values[0][numberOfValues - 4];
  /* If this ratio is getting smaller, the sequence can still be far from its
   * limit. */
  bool isSteady = std::fabs(d2 * d0) >= 0.97 * d1 * d1;
  if (d1 * d2 > 0.0 && std::fabs(d2) >= 0.98 * std::fabs(d1) && isSteady) {
    if (lateMin > earlyMax) {
      m_limitType = Limit::PlusInfinity;
      return;
    }
    if (lateMax < earlyMin) {
      m_limitType = Limit::MinusInfinity;
      return;
    }
  }

  // It oscillates if the terms go up and down as much as before
  double previousMin, previousMax;
  findBounds(terms, octave / 2 - firstRank, octave + 1 - firstRank, &lateMin, &lateMax);
  findBounds(terms, octave / 4 - firstRank, octave / 2 + 1 - firstRank, &previousMin, &previousMax);
  double shrinking = (lateMax - lateMin) / (previousMax - previousMin);
  bool goesUp = false;
  bool goesDown = false;
  for (int i = octave / 2 + 1 - firstRank; i <= octave - firstRank; i++) {
    goesUp = goesUp || isAbove(terms[i], terms[i - 1]);
    goesDown = goesDown || isAbove(terms[i - 1], terms[i]);
  }
  bool goesUpAndDown = goesUp && goesDown;
  if (goesUpAndDown && shrinking > 0.95) {
    m_limitType = Limit::None;
    return;
  }

  if (!goesUpAndDown && std::fabs(d2) > 0.9 * std::fabs(d1)) {
    // The terms aren't close enough to a limit yet
    return;
  }

  /* Look for the same limit in two different sets of terms. */
  double tolerance = std::max(1e-3 * std::fabs(values[0][numberOfValues - 1]), 0.05 * std::fabs(d2));
  double limits[2], errors[2];
  if (extrapolate(values[0], numberOfValues, limits, errors)
      && extrapolate(values[1], numberOfValues, limits + 1, errors + 1))
  {
    double error = std::max(std::fabs(limits[1] - limits[0]), std::min(errors[0], errors[1]));
    if (error <= tolerance) {
      setFiniteLimit(errors[0] <= errors[1] ? limits[0] : limits[1], error, scale);
      return;
    }
  }
  if (goesUpAndDown && shrinking < 0.8) {
    // The limit is between the last terms
    setFiniteLimit(lateMin / 2.0 + lateMax / 2.0, lateMax - lateMin, scale);
  }
}

}
