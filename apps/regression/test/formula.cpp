#include <quiz.h>
#include <apps/shared/global_context.h>
#include <apps/shared/poincare_helpers.h>
#include "../formula.h"
#include "../store.h"
#include <poincare/helpers.h>
#include <poincare/test/helper.h>
#include <poincare/undefined.h>
#include <cmath>
#include <string.h>

using namespace Poincare;

namespace Regression {

static void assert_formula_is(Model::Type type, const double * coefficients, const char * formula) {
  char buffer[200];
  quiz_assert(RegressionFormula(type, coefficients, buffer, sizeof(buffer)));
  quiz_assert(strcmp(buffer, formula) == 0);
  // The formula has the values of the model, which uses the angle unit of the preferences
  Store store;
  store.setSeriesRegressionType(0, type);
  Shared::GlobalContext context;
  Expression e = Expression::Parse(buffer, &context, false);
  quiz_assert(!e.isUninitialized());
  double c[Model::k_maxNumberOfCoefficients];
  int numberOfCoefficients = store.modelForSeries(0)->numberOfCoefficients();
  memcpy(c, coefficients, numberOfCoefficients * sizeof(double));
  for (double x : {0.5, 1.0, 3.0}) {
    double value = e.approximateWithValueForSymbol("x", x, &context, Preferences::ComplexFormat::Real, Preferences::sharedPreferences()->angleUnit());
    quiz_assert(IsApproximatelyEqual(value, store.modelForSeries(0)->evaluate(c, x), 1e-9, 1.0));
  }
}

QUIZ_CASE(regression_formula) {
  constexpr double c1[] = {1.8, -0.2, 3.0, -4.0, 5.0};
  assert_formula_is(Model::Type::Linear, c1, "1.8×x-0.2");
  assert_formula_is(Model::Type::Proportional, c1, "1.8×x");
  assert_formula_is(Model::Type::Quadratic, c1, "1.8×x^2-0.2×x+3");
  assert_formula_is(Model::Type::Cubic, c1, "1.8×x^3-0.2×x^2+3×x-4");
  assert_formula_is(Model::Type::Quartic, c1, "1.8×x^4-0.2×x^3+3×x^2-4×x+5");
  assert_formula_is(Model::Type::Logarithmic, c1, "1.8×ln(x)-0.2");
  assert_formula_is(Model::Type::Exponential, c1, "1.8×ℯ^(-0.2×x)");
  assert_formula_is(Model::Type::Power, c1, "1.8×x^(-0.2)");
  assert_formula_is(Model::Type::Trigonometric, c1, "1.8×sin(-0.2×x+3)-4");
  assert_formula_is(Model::Type::Logistic, c1, "3/(1+1.8×ℯ^(0.2×x))");
  // Terms equal to 0
  constexpr double c2[] = {0.0, -2.0, 0.0};
  assert_formula_is(Model::Type::Quadratic, c2, "-2×x");
  constexpr double c3[] = {0.0, 0.0};
  assert_formula_is(Model::Type::Linear, c3, "0");
}

QUIZ_CASE(regression_formula_errors) {
  char buffer[200];
  constexpr double undefined[] = {1.0, NAN};
  quiz_assert(!RegressionFormula(Model::Type::Linear, undefined, buffer, sizeof(buffer)));
  constexpr double coefficients[] = {1.8, -0.2};
  quiz_assert(!RegressionFormula(Model::Type::Linear, coefficients, buffer, 5));
}

QUIZ_CASE(regression_compare_models) {
  Store store;
  Shared::GlobalContext context;
  constexpr double x[] = {1.0, 2.0, 3.0, 4.0};
  constexpr double y[] = {1.0, 4.0, 9.0, 16.0};
  for (int i = 0; i < 4; i++) {
    store.set(x[i], 0, 0, i);
    store.set(y[i], 0, 1, i);
  }
  store.setSeriesRegressionType(0, Model::Type::Linear);
  // y = 5x - 5: the squared residuals add up to 4 and the deviations to 129
  quiz_assert(IsApproximatelyEqual(store.determinationCoefficientWithModel(0, Model::Type::Linear, &context), 125.0 / 129.0, 1e-9, 1.0));
  quiz_assert(IsApproximatelyEqual(store.determinationCoefficientWithModel(0, Model::Type::Quadratic, &context), 1.0, 1e-9, 1.0));
  quiz_assert(IsApproximatelyEqual(store.determinationCoefficientWithModel(0, Model::Type::Power, &context), 1.0, 1e-9, 1.0));
  // Five coefficients and four points
  quiz_assert(std::isnan(store.determinationCoefficientWithModel(0, Model::Type::Quartic, &context)));
  // The model chosen for the series and its coefficients are still there
  quiz_assert(store.seriesRegressionType(0) == Model::Type::Linear);
  double * coefficients = store.coefficientsForSeries(0, &context);
  quiz_assert(IsApproximatelyEqual(coefficients[0], 5.0, 1e-9, 1.0) && IsApproximatelyEqual(coefficients[1], -5.0, 1e-9, 1.0));
}

}
