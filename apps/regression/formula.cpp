#include "formula.h"
#include <cmath>
#include <poincare/print_float.h>
#include <string.h>

using namespace Poincare;

namespace Regression {

class FormulaWriter {
public:
  FormulaWriter(char * buffer, size_t size) : m_buffer(buffer), m_size(size), m_length(0), m_isValid(size > 0) { buffer[0] = 0; }
  bool isValid() const { return m_isValid; }
  bool isEmpty() const { return m_length == 0; }
  FormulaWriter & text(const char * text) {
    size_t length = strlen(text);
    if (m_length + length >= m_size) {
      m_isValid = false;
      return *this;
    }
    memcpy(m_buffer + m_length, text, length + 1);
    m_length += length;
    return *this;
  }
  FormulaWriter & number(double value) {
    if (!std::isfinite(value)) {
      m_isValid = false;
      return *this;
    }
    constexpr int precision = 10;
    constexpr int size = PrintFloat::charSizeForFloatsWithPrecision(precision);
    char buffer[size];
    PrintFloat::ConvertFloatToText<double>(value, buffer, size, PrintFloat::glyphLengthForFloatWithPrecision(precision), precision, Preferences::PrintFloatMode::Decimal);
    return text(buffer);
  }
  // Add "+a" or "-a", without a useless sign at the beginning
  FormulaWriter & term(double value, bool isFirst) {
    if (std::signbit(value)) {
      text("-");
    } else if (!isFirst) {
      text("+");
    }
    return number(std::fabs(value));
  }
private:
  char * m_buffer;
  size_t m_size;
  size_t m_length;
  bool m_isValid;
};

static void writePolynomial(FormulaWriter * writer, const double * coefficients, int degree, bool hasConstant) {
  for (int power = degree; power >= !hasConstant; power--) {
    double coefficient = *coefficients++;
    if (coefficient == 0.0) {
      continue;
    }
    writer->term(coefficient, writer->isEmpty());
    if (power > 0) {
      writer->text("×x");
    }
    if (power > 1) {
      const char exponent[] = {'^', static_cast<char>('0' + power), 0};
      writer->text(exponent);
    }
  }
  if (writer->isEmpty()) {
    writer->text("0");
  }
}

bool RegressionFormula(Model::Type model, const double * coefficients, char * buffer, size_t bufferSize) {
  FormulaWriter writer(buffer, bufferSize);
  const double * c = coefficients;
  switch (model) {
    case Model::Type::Linear:
      writePolynomial(&writer, c, 1, true);
      break;
    case Model::Type::Proportional:
      writePolynomial(&writer, c, 1, false);
      break;
    case Model::Type::Quadratic:
      writePolynomial(&writer, c, 2, true);
      break;
    case Model::Type::Cubic:
      writePolynomial(&writer, c, 3, true);
      break;
    case Model::Type::Quartic:
      writePolynomial(&writer, c, 4, true);
      break;
    case Model::Type::Logarithmic:
      writer.term(c[0], true).text("×ln(x)").term(c[1], false);
      break;
    case Model::Type::Exponential:
      writer.term(c[0], true).text("×ℯ^(").term(c[1], true).text("×x)");
      break;
    case Model::Type::Power:
      writer.term(c[0], true).text("×x^(").term(c[1], true).text(")");
      break;
    case Model::Type::Trigonometric:
      writer.term(c[0], true).text("×sin(").term(c[1], true).text("×x").term(c[2], false).text(")").term(c[3], false);
      break;
    case Model::Type::Logistic:
      writer.term(c[2], true).text("/(1").term(c[0], false).text("×ℯ^(").term(-c[1], true).text("×x))");
      break;
  }
  return writer.isValid();
}

}
