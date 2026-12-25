#include "surface_function.h"
#include <ion/unicode/utf8_helper.h>
#include <poincare/serialization_helper.h>
#include <poincare/symbol.h>
#include <poincare/trigonometry.h>
#include <assert.h>
#include <cmath>
#include <string.h>

using namespace Poincare;
using namespace Shared;

namespace Graph {

constexpr int SurfaceFunction::k_maxRowLength;

SurfaceFunction::SurfaceFunction(const ContinuousFunction * function, Context * context) :
  m_expression(function->expressionReduced(context)),
  m_context(context, function->isEquation()),
  m_angleUnit(Preferences::sharedPreferences()->angleUnit()),
  m_xMin(function->tMin()),
  m_xMax(function->tMax()),
  m_isEquation(function->isEquation()),
  m_numberOfInstructions(0)
{
  assert(function->isSurface());
  m_context.setYZ(0.0f, 0.0f);
  m_complexFormat = Expression::UpdatedComplexFormatWithExpressionInput(Preferences::sharedPreferences()->complexFormat(), m_expression, &m_context);
  if (!translate(m_expression, 0)) {
    m_numberOfInstructions = 0;
  }
}

bool SurfaceFunction::EquationGivesZ(const Expression & equation) {
  assert(equation.type() == ExpressionNode::Type::Equal);
  bool (*isZ)(const Expression, const void *) = [](const Expression e, const void * context) {
    return e.type() == ExpressionNode::Type::Symbol && strcmp(static_cast<const Symbol &>(e).name(), "z") == 0;
  };
  return isZ(equation.childAtIndex(0), nullptr) && !equation.childAtIndex(1).hasExpression(isZ, nullptr);
}

void SurfaceFunction::evaluateRow(float xStart, float xStep, float y, float z, float * values, int numberOfValues) {
  assert(numberOfValues <= k_maxRowLength);
  if (isFast()) {
    executeInstructions(xStart, xStep, y, z, values, numberOfValues);
  } else {
    constexpr int bufferSize = CodePoint::MaxCodePointCharLength + 1;
    char unknown[bufferSize];
    SerializationHelper::CodePoint(unknown, bufferSize, UCodePointUnknown);
    m_context.setYZ(y, z);
    for (int i = 0; i < numberOfValues; i++) {
      values[i] = m_expression.approximateWithValueForSymbol<float>(unknown, xStart + i * xStep, &m_context, m_complexFormat, m_angleUnit);
    }
  }
  for (int i = 0; i < numberOfValues; i++) {
    float x = xStart + i * xStep;
    if (x < m_xMin || x > m_xMax) {
      values[i] = NAN;
    }
  }
}

char SurfaceFunction::variable(const Expression & e) const {
  if (e.type() != ExpressionNode::Type::Symbol) {
    return 0;
  }
  const char * name = static_cast<const Symbol &>(e).name();
  if (UTF8Helper::CodePointIs(name, UCodePointUnknown)) {
    return 'x';
  }
  if ((name[0] == 'y' || (name[0] == 'z' && m_isEquation)) && name[1] == 0) {
    return name[0];
  }
  return 0;
}

bool SurfaceFunction::dependsOnVariables(const Expression & e) const {
  if (variable(e)) {
    return true;
  }
  int numberOfChildren = e.numberOfChildren();
  for (int i = 0; i < numberOfChildren; i++) {
    if (dependsOnVariables(e.childAtIndex(i))) {
      return true;
    }
  }
  return false;
}

bool SurfaceFunction::append(Operation operation, float parameter) {
  if (m_numberOfInstructions == k_maxNumberOfInstructions) {
    return false;
  }
  m_instructions[m_numberOfInstructions++] = {operation, parameter};
  return true;
}

bool SurfaceFunction::translate(const Expression & e, int position) {
  if (position == k_stackSize) {
    return false;
  }
  char v = variable(e);
  if (v) {
    return append(v == 'x' ? Operation::X : (v == 'y' ? Operation::Y : Operation::Z));
  }
  if (!dependsOnVariables(e)) {
    if (e.recursivelyMatches([](const Expression e, Context * context) { return e.isRandom(); }, &m_context)) {
      return false;
    }
    float value = e.approximateToScalar<float>(&m_context, m_complexFormat, m_angleUnit);
    return std::isfinite(value) && append(Operation::Constant, value);
  }
  ExpressionNode::Type type = e.type();
  if (type == ExpressionNode::Type::Power) {
    Expression base = e.childAtIndex(0);
    Expression exponent = e.childAtIndex(1);
    if (!dependsOnVariables(exponent)) {
      float n = exponent.approximateToScalar<float>(&m_context, m_complexFormat, m_angleUnit);
      constexpr float k_maxExponent = 100.0f;
      if (!(std::fabs(n) <= k_maxExponent) || n != std::round(n)) {
        return false;
      }
      return translate(base, position) && (n == 2.0f ? append(Operation::Square) : append(Operation::IntegerPower, n));
    }
    if (!dependsOnVariables(base)) {
      float b = base.approximateToScalar<float>(&m_context, m_complexFormat, m_angleUnit);
      return b > 0.0f && std::isfinite(b) && translate(exponent, position) && append(Operation::PowerOfConstant, b);
    }
    return false;
  }

  bool isAddition = type == ExpressionNode::Type::Addition;
  if (isAddition || type == ExpressionNode::Type::Multiplication || type == ExpressionNode::Type::Subtraction || type == ExpressionNode::Type::Division) {
    Operation operation = isAddition ? Operation::Add : (type == ExpressionNode::Type::Multiplication ? Operation::Multiply : (type == ExpressionNode::Type::Subtraction ? Operation::Subtract : Operation::Divide));
    int numberOfChildren = e.numberOfChildren();
    for (int i = 0; i < numberOfChildren; i++) {
      if (!translate(e.childAtIndex(i), i == 0 ? position : position + 1) || (i > 0 && !append(operation))) {
        return false;
      }
    }
    return numberOfChildren > 0;
  }

  if (type == ExpressionNode::Type::Parenthesis) {
    return translate(e.childAtIndex(0), position);
  }
  struct Function {
    ExpressionNode::Type type;
    Operation operation;
  };
  constexpr Function functions[] = {
    {ExpressionNode::Type::Opposite, Operation::Negate},
    {ExpressionNode::Type::SquareRoot, Operation::SquareRoot},
    {ExpressionNode::Type::AbsoluteValue, Operation::AbsoluteValue},
    {ExpressionNode::Type::NaperianLogarithm, Operation::NaperianLogarithm},
    {ExpressionNode::Type::Sine, Operation::Sine},
    {ExpressionNode::Type::Cosine, Operation::Cosine},
    {ExpressionNode::Type::Tangent, Operation::Tangent},
  };
  for (const Function & f : functions) {
    if (type == f.type) {
      // Only used by the trigonometric functions
      float radians = static_cast<float>(M_PI / Trigonometry::PiInAngleUnit(m_angleUnit));
      return translate(e.childAtIndex(0), position) && append(f.operation, radians);
    }
  }
  return false;
}

static float integerPower(float x, int n) {
  float result = 1.0f;
  for (int i = n < 0 ? -n : n; i > 0; i >>= 1) {
    if (i & 1) {
      result *= x;
    }
    x *= x;
  }
  return n < 0 ? 1.0f / result : result;
}

void SurfaceFunction::executeInstructions(float xStart, float xStep, float y, float z, float * values, int n) const {
  float stack[k_stackSize][k_maxRowLength];
  int size = 0;
  for (int k = 0; k < m_numberOfInstructions; k++) {
    Operation operation = m_instructions[k].operation;
    float parameter = m_instructions[k].parameter;
    if (operation <= Operation::Z) {
      assert(size < k_stackSize);
      float * a = stack[size++];
      if (operation == Operation::X) {
        for (int i = 0; i < n; i++) { a[i] = xStart + i * xStep; }
      } else {
        float value = operation == Operation::Constant ? parameter : (operation == Operation::Y ? y : z);
        for (int i = 0; i < n; i++) { a[i] = value; }
      }
      continue;
    }
    if (operation <= Operation::Divide) {
      assert(size >= 2);
      size--;
    }
    float * a = stack[size - 1];
    const float * b = stack[size]; // Only for the operations with two operands
    switch (operation) {
      case Operation::Add:
        for (int i = 0; i < n; i++) { a[i] += b[i]; }
        break;
      case Operation::Subtract:
        for (int i = 0; i < n; i++) { a[i] -= b[i]; }
        break;
      case Operation::Multiply:
        for (int i = 0; i < n; i++) { a[i] *= b[i]; }
        break;
      case Operation::Divide:
        for (int i = 0; i < n; i++) { a[i] /= b[i]; }
        break;
      case Operation::Negate:
        for (int i = 0; i < n; i++) { a[i] = -a[i]; }
        break;
      case Operation::Square:
        for (int i = 0; i < n; i++) { a[i] *= a[i]; }
        break;
      case Operation::IntegerPower:
        for (int i = 0; i < n; i++) { a[i] = integerPower(a[i], static_cast<int>(parameter)); }
        break;
      case Operation::PowerOfConstant:
        for (int i = 0; i < n; i++) { a[i] = std::pow(parameter, a[i]); }
        break;
      case Operation::SquareRoot:
        for (int i = 0; i < n; i++) { a[i] = std::sqrt(a[i]); }
        break;
      case Operation::AbsoluteValue:
        for (int i = 0; i < n; i++) { a[i] = std::fabs(a[i]); }
        break;
      case Operation::NaperianLogarithm:
        for (int i = 0; i < n; i++) { a[i] = std::log(a[i]); }
        break;
      case Operation::Sine:
        for (int i = 0; i < n; i++) { a[i] = std::sin(parameter * a[i]); }
        break;
      case Operation::Cosine:
        for (int i = 0; i < n; i++) { a[i] = std::cos(parameter * a[i]); }
        break;
      default:
        assert(operation == Operation::Tangent);
        for (int i = 0; i < n; i++) { a[i] = std::tan(parameter * a[i]); }
        break;
    }
  }
  assert(size == 1);
  for (int i = 0; i < n; i++) {
    values[i] = std::isfinite(stack[0][i]) ? stack[0][i] : NAN;
  }
}

}
