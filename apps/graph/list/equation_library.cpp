#include "equation_library.h"

using namespace Shared;

namespace Graph {

static constexpr ToolboxMessageTree sEquations[] = {
  ToolboxMessageTree::Leaf(I18n::Message::PlaneEquation, I18n::Message::SurfacePlane),
  ToolboxMessageTree::Leaf(I18n::Message::SphereEquation, I18n::Message::SurfaceSphere),
  ToolboxMessageTree::Leaf(I18n::Message::TorusEquation, I18n::Message::SurfaceTorus),
  ToolboxMessageTree::Leaf(I18n::Message::SaddleEquation, I18n::Message::SurfaceSaddle),
  ToolboxMessageTree::Leaf(I18n::Message::MonkeySaddleEquation, I18n::Message::SurfaceMonkeySaddle),
  ToolboxMessageTree::Leaf(I18n::Message::ParaboloidEquation, I18n::Message::SurfaceParaboloid),
  ToolboxMessageTree::Leaf(I18n::Message::EllipsoidEquation, I18n::Message::SurfaceEllipsoid),
  ToolboxMessageTree::Leaf(I18n::Message::CylinderEquation, I18n::Message::SurfaceCylinder),
  ToolboxMessageTree::Leaf(I18n::Message::ConeEquation, I18n::Message::SurfaceCone),
  ToolboxMessageTree::Leaf(I18n::Message::HyperboloidOneSheetEquation, I18n::Message::SurfaceHyperboloidOneSheet),
  ToolboxMessageTree::Leaf(I18n::Message::HyperboloidTwoSheetsEquation, I18n::Message::SurfaceHyperboloidTwoSheets),
  ToolboxMessageTree::Leaf(I18n::Message::ParabolicCylinderEquation, I18n::Message::SurfaceParabolicCylinder),
  ToolboxMessageTree::Leaf(I18n::Message::WavesEquation, I18n::Message::SurfaceWaves),
  ToolboxMessageTree::Leaf(I18n::Message::RipplesEquation, I18n::Message::SurfaceRipples),
  ToolboxMessageTree::Leaf(I18n::Message::SombreroEquation, I18n::Message::SurfaceSombrero),
  ToolboxMessageTree::Leaf(I18n::Message::BellEquation, I18n::Message::SurfaceBell),
  ToolboxMessageTree::Leaf(I18n::Message::CatenoidEquation, I18n::Message::SurfaceCatenoid),
  ToolboxMessageTree::Leaf(I18n::Message::HelicoidEquation, I18n::Message::SurfaceHelicoid),
  ToolboxMessageTree::Leaf(I18n::Message::WhitneyUmbrellaEquation, I18n::Message::SurfaceWhitneyUmbrella),
  ToolboxMessageTree::Leaf(I18n::Message::RoundedCubeEquation, I18n::Message::SurfaceRoundedCube),
  ToolboxMessageTree::Leaf(I18n::Message::TangleCubeEquation, I18n::Message::SurfaceTangleCube),
  ToolboxMessageTree::Leaf(I18n::Message::GyroidEquation, I18n::Message::SurfaceGyroid),
  ToolboxMessageTree::Leaf(I18n::Message::SchwarzEquation, I18n::Message::SurfaceSchwarz),
  ToolboxMessageTree::Leaf(I18n::Message::HeartEquation, I18n::Message::SurfaceHeart),
};

const ToolboxMessageTree EquationLibrary = ToolboxMessageTree::Node(I18n::Message::EquationLibrary, sEquations);

static constexpr ToolboxMessageTree sPolarCurves[] = {
  ToolboxMessageTree::Leaf(I18n::Message::CurvePolarCircleFunction, I18n::Message::CurvePolarCircle),
  ToolboxMessageTree::Leaf(I18n::Message::CurveCardioidFunction, I18n::Message::CurveCardioid),
  ToolboxMessageTree::Leaf(I18n::Message::CurveLimaconFunction, I18n::Message::CurveLimacon),
  ToolboxMessageTree::Leaf(I18n::Message::CurveRose3Function, I18n::Message::CurveRose3),
  ToolboxMessageTree::Leaf(I18n::Message::CurveRose4Function, I18n::Message::CurveRose4),
  ToolboxMessageTree::Leaf(I18n::Message::CurveLemniscateFunction, I18n::Message::CurveLemniscate),
  ToolboxMessageTree::Leaf(I18n::Message::CurveSpiralFunction, I18n::Message::CurveSpiral),
};

static constexpr ToolboxMessageTree sParametricCurves[] = {
  ToolboxMessageTree::Leaf(I18n::Message::CurveCircleFunction, I18n::Message::CurveCircle),
  ToolboxMessageTree::Leaf(I18n::Message::CurveEllipseFunction, I18n::Message::CurveEllipse),
  ToolboxMessageTree::Leaf(I18n::Message::CurveDeltoidFunction, I18n::Message::CurveDeltoid),
  ToolboxMessageTree::Leaf(I18n::Message::CurveAstroidFunction, I18n::Message::CurveAstroid),
  ToolboxMessageTree::Leaf(I18n::Message::CurveLissajousFunction, I18n::Message::CurveLissajous),
};

static constexpr ToolboxMessageTree sFunctions[] = {
  ToolboxMessageTree::Leaf(I18n::Message::CurveLineFunction, I18n::Message::CurveLine),
  ToolboxMessageTree::Leaf(I18n::Message::CurveParabolaFunction, I18n::Message::CurveParabola),
  ToolboxMessageTree::Leaf(I18n::Message::CurveCubicFunction, I18n::Message::CurveCubic),
  ToolboxMessageTree::Leaf(I18n::Message::CurveQuarticFunction, I18n::Message::CurveQuartic),
  ToolboxMessageTree::Leaf(I18n::Message::CurveSquareRootFunction, I18n::Message::CurveSquareRoot),
  ToolboxMessageTree::Leaf(I18n::Message::CurveCubeRootFunction, I18n::Message::CurveCubeRoot),
  ToolboxMessageTree::Leaf(I18n::Message::CurveAbsoluteValueFunction, I18n::Message::CurveAbsoluteValue),
  ToolboxMessageTree::Leaf(I18n::Message::CurveFloorFunction, I18n::Message::CurveFloor),
  ToolboxMessageTree::Leaf(I18n::Message::CurveHyperbolaFunction, I18n::Message::CurveHyperbola),
  ToolboxMessageTree::Leaf(I18n::Message::CurveRationalFunction, I18n::Message::CurveRational),
  ToolboxMessageTree::Leaf(I18n::Message::CurveSineFunction, I18n::Message::CurveSine),
  ToolboxMessageTree::Leaf(I18n::Message::CurveCosineFunction, I18n::Message::CurveCosine),
  ToolboxMessageTree::Leaf(I18n::Message::CurveTangentFunction, I18n::Message::CurveTangent),
  ToolboxMessageTree::Leaf(I18n::Message::CurveArctangentFunction, I18n::Message::CurveArctangent),
  ToolboxMessageTree::Leaf(I18n::Message::CurveExponentialFunction, I18n::Message::CurveExponential),
  ToolboxMessageTree::Leaf(I18n::Message::CurveNaturalLogarithmFunction, I18n::Message::CurveNaturalLogarithm),
  ToolboxMessageTree::Leaf(I18n::Message::CurveLogarithmFunction, I18n::Message::CurveLogarithm),
  ToolboxMessageTree::Leaf(I18n::Message::CurveBellFunction, I18n::Message::CurveBell),
  ToolboxMessageTree::Leaf(I18n::Message::CurveCatenaryFunction, I18n::Message::CurveCatenary),
  ToolboxMessageTree::Leaf(I18n::Message::CurveHyperbolicTangentFunction, I18n::Message::CurveHyperbolicTangent),
  ToolboxMessageTree::Leaf(I18n::Message::CurveSemicircleFunction, I18n::Message::CurveSemicircle),
  ToolboxMessageTree::Node(I18n::Message::PolarLibrary, sPolarCurves),
  ToolboxMessageTree::Node(I18n::Message::ParametricLibrary, sParametricCurves),
};

const ToolboxMessageTree FunctionLibrary = ToolboxMessageTree::Node(I18n::Message::FunctionLibrary, sFunctions);

bool LibrarySectionHasPlotType(const ToolboxMessageTree * section, ContinuousFunction::PlotType * plotType) {
  constexpr int k_numberOfSections = 3;
  const ToolboxMessageTree * sections[k_numberOfSections] = {
    &FunctionLibrary,
    sFunctions + FunctionLibrary.numberOfChildren() - 2,
    sFunctions + FunctionLibrary.numberOfChildren() - 1
  };
  constexpr ContinuousFunction::PlotType plotTypes[k_numberOfSections] = {
    ContinuousFunction::PlotType::Cartesian,
    ContinuousFunction::PlotType::Polar,
    ContinuousFunction::PlotType::Parametric
  };
  for (int i = 0; i < k_numberOfSections; i++) {
    if (section == sections[i]) {
      *plotType = plotTypes[i];
      return true;
    }
  }
  return false;
}

}
