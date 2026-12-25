#ifndef SHARED_SURFACE_CONTEXT_H
#define SHARED_SURFACE_CONTEXT_H

#include <poincare/context_with_parent.h>
#include <poincare/float.h>
#include <poincare/symbol.h>
#include <string.h>

namespace Shared {

/* The expression of a surface contains UCodePointUnknown in place of x, but
 * keeps y (and z in equations) as regular symbols. SurfaceContext prevents them
 * from being replaced with the variables that the user may have stored. As long
 * as they have no value, they are left as is when reducing. */

class SurfaceContext : public Poincare::ContextWithParent {
public:
  SurfaceContext(Poincare::Context * parentContext, bool isEquation) : ContextWithParent(parentContext), m_isEquation(isEquation) {}
  void setYZ(float y, float z) {
    m_y = Poincare::Float<float>::Builder(y);
    m_z = Poincare::Float<float>::Builder(z);
  }
  const Poincare::Expression expressionForSymbolAbstract(const Poincare::SymbolAbstract & symbol, bool clone, float unknownSymbolValue = NAN) override {
    if (symbol.type() == Poincare::ExpressionNode::Type::Symbol) {
      bool isY = strcmp(symbol.name(), "y") == 0;
      if (isY || (m_isEquation && strcmp(symbol.name(), "z") == 0)) {
        const Poincare::Expression & e = isY ? m_y : m_z;
        return clone && !e.isUninitialized() ? e.clone() : e;
      }
    }
    return ContextWithParent::expressionForSymbolAbstract(symbol, clone, unknownSymbolValue);
  }
private:
  Poincare::Expression m_y;
  Poincare::Expression m_z;
  bool m_isEquation;
};

}

#endif
