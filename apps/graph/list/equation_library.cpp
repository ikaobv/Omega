#include "equation_library.h"
#include <assert.h>

namespace Graph {

namespace EquationLibrary {

const Equation * EquationAtIndex(int index) {
  assert(index >= 0 && index < k_numberOfEquations);
  static constexpr Equation equations[] = {
    {I18n::Message::SurfacePlane, "x+y+z=2"},
    {I18n::Message::SurfaceSphere, "x^2+y^2+z^2=4"},
    {I18n::Message::SurfaceTorus, "(√(x^2+y^2)-3)^2+z^2=1"},
    {I18n::Message::SurfaceSaddle, "z=x^2-y^2"},
    {I18n::Message::SurfaceMonkeySaddle, "z=x^3-3×x×y^2"},
    {I18n::Message::SurfaceParaboloid, "z=x^2+y^2"},
    {I18n::Message::SurfaceEllipsoid, "x^2/9+y^2/4+z^2=1"},
    {I18n::Message::SurfaceCylinder, "x^2+y^2=4"},
    {I18n::Message::SurfaceCone, "x^2+y^2=z^2"},
    {I18n::Message::SurfaceHyperboloidOneSheet, "x^2+y^2-z^2=1"},
    {I18n::Message::SurfaceHyperboloidTwoSheets, "z^2-x^2-y^2=1"},
    {I18n::Message::SurfaceParabolicCylinder, "z=x^2"},
    {I18n::Message::SurfaceWaves, "z=sin(x)×cos(y)"},
    {I18n::Message::SurfaceRipples, "z=cos(√(x^2+y^2))"},
    {I18n::Message::SurfaceSombrero, "z=sin(√(x^2+y^2))/√(x^2+y^2)"},
    {I18n::Message::SurfaceBell, "z=ℯ^(-(x^2+y^2)/4)"},
    {I18n::Message::SurfaceCatenoid, "x^2+y^2=cosh(z)^2"},
    {I18n::Message::SurfaceHelicoid, "x×sin(z/2)=y×cos(z/2)"},
    {I18n::Message::SurfaceWhitneyUmbrella, "x^2=y^2×z"},
    {I18n::Message::SurfaceRoundedCube, "x^4+y^4+z^4=16"},
    {I18n::Message::SurfaceTangleCube, "x^4+y^4+z^4-5×(x^2+y^2+z^2)=-10"},
    {I18n::Message::SurfaceGyroid, "sin(x)×cos(y)+sin(y)×cos(z)+sin(z)×cos(x)=0"},
    {I18n::Message::SurfaceSchwarz, "cos(x)+cos(y)+cos(z)=0"},
    {I18n::Message::SurfaceHeart, "(x^2+9/4×y^2+z^2-1)^3=(x^2+9/80×y^2)×z^3"},
  };
  static_assert(sizeof(equations) / sizeof(Equation) == k_numberOfEquations, "Wrong number of equations");
  return equations + index;
}

}

}
