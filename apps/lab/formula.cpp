#include "formula.h"
#include "vector.h"
#include <poincare/constant.h>
#include <poincare/symbol.h>
#include <assert.h>
#include <string.h>

using namespace Poincare;

namespace Lab {

bool Formula::parse(const char * text, const char * variables, Context * context) {
  m_numberOfInstructions = 0;
  Expression e = Expression::Parse(text, context);
  if (e.isUninitialized() || !translate(e, 0, variables, context)) {
    m_numberOfInstructions = 0;
    return false;
  }
  return true;
}

bool Formula::append(Operation operation, float parameter) {
  // Compute what does not depend on the variables once and for all
  Instruction * last = m_instructions + m_numberOfInstructions - 1;
  bool isBinary = operation >= Operation::Add && operation <= Operation::Power;
  if (operation >= Operation::Negate && last->operation == Operation::Constant) {
    float value = Apply<float>(operation, parameter, last->parameter, 0.0f);
    if (std::isfinite(value)) {
      last->parameter = value;
      return true;
    }
  }
  if (isBinary && m_numberOfInstructions >= 2 && last->operation == Operation::Constant && last[-1].operation == Operation::Constant) {
    float value = Apply<float>(operation, parameter, last[-1].parameter, last->parameter);
    if (std::isfinite(value)) {
      last[-1].parameter = value;
      m_numberOfInstructions--;
      return true;
    }
  }
  if (m_numberOfInstructions == k_maxNumberOfInstructions) {
    return false;
  }
  m_instructions[m_numberOfInstructions++] = {operation, parameter};
  return true;
}

bool Formula::appendProductOfVariables(const char * name, int position, const char * variables) {
  for (int i = 0; name[i] != 0; i++) {
    const char * variable = strchr(variables, name[i]);
    if (variable == nullptr || position + (i > 0) >= k_stackSize
        || !append(Operation::Variable, static_cast<float>(variable - variables))
        || (i > 0 && !append(Operation::Multiply))) {
      return false;
    }
  }
  return true;
}

static bool isProductOfVariables(const char * name, const char * variables) {
  return name[0] != 0 && strspn(name, variables) == strlen(name);
}

bool Formula::translate(const Expression & e, int position, const char * variables, Context * context) {
  if (position >= k_stackSize) {
    return false;
  }
  ExpressionNode::Type type = e.type();
  if (type == ExpressionNode::Type::Constant) {
    const Constant & constant = static_cast<const Constant &>(e);
    if (constant.isIComplex()) {
      return append(Operation::ImaginaryUnit);
    }
    if (constant.isPi() || constant.isExponential()) {
      return append(Operation::Constant, constant.isPi() ? k_pi : 2.71828183f);
    }
    return false;
  }
  if (type == ExpressionNode::Type::Symbol && isProductOfVariables(static_cast<const Symbol &>(e).name(), variables)) {
    return appendProductOfVariables(static_cast<const Symbol &>(e).name(), position, variables);
  }
  if (e.isNumber() || type == ExpressionNode::Type::Symbol) {
    float value = e.approximateToScalar<float>(context, Preferences::ComplexFormat::Cartesian, Preferences::AngleUnit::Radian);
    return std::isfinite(value) && append(Operation::Constant, value);
  }

  int numberOfChildren = e.numberOfChildren();
  Operation operation;
  switch (type) {
    case ExpressionNode::Type::Function:
    {
      // The user has a function named like a variable: here, x(y+1) is a product
      const char * name = static_cast<const SymbolAbstract &>(e).name();
      return isProductOfVariables(name, variables)
        && appendProductOfVariables(name, position, variables)
        && translate(e.childAtIndex(0), position + 1, variables, context)
        && append(Operation::Multiply);
    }
    case ExpressionNode::Type::Power:
    {
      Expression base = e.childAtIndex(0);
      if (base.type() == ExpressionNode::Type::Constant && static_cast<const Constant &>(base).isExponential()) {
        return translate(e.childAtIndex(1), position, variables, context) && append(Operation::Exponential);
      }
      if (!translate(base, position, variables, context)) {
        return false;
      }
      int numberOfInstructions = m_numberOfInstructions;
      if (!translate(e.childAtIndex(1), position + 1, variables, context)) {
        return false;
      }
      Instruction exponent = m_instructions[m_numberOfInstructions - 1];
      constexpr float k_maxIntegerExponent = 64.0f;
      if (m_numberOfInstructions == numberOfInstructions + 1 && exponent.operation == Operation::Constant
          && std::fabs(exponent.parameter) <= k_maxIntegerExponent && exponent.parameter == std::round(exponent.parameter)) {
        m_numberOfInstructions--;
        return append(Operation::IntegerPower, exponent.parameter);
      }
      return append(Operation::Power);
    }
    case ExpressionNode::Type::Parenthesis:
      return translate(e.childAtIndex(0), position, variables, context);
    case ExpressionNode::Type::Addition: operation = Operation::Add; break;
    case ExpressionNode::Type::Subtraction: operation = Operation::Subtract; break;
    case ExpressionNode::Type::Multiplication: operation = Operation::Multiply; break;
    case ExpressionNode::Type::Division: operation = Operation::Divide; break;
    case ExpressionNode::Type::Opposite: operation = Operation::Negate; break;
    case ExpressionNode::Type::SquareRoot: operation = Operation::SquareRoot; break;
    case ExpressionNode::Type::AbsoluteValue: operation = Operation::AbsoluteValue; break;
    case ExpressionNode::Type::NaperianLogarithm: operation = Operation::Logarithm; break;
    case ExpressionNode::Type::Sine: operation = Operation::Sine; break;
    case ExpressionNode::Type::Cosine: operation = Operation::Cosine; break;
    case ExpressionNode::Type::Tangent: operation = Operation::Tangent; break;
    case ExpressionNode::Type::ArcSine: operation = Operation::ArcSine; break;
    case ExpressionNode::Type::ArcCosine: operation = Operation::ArcCosine; break;
    case ExpressionNode::Type::ArcTangent: operation = Operation::ArcTangent; break;
    case ExpressionNode::Type::HyperbolicSine: operation = Operation::HyperbolicSine; break;
    case ExpressionNode::Type::HyperbolicCosine: operation = Operation::HyperbolicCosine; break;
    case ExpressionNode::Type::HyperbolicTangent: operation = Operation::HyperbolicTangent; break;
    default:
      return false;
  }
  if (operation >= Operation::Negate) {
    return translate(e.childAtIndex(0), position, variables, context) && append(operation);
  }
  for (int i = 0; i < numberOfChildren; i++) {
    if (!translate(e.childAtIndex(i), position + (i > 0), variables, context) || (i > 0 && !append(operation))) {
      return false;
    }
  }
  return numberOfChildren > 0;
}

template<typename T>
static T integerPower(T x, int n) {
  T result(1.0f);
  for (int i = n < 0 ? -n : n; i > 0; i >>= 1) {
    if (i & 1) {
      result *= x;
    }
    x *= x;
  }
  return n < 0 ? T(1.0f) / result : result;
}

template<typename T>
T Formula::Apply(Operation operation, float parameter, T a, T b) {
  switch (operation) {
    case Operation::Add: return a + b;
    case Operation::Subtract: return a - b;
    case Operation::Multiply: return a * b;
    case Operation::Divide: return a / b;
    case Operation::Power: return std::pow(a, b);
    case Operation::Negate: return -a;
    case Operation::IntegerPower: return integerPower(a, static_cast<int>(parameter));
    case Operation::SquareRoot: return std::sqrt(a);
    case Operation::AbsoluteValue: return T(std::abs(a));
    case Operation::Logarithm: return std::log(a);
    case Operation::Exponential: return std::exp(a);
    case Operation::Sine: return std::sin(a);
    case Operation::Cosine: return std::cos(a);
    case Operation::Tangent: return std::tan(a);
    case Operation::ArcSine: return std::asin(a);
    case Operation::ArcCosine: return std::acos(a);
    case Operation::ArcTangent: return std::atan(a);
    case Operation::HyperbolicSine: return std::sinh(a);
    case Operation::HyperbolicCosine: return std::cosh(a);
    default:
      assert(operation == Operation::HyperbolicTangent);
      return std::tanh(a);
  }
}

static float imaginaryUnit(const float *) { return NAN; }
static std::complex<float> imaginaryUnit(const std::complex<float> *) { return std::complex<float>(0.0f, 1.0f); }

template<typename T>
T Formula::execute(const T * values) const {
  T stack[k_stackSize + 1];
  int size = 0;
  for (int k = 0; k < m_numberOfInstructions; k++) {
    Operation operation = m_instructions[k].operation;
    float parameter = m_instructions[k].parameter;
    switch (operation) {
      case Operation::Constant:
        stack[size++] = T(parameter);
        break;
      case Operation::ImaginaryUnit:
        stack[size++] = imaginaryUnit(values);
        break;
      case Operation::Variable:
        stack[size++] = values[static_cast<int>(parameter)];
        break;
      default:
        if (operation <= Operation::Power) {
          size--;
        }
        stack[size - 1] = Apply<T>(operation, parameter, stack[size - 1], stack[size]);
    }
    assert(size > 0 && size <= k_stackSize);
  }
  return size == 1 ? stack[0] : T(NAN);
}

template float Formula::execute<float>(const float *) const;
template std::complex<float> Formula::execute<std::complex<float>>(const std::complex<float> *) const;

}
