#include <quiz.h>
#include <poincare/test/helper.h>
#include <apps/shared/global_context.h>
#include <poincare/serialization_helper.h>
#include <cmath>
#include <string.h>
#include "../latex.h"

using namespace Poincare;

namespace QR {

static constexpr int k_size = 220;

static void convert(const char * latex, LatexTarget target, char * buffer) {
  char command[40];
  I18n::Message error = ConvertLatex(latex, target, buffer, k_size, command, sizeof(command));
  quiz_assert_print_if_failure(error == I18n::Message::Default, latex);
  // Displayed the same way, but easier to write here
  SerializationHelper::ReplaceSystemParenthesesByUserParentheses(buffer);
}

static void assert_converts_to(const char * latex, const char * calculator, const char * python = nullptr) {
  char buffer[k_size];
  convert(latex, LatexTarget::Calculator, buffer);
  if (strcmp(buffer, calculator) != 0) {
    quiz_print(buffer);
  }
  quiz_assert_print_if_failure(strcmp(buffer, calculator) == 0, latex);
  quiz_assert_print_if_failure(!Expression::Parse(buffer, nullptr).isUninitialized(), latex);
  if (python != nullptr) {
    convert(latex, LatexTarget::Python, buffer);
    if (strcmp(buffer, python) != 0) {
      quiz_print(buffer);
    }
    quiz_assert_print_if_failure(strcmp(buffer, python) == 0, latex);
  }
}

static void assert_value_is(const char * latex, double value) {
  char buffer[k_size];
  // With the parentheses of the layouts, as it's typed
  quiz_assert_print_if_failure(ConvertLatex(latex, LatexTarget::Calculator, buffer, k_size) == I18n::Message::Default, latex);
  Shared::GlobalContext context;
  double result = Expression::ApproximateToScalar<double>(buffer, &context, Preferences::ComplexFormat::Real, Preferences::AngleUnit::Radian, Preferences::UnitFormat::Metric);
  quiz_assert_print_if_failure(std::fabs(result - value) <= 1e-9 * (1.0 + std::fabs(value)), latex);
}

static void assert_is_refused(const char * latex, I18n::Message expected = I18n::Message::QRUnknownCommand, const char * expectedCommand = nullptr, LatexTarget target = LatexTarget::Calculator) {
  char buffer[k_size];
  char command[40];
  I18n::Message error = ConvertLatex(latex, target, buffer, k_size, command, sizeof(command));
  quiz_assert_print_if_failure(error == expected && buffer[0] == 0, latex);
  if (expectedCommand != nullptr) {
    quiz_assert_print_if_failure(strcmp(command, expectedCommand) == 0, latex);
  }
}

QUIZ_CASE(qr_latex_arithmetic) {
  assert_converts_to("1+2", "1+2", "1+2");
  assert_converts_to("2x+1", "2x+1", "2*x+1");
  assert_converts_to("xy", "x×y", "x*y");
  assert_converts_to("2\\cdot 3", "2×3", "2*3");
  assert_converts_to("a \\times b", "a×b", "a*b");
  assert_converts_to("-x^2", "-x^2", "-x**2");
  assert_converts_to("3{,}14r", "3.14r", "3.14*r");
  assert_converts_to("2\\cdot -3", "2×(-3)", "2*(-3)");
  assert_converts_to("(a+b)(a-b)", "(a+b)×(a-b)", "(a+b)*(a-b)");
  assert_converts_to("x(x+1)", "x×(x+1)", "x*(x+1)");
  assert_converts_to("{a+b}^2", "(a+b)^2", "(a+b)**2");
  assert_converts_to("x^{n+1}", "x^(n+1)", "x**(n+1)");
  assert_converts_to("x^{-1}", "x^(-1)", "x**(-1)");
  assert_converts_to("x^23", "x^2×3", "x**2*3");
  assert_converts_to("5!", "5!", "factorial(5)");
  assert_value_is("1-2-3", -4);
  assert_value_is("2^{3^2}", 512);
  assert_value_is("-3^2", -9);
}

QUIZ_CASE(qr_latex_fractions_and_roots) {
  assert_converts_to("\\frac{a+b}{2}", "((a+b)/2)", "(a+b)/2");
  assert_converts_to("\\frac12", "(1/2)", "1/2");
  assert_converts_to("\\dfrac{1}{x^2}", "(1/(x^2))", "1/(x**2)");
  assert_converts_to("\\sqrt{x+1}", "√(x+1)", "sqrt(x+1)");
  assert_converts_to("\\sqrt[3]{x}", "root(x,3)", "x**(1/3)");
  assert_converts_to("\\sqrt 2", "√(2)", "sqrt(2)");
  assert_value_is("2\\frac{1}{4}", 0.5);
  assert_value_is("3\\cdot\\frac{1}{2}\\cdot 4", 6);
  assert_value_is("\\frac{\\frac{1}{2}}{\\frac{3}{4}}", 2.0/3.0);
  assert_value_is("\\left(\\frac{2}{3}\\right)^2", 4.0/9.0);
  assert_value_is("\\frac{12}{2}{3}", 18);
  assert_value_is("1/2/4", 0.125);
}

QUIZ_CASE(qr_latex_functions) {
  assert_converts_to("\\sin(x)", "sin(x)", "sin(x)");
  assert_converts_to("\\sin x", "sin(x)", "sin(x)");
  assert_converts_to("\\sin 2x\\cos x", "sin(2x)×cos(x)", "sin(2*x)*cos(x)");
  assert_converts_to("\\sin x+1", "sin(x)+1", "sin(x)+1");
  assert_converts_to("\\sin^2 x", "sin(x)^2", "sin(x)**2");
  assert_converts_to("\\sin^{-1}(x)", "asin(x)", "asin(x)");
  assert_converts_to("\\sin\\left(x\\right)^2", "sin(x)^2", "sin(x)**2");
  assert_converts_to("\\sin(x)(x+1)", "sin(x)×(x+1)", "sin(x)*(x+1)");
  assert_converts_to("\\arctan\\frac{y}{x}", "atan((y/x))", "atan(y/x)");
  assert_converts_to("\\ln x", "ln(x)", "log(x)");
  assert_converts_to("\\log_{2}(x)", "log(x,2)", "log(x,2)");
  assert_converts_to("\\log x", "log(x)", "log10(x)");
  assert_converts_to("\\operatorname{sen} x", "sin(x)", "sin(x)");
  assert_converts_to("\\exp(-x^2)", "ℯ^(-x^2)", "exp(-x**2)");
  assert_converts_to("e^{-\\frac{x^2}{2}}", "ℯ^(-((x^2)/2))", "e**(-(x**2)/2)");
  assert_converts_to("|x-1|", "abs(x-1)", "abs(x-1)");
  assert_converts_to("|x||y|", "abs(x)×abs(y)", "abs(x)*abs(y)");
  assert_converts_to("\\left|x\\right|", "abs(x)", "abs(x)");
  assert_converts_to("\\lfloor x \\rfloor", "floor(x)", "floor(x)");
  assert_converts_to("\\gcd(12,18)", "gcd(12,18)");
  assert_converts_to("sin(x)", "sin(x)", "sin(x)");
  assert_converts_to("f(x+1)", "f(x+1)", "f(x+1)");
  assert_converts_to("\\sin 30^\\circ", "sin(30×(π/180))", "sin(radians(30))");
  assert_converts_to("\\binom{5}{2}", "binomial(5,2)");
}

QUIZ_CASE(qr_latex_symbols) {
  assert_converts_to("2\\pi r", "2π×r", "2*pi*r");
  assert_converts_to("\\theta", "θ", "theta");
  assert_converts_to("e^{i\\pi}", "ℯ^(𝐢×π)", "e**(1j*pi)");
  assert_converts_to("x_1+x_{2}", "x1+x2", "x_1+x_2");
  assert_converts_to("π r²", "π×r^2", "pi*r**2");
  assert_is_refused("\\alpha", I18n::Message::QRUnknownCommand, "\\alpha");
  assert_value_is("\\mathrm{e}", M_E);
}

QUIZ_CASE(qr_latex_calculus) {
  assert_converts_to("\\int_0^1 x^2\\,dx", "int(x^2,x,0,1)");
  assert_converts_to("\\int_{0}^{\\pi} \\sin x \\, \\mathrm{d}x", "int(sin(x),x,0,π)");
  assert_converts_to("\\int_0^1 xe^{x} dx + 1", "int(x×ℯ^x,x,0,1)+1");
  assert_converts_to("\\int_0^1\\int_0^2 xy\\,dy\\,dx", "int(int(x×y,y,0,2),x,0,1)");
  assert_converts_to("\\sum_{k=1}^{n} k^2 + 1", "sum(k^2,k,1,n)+1", "sum(k**2 for k in range(1,n+1))+1");
  assert_converts_to("\\sum_{i=1}^{10} i", "sum(i,i,1,10)", "sum(i for i in range(1,10+1))");
  assert_converts_to("\\prod_{k=1}^{5} k", "product(k,k,1,5)");
  assert_converts_to("\\frac{d}{dx} x^2", "diff(x^2,x,x)");
  assert_converts_to("\\frac{d^2}{dx^2}\\left(x^3\\right)", "diff(diff((x^3),x,x),x,x)");
  assert_value_is("\\sum_{k=1}^{4} \\frac{1}{k}", 25.0/12.0);
  assert_is_refused("\\int x dx", I18n::Message::QRNeedsLimits);
  assert_is_refused("\\sum k", I18n::Message::QRNeedsLimits);
  assert_is_refused("\\int_0^1 x", I18n::Message::QRInvalidFormula);
  assert_is_refused("\\frac{dy}{dx}");
  assert_is_refused("\\lim_{x\\to 0} x", I18n::Message::QRUnknownCommand, "\\lim");
  assert_is_refused("\\int_0^1 x dx", I18n::Message::QRUnknownCommand, "\\int", LatexTarget::Python);
}

QUIZ_CASE(qr_latex_matrices) {
  assert_converts_to("\\begin{pmatrix} 1 & 2 \\\\ 3 & 4 \\end{pmatrix}", "[[1,2][3,4]]", "[[1,2],[3,4]]");
  assert_converts_to("\\begin{bmatrix} x \\\\ y \\\\ \\end{bmatrix}", "[[x][y]]");
  assert_converts_to("\\begin{vmatrix} 1 & 2 \\\\ 3 & 4 \\end{vmatrix}", "det([[1,2][3,4]])");
  assert_converts_to("\\left[\\begin{array}{cc} 1 & 0 \\\\ 0 & 1 \\end{array}\\right]", "([[1,0][0,1]])");
  assert_is_refused("\\begin{pmatrix} 1 & 2 \\\\ 3 \\end{pmatrix}", I18n::Message::QRInvalidFormula);
  assert_is_refused("\\begin{cases} 1 \\end{cases}");
}

QUIZ_CASE(qr_latex_documents) {
  assert_converts_to("$x+1$", "x+1");
  assert_converts_to("$$ x+1. $$", "x+1");
  assert_converts_to("\\[ x+1 \\]", "x+1");
  assert_converts_to("\\begin{equation} x+1 \\end{equation}", "x+1");
  assert_converts_to("x+1 % a comment", "x+1");
  assert_converts_to("f(x)=x^2+1", "x^2+1");
  assert_converts_to("f\\left(x\\right) = x^2", "x^2");
  assert_converts_to("z = \\cos\\left(\\sqrt{x^2+y^2}\\right)", "z=cos(√(x^2+y^2))", "z==cos(sqrt(x**2+y**2))");
}

QUIZ_CASE(qr_latex_errors) {
  assert_is_refused("", I18n::Message::QRInvalidFormula);
  assert_is_refused("\\frac{1}{", I18n::Message::QRInvalidFormula);
  assert_is_refused("\\frac{1}", I18n::Message::QRInvalidFormula);
  assert_is_refused("(1+2", I18n::Message::QRInvalidFormula);
  assert_is_refused("1+2)", I18n::Message::QRInvalidFormula);
  assert_is_refused("x^", I18n::Message::QRInvalidFormula);
  assert_is_refused("1+", I18n::Message::QRInvalidFormula);
  assert_is_refused("\\left(", I18n::Message::QRInvalidFormula);
  assert_is_refused("\\", I18n::Message::QRUnknownCommand);
  assert_is_refused("|x", I18n::Message::QRInvalidFormula);
  assert_is_refused("\\begin{pmatrix} 1", I18n::Message::QRInvalidFormula);
  // It would give one of the two values only
  assert_is_refused("-b\\pm\\sqrt{b^2-4ac}", I18n::Message::QRUnknownCommand, "\\pm");
  assert_is_refused("\\text{hola}");
  assert_is_refused("A^T");
  assert_is_refused("x \\neq 1", I18n::Message::QRUnknownCommand, "\\neq");
  char longFormula[1000];
  memset(longFormula, '(', sizeof(longFormula));
  longFormula[sizeof(longFormula) - 1] = 0;
  assert_is_refused(longFormula, I18n::Message::QRFormulaTooLong);
  memset(longFormula, '1', sizeof(longFormula) - 1);
  assert_is_refused(longFormula, I18n::Message::QRFormulaTooLong);
}

}
