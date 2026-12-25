#include "type_helper.h"
#include <apps/i18n.h>
#include <poincare/expression.h>
#include <poincare/layout_helper.h>

namespace Graph {

namespace PlotTypeHelper {

I18n::Message Message(int index) {
  assert(0 <= index && index < NumberOfTypes);
  static constexpr I18n::Message message[NumberOfTypes] = {
    I18n::Message::CartesianType,
    I18n::Message::PolarType,
    I18n::Message::ParametricType,
#if GRAPH_SURFACES
    I18n::Message::SurfaceType,
    I18n::Message::EquationSurfaceType,
#endif
  };
  return message[index];
}

Poincare::Layout Layout(int index) {
  assert(0 <= index && index < NumberOfTypes);
  static constexpr const char * texts[NumberOfTypes] = {
    "y=f(x)",
    "r=f(θ)",
    "[[x][y]]=f(t)",
#if GRAPH_SURFACES
    "z=f(x,y)",
    "f(x,y,z)=0",
#endif
  };
  const char * text = texts[index];
  constexpr int k_parametricIndex = 2;
  if (index != k_parametricIndex) {
    return Poincare::LayoutHelper::String(text, strlen(text));
  }
  Poincare::Expression parametric = Poincare::Expression::Parse(text, nullptr); // No need for context
  return parametric.createLayout(Poincare::Preferences::PrintFloatMode::Decimal, 1);
}

}

}
