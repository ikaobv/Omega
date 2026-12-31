#include <quiz.h>
#include "../inference/inference.h"
#include <cmath>

using namespace Probability;

static void assert_close(double value, double expected, double precision = 1e-10) {
  quiz_assert(std::fabs(value - expected) <= precision * std::fabs(expected));
}

QUIZ_CASE(inference_distributions) {
  using namespace InferenceDistribution;
  assert_close(NormalUpperTail(1.96), 0.024997895148220435);
  assert_close(NormalUpperTail(30.0), 4.906713927148187e-198);
  assert_close(NormalUpperTail(-3.0), 0.9986501019683699);
  assert_close(StudentUpperTail(2.0, 1.0), 0.14758361765043326);
  assert_close(StudentUpperTail(2.0, 9.0), 0.03827641188535047);
  assert_close(StudentUpperTail(15.0, 200.0), 7.082249639357e-35);
  quiz_assert(StudentUpperTail(0.0, 5.0) == 0.5);
  assert_close(ChiSquaredUpperTail(3.5, 5.0), 0.6233876277495822);
  quiz_assert(ChiSquaredUpperTail(0.0, 5.0) == 1.0);
  assert_close(NormalCriticalValue(0.025), 1.959963984540054);
  assert_close(StudentCriticalValue(0.025, 9.0), 2.2621571627409915);
}

static void setSamples(Inference * inference) {
  typedef Inference::Parameter Parameter;
  constexpr Parameter parameters[] = {Parameter::Mean1, Parameter::Mean2, Parameter::Sigma1, Parameter::Sigma2, Parameter::S1, Parameter::S2, Parameter::N1, Parameter::N2, Parameter::Successes1, Parameter::Successes2, Parameter::Mean0};
  constexpr double values[] = {52.3, 49.1, 6.0, 5.0, 6.4, 4.2, 25.0, 18.0, 17.0, 8.0, 50.0};
  for (size_t i = 0; i < sizeof(values) / sizeof(double); i++) {
    bool success = inference->setParameter(parameters[i], values[i]);
    quiz_assert(success);
  }
}

static void assert_test(Inference::Test test, double statistic, double pValue, double lowerBound, double upperBound) {
  Inference inference;
  setSamples(&inference);
  inference.setTest(test);
  Inference::Result result = inference.compute();
  assert_close(result.statistic, statistic);
  assert_close(result.pValue, pValue);
  assert_close(result.lowerBound, lowerBound);
  assert_close(result.upperBound, upperBound);
  // The sum of both one-sided p-values is 1
  inference.setAlternative(Inference::Alternative::Less);
  double less = inference.compute().pValue;
  inference.setAlternative(Inference::Alternative::Greater);
  double greater = inference.compute().pValue;
  assert_close(greater, pValue / 2.0);
  assert_close(less + greater, 1.0);
}

QUIZ_CASE(inference_tests) {
  typedef Inference::Test Test;
  assert_test(Test::MeanZ, 1.9166666666666665, 0.05528029258602081, 49.94804321855193, 54.651956781448064);
  assert_test(Test::MeanT, 1.796875, 0.08495294041965125, 49.658209841116125, 54.94179015888387);
  assert_test(Test::Proportion, 1.8, 0.07186063822585143, 0.4971447086482821, 0.862855291351718);
  assert_test(Test::TwoProportions, 1.5446410746133605, 0.12243310515544858, -0.05792522056524957, 0.5290363316763609);
  // Welch's test
  assert_test(Test::TwoMeansT, 1.977570532836542, 2.0 * 0.02738582326010966, -0.06858052662290337, 6.468580526622895);
}

QUIZ_CASE(inference_undefined) {
  typedef Inference::Parameter Parameter;
  Inference inference;
  inference.setTest(Inference::Test::MeanT);
  quiz_assert(!inference.setParameter(Parameter::N1, 2.5));
  quiz_assert(!inference.setParameter(Parameter::Sigma1, 0.0));
  quiz_assert(!inference.setParameter(Parameter::Significance, 0.0));
  inference.setParameter(Parameter::N1, 1.0);
  quiz_assert(std::isnan(inference.compute().statistic));
  inference.setTest(Inference::Test::Proportion);
  inference.setParameter(Parameter::N1, 10.0);
  inference.setParameter(Parameter::Successes1, 11.0);
  quiz_assert(std::isnan(inference.compute().statistic));
  inference.setParameter(Parameter::Successes1, 10.0);
  Inference::Result result = inference.compute();
  quiz_assert(result.isApproximationPoor && result.estimate == 1.0 && !std::isnan(result.pValue));
}

QUIZ_CASE(inference_tables) {
  Inference inference;
  int rows, columns;
  inference.setTest(Inference::Test::GoodnessOfFit);
  quiz_assert(inference.tableStatus(&rows, &columns) == Inference::TableStatus::Incomplete);
  constexpr double observed[] = {16.0, 18.0, 16.0, 14.0, 12.0, 12.0};
  constexpr double expected[] = {16.0, 16.0, 16.0, 16.0, 16.0, 8.0};
  for (int i = 0; i < 6; i++) {
    inference.setTableValue(i, 0, observed[i]);
    inference.setTableValue(i, 1, expected[i]);
  }
  quiz_assert(!inference.setTableValue(6, 1, 0.0));
  quiz_assert(inference.tableStatus(&rows, &columns) == Inference::TableStatus::Valid && rows == 6);
  Inference::Result result = inference.compute();
  assert_close(result.statistic, 3.5);
  assert_close(result.pValue, 0.6233876277495822);
  quiz_assert(result.degreesOfFreedom == 5.0 && !result.isApproximationPoor);
  inference.setTableValue(0, 0, 20.0);
  quiz_assert(inference.tableStatus(&rows, &columns) == Inference::TableStatus::DifferentTotals);
  inference.clearTableValue(2, 1);
  quiz_assert(inference.tableStatus(&rows, &columns) == Inference::TableStatus::Incomplete);

  inference.setTest(Inference::Test::Independence);
  constexpr double table[2][3] = {{10.0, 20.0, 30.0}, {6.0, 9.0, 17.0}};
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 3; j++) {
      inference.setTableValue(i, j, table[i][j]);
    }
  }
  quiz_assert(inference.tableStatus(&rows, &columns) == Inference::TableStatus::Valid && rows == 2 && columns == 3);
  result = inference.compute();
  assert_close(result.statistic, 0.27157465150403504);
  assert_close(result.pValue, 0.873028283380073);
  quiz_assert(result.degreesOfFreedom == 2.0);
  inference.setTableValue(4, 0, 1.0);
  quiz_assert(inference.tableStatus(&rows, &columns) == Inference::TableStatus::Incomplete);
}
