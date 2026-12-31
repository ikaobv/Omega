#ifndef PROBABILITY_INFERENCE_H
#define PROBABILITY_INFERENCE_H

#include <stdint.h>

namespace Probability {

// What P(X>=x) and the quantiles are for the distributions of the tests
namespace InferenceDistribution {

double NormalUpperTail(double z);
double StudentUpperTail(double t, double degreesOfFreedom);
double ChiSquaredUpperTail(double x, double degreesOfFreedom);
// The value that is exceeded with this probability, which is less than 0.5
double NormalCriticalValue(double probability);
double StudentCriticalValue(double probability, double degreesOfFreedom);

}

/* Hypothesis tests and confidence intervals. It holds the data of all of them,
 * so that the user finds it again. */

class Inference {
public:
  enum class Test : uint8_t {
    MeanZ,
    MeanT,
    TwoMeansZ,
    TwoMeansT,
    Proportion,
    TwoProportions,
    GoodnessOfFit,
    Independence
  };
  static constexpr int k_numberOfTests = 8;

  // The parameter is different from what H0 says, less or greater
  enum class Alternative : uint8_t {
    Different,
    Less,
    Greater
  };
  static constexpr int k_numberOfAlternatives = 3;

  enum class Parameter : uint8_t {
    // Of the first sample, then of the second one
    Mean1,
    Mean2,
    Sigma1,
    Sigma2,
    S1,
    S2,
    N1,
    N2,
    Successes1,
    Successes2,
    // According to H0
    Mean0,
    Proportion0,
    Significance
  };
  static constexpr int k_numberOfParameters = 13;

  struct Result {
    double statistic;
    double degreesOfFreedom; // NAN if the distribution is normal
    double pValue;
    // NAN if there is no interval
    double estimate;
    double lowerBound;
    double upperBound;
    bool isApproximationPoor;
  };

  enum class TableStatus {
    Valid,
    Incomplete,
    DifferentTotals // Only for the goodness of fit
  };

  static constexpr int k_maxNumberOfRows = 8;
  static constexpr int k_maxNumberOfColumns = 5;

  Inference();
  Test test() const { return m_test; }
  void setTest(Test test) { m_test = test; }
  bool usesTable() const { return m_test == Test::GoodnessOfFit || m_test == Test::Independence; }

  double parameter(Parameter p) const { return m_parameters[static_cast<int>(p)]; }
  // Return false if the value is forbidden
  bool setParameter(Parameter p, double value);
  Alternative alternative() const { return m_alternative; }
  void setAlternative(Alternative alternative) { m_alternative = alternative; }

  /* The series of the Statistics app that the sample comes from, -1 if the user
   * typed its values */
  int series(int sample) const { return m_series[sample]; }
  void setSeries(int sample, int series) { m_series[sample] = series; }

  /* The table of the current test. Empty cells are NAN. The columns of the
   * goodness of fit are the observed counts and the expected ones. */
  int numberOfTableColumns() const { return m_test == Test::GoodnessOfFit ? 2 : k_maxNumberOfColumns; }
  double tableValue(int row, int column) const { return m_tables[m_test == Test::Independence][row][column]; }
  bool setTableValue(int row, int column, double value);
  void clearTableValue(int row, int column);
  TableStatus tableStatus(int * numberOfRows, int * numberOfColumns) const;

  // The table has to be valid. The statistic is NAN if it's undefined.
  Result compute() const;
private:
  void computeTable(Result * result) const;
  double m_parameters[k_numberOfParameters];
  double m_tables[2][k_maxNumberOfRows][k_maxNumberOfColumns];
  int m_series[2];
  Test m_test;
  Alternative m_alternative;
};

}

#endif
