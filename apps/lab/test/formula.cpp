#include <quiz.h>
#include <poincare/test/helper.h>
#include "../formula.h"
#include <apps/shared/global_context.h>
#include <cmath>

using namespace Poincare;
using namespace Shared;

namespace Lab {

static void assert_formula_is(const char * text, float x, float y, float z, float expected) {
  GlobalContext context;
  Formula formula;
  quiz_assert_print_if_failure(formula.parse(text, "xyz", &context), text);
  float values[] = {x, y, z};
  float result = formula.evaluate(values);
  quiz_assert_print_if_failure(std::fabs(result - expected) <= 1e-5f * (1.0f + std::fabs(expected)), text);
}

static void assert_formula_is_refused(const char * text, const char * variables = "xy") {
  GlobalContext context;
  Formula formula;
  quiz_assert_print_if_failure(!formula.parse(text, variables, &context) && !formula.isDefined(), text);
}

QUIZ_CASE(lab_formula_real) {
  assert_formula_is("1+2", 0.0f, 0.0f, 0.0f, 3.0f);
  assert_formula_is("x-y-z", 5.0f, 2.0f, 1.0f, 2.0f);
  assert_formula_is("x/y/z", 12.0f, 3.0f, 2.0f, 2.0f);
  assert_formula_is("-x^2", 3.0f, 0.0f, 0.0f, -9.0f);
  assert_formula_is("x^(-2)", 2.0f, 0.0f, 0.0f, 0.25f);
  assert_formula_is("x^y", 2.0f, 0.5f, 0.0f, 1.41421356f);
  assert_formula_is("ℯ^(-x^2-y^2)", 1.0f, 0.0f, 0.0f, 0.36787944f);
  assert_formula_is("sin(π/2)×x", 7.0f, 0.0f, 0.0f, 7.0f);
  assert_formula_is("√(abs(x))", -9.0f, 0.0f, 0.0f, 3.0f);
  assert_formula_is("ln(x)+atan(y)", 1.0f, 1.0f, 0.0f, 0.78539816f);
  // Names made of several variables are products
  assert_formula_is("xy", 3.0f, 4.0f, 0.0f, 12.0f);
  assert_formula_is("2xyz", 3.0f, 4.0f, 5.0f, 120.0f);
  assert_formula_is("x(y+1)", 3.0f, 4.0f, 0.0f, 15.0f);
  assert_formula_is("cosh(x)^2-sinh(x)^2", 0.7f, 0.0f, 0.0f, 1.0f);
}

QUIZ_CASE(lab_formula_refused) {
  assert_formula_is_refused("x+");
  assert_formula_is_refused("z");
  assert_formula_is_refused("x+w");
  assert_formula_is_refused("[[x]]");
  assert_formula_is_refused("random()");
  assert_formula_is_refused("");
}

QUIZ_CASE(lab_formula_complex) {
  GlobalContext context;
  Formula formula;
  quiz_assert(formula.parse("z^2+𝐢", "z", &context));
  std::complex<float> w = formula.evaluate(std::complex<float>(1.0f, 2.0f));
  quiz_assert(std::abs(w - std::complex<float>(-3.0f, 5.0f)) < 1e-5f);
  quiz_assert(formula.parse("ℯ^(z)", "z", &context));
  w = formula.evaluate(std::complex<float>(0.0f, 3.14159265f));
  quiz_assert(std::abs(w - std::complex<float>(-1.0f, 0.0f)) < 1e-5f);
  quiz_assert(formula.parse("√(z)", "z", &context));
  w = formula.evaluate(std::complex<float>(-4.0f, 0.0f));
  quiz_assert(std::abs(w - std::complex<float>(0.0f, 2.0f)) < 1e-5f);
}

}
