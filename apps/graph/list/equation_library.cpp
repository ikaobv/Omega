#include "equation_library.h"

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

}
