#include <quiz.h>
#include "helper.h"
#include "../list/equation_library.h"
#include "../surface/equation_mesh.h"
#include "../surface/surface_function.h"
#include "../surface/surface_mesh.h"
#include "../surface/surface_renderer.h"
#include <apps/shared/global_context.h>
#include <cmath>
#include <string.h>

using namespace Poincare;
using namespace Shared;

namespace Graph {

static bool isClose(float a, float b) {
  return std::fabs(a - b) < 1e-4f;
}

typedef float (*Surface)(float x, float y);

static void assert_surface_is(const char * definition, Surface expected, bool isFast = true) {
  Preferences::AngleUnit previousAngleUnit = Preferences::sharedPreferences()->angleUnit();
  Preferences::sharedPreferences()->setAngleUnit(Preferences::AngleUnit::Radian);
  GlobalContext globalContext;
  ContinuousFunctionStore store;
  ContinuousFunction * f = addFunction(definition, ContinuousFunction::PlotType::Surface, &store, &globalContext);
  SurfaceFunction function(f, &globalContext);
  quiz_assert(function.isFast() == isFast);
  constexpr int n = 5;
  float values[n];
  for (float y : {-2.0f, 0.0f, 1.5f}) {
    function.evaluateRow(-1.0f, 0.5f, y, 0.0f, values, n);
    for (int i = 0; i < n; i++) {
      float z = expected(-1.0f + i * 0.5f, y);
      quiz_assert(std::isnan(z) ? std::isnan(values[i]) : isClose(values[i], z));
    }
  }
  store.removeAll();
  Preferences::sharedPreferences()->setAngleUnit(previousAngleUnit);
}

QUIZ_CASE(graph_surface_evaluation) {
  assert_surface_is("sin(x)*cos(y)", [](float x, float y) { return std::sin(x) * std::cos(y); });
  assert_surface_is("x^2-y^2", [](float x, float y) { return x * x - y * y; });
  assert_surface_is("y", [](float x, float y) { return y; });
  assert_surface_is("3", [](float x, float y) { return 3.0f; });
  assert_surface_is("√(x*y)", [](float x, float y) { return x * y < 0.0f ? NAN : std::sqrt(x * y); });
  assert_surface_is("(x-3y)/(4+x^2)-abs(x)^3", [](float x, float y) { return (x - 3.0f * y) / (4.0f + x * x) - std::fabs(x * x * x); });
  assert_surface_is("ℯ^(-x^2)*ln(y+3)*2^y", [](float x, float y) { return std::exp(-x * x) * std::log(y + 3.0f) * std::pow(2.0f, y); });
  assert_surface_is("tan(x)+1/(y-5)^2", [](float x, float y) { return std::tan(x) + 1.0f / ((y - 5.0f) * (y - 5.0f)); });
  // These are left to Poincare
  assert_surface_is("floor(x)+y", [](float x, float y) { return std::floor(x) + y; }, false);
  assert_surface_is("cosh(x)*y", [](float x, float y) { return std::cosh(x) * y; }, false);
}

QUIZ_CASE(graph_surface_angle_unit) {
  Preferences::AngleUnit previousAngleUnit = Preferences::sharedPreferences()->angleUnit();
  Preferences::sharedPreferences()->setAngleUnit(Preferences::AngleUnit::Degree);
  GlobalContext globalContext;
  ContinuousFunctionStore store;
  SurfaceFunction function(addFunction("sin(x)+cos(y)", ContinuousFunction::PlotType::Surface, &store, &globalContext), &globalContext);
  quiz_assert(function.isFast());
  quiz_assert(isClose(function.evaluate(30.0f, 60.0f, 0.0f), 1.0f));
  store.removeAll();
  Preferences::sharedPreferences()->setAngleUnit(previousAngleUnit);
}

QUIZ_CASE(graph_surface_ignores_stored_y) {
  GlobalContext globalContext;
  Ion::Storage::sharedStorage()->recordNamed("y.exp").destroy();
  globalContext.setExpressionForSymbolAbstract(Rational::Builder(7), Symbol::Builder('y'));
  assert_surface_is("x+y", [](float x, float y) { return x + y; });
  Ion::Storage::sharedStorage()->recordNamed("y.exp").destroy();
}

QUIZ_CASE(graph_surface_is_not_a_curve) {
  GlobalContext globalContext;
  ContinuousFunctionStore store;
  addFunction("x", Cartesian, &store, &globalContext);
  ContinuousFunction * f = addFunction("x*y", ContinuousFunction::PlotType::Surface, &store, &globalContext);
  char name[Shared::Function::k_maxNameWithArgumentSize];
  f->nameWithArgument(name, sizeof(name));
  quiz_assert(strcmp(name, "g(x,y)") == 0);
  quiz_assert(Shared::Function::ArgumentByteLength(name) == 5);
  quiz_assert(store.numberOfModels() == 2);
  quiz_assert(store.numberOfActiveFunctions() == 1);
  quiz_assert(!store.displaysNonCartesianFunctions());
  quiz_assert(store.numberOfActiveSurfaces() == 1);
  quiz_assert(store.activeSurfaceAtIndex(0) == store.recordAtIndex(1));
  store.removeAll();
}

static void fillMesh(SurfaceMesh * mesh, Surface f) {
  for (int i = 0; i < SurfaceMesh::k_numberOfPoints; i++) {
    for (int j = 0; j < SurfaceMesh::k_numberOfPoints; j++) {
      mesh->row(i)[j] = f(-1.0f + 0.05f * j, -1.0f + 0.05f * i);
    }
  }
}

QUIZ_CASE(graph_surface_range) {
  static SurfaceMesh mesh;
  float zMin, zMax;
  fillMesh(&mesh, [](float x, float y) { return x + y; });
  quiz_assert(mesh.interestingRange(&zMin, &zMax));
  quiz_assert(isClose(zMin, -2.0f) && isClose(zMax, 2.0f));
  // A pole does not flatten everything else
  fillMesh(&mesh, [](float x, float y) { return std::fabs(x) < 0.01f && std::fabs(y) < 0.01f ? 1e9f : x + y; });
  quiz_assert(mesh.interestingRange(&zMin, &zMax));
  quiz_assert(zMax < 10.0f);
  fillMesh(&mesh, [](float x, float y) { return static_cast<float>(NAN); });
  quiz_assert(!mesh.interestingRange(&zMin, &zMax));
}

/* Mean abscissa of the pixels which are not in the background color. Return -1
 * if there are none. */
static float meanAbscissa(const KDColor * pixels, KDSize size, KDColor background) {
  float sum = 0.0f;
  int n = 0;
  for (int j = 0; j < size.height(); j++) {
    for (int i = 0; i < size.width(); i++) {
      if (pixels[j * size.width() + i] != background) {
        sum += i;
        n++;
      }
    }
  }
  return n == 0 ? -1.0f : sum / n;
}

static float disparity(const SurfaceMesh * mesh, SurfaceCamera camera, float eyeOffset) {
  constexpr KDCoordinate width = 320;
  constexpr KDCoordinate height = 195;
  static KDColor pixels[width * height];
  KDSize size(width, height);
  SurfaceRenderer::Style blank = {KDColorWhite, KDColorWhite, KDColorWhite};
  SurfaceRenderer::Labels labels = {"", "", "", "", "", ""};
  float abscissa[2];
  for (int eye = 0; eye < 2; eye++) {
    SurfaceRenderer renderer(pixels, size, camera, eye == 0 ? -eyeOffset : eyeOffset);
    renderer.drawBackground(blank, labels);
    renderer.drawMesh(mesh, -1.0f, 1.0f);
    abscissa[eye] = meanAbscissa(pixels, size, KDColorWhite);
    quiz_assert(abscissa[eye] >= 0.0f);
  }
  return abscissa[1] - abscissa[0];
}

QUIZ_CASE(graph_surface_stereo) {
  static SurfaceMesh mesh;
  SurfaceCamera camera;
  camera.azimuth = 0.0f; // Look towards negative x
  // The part of the box that is close to the camera
  fillMesh(&mesh, [](float x, float y) { return x > 0.7f ? 0.0f : static_cast<float>(NAN); });
  mesh.computeColors(KDColorBlue, -1.0f, 1.0f, SurfaceRenderer::k_halfHeight);
  float closeDisparity = disparity(&mesh, camera, SurfaceRenderer::k_maxEyeOffset);
  // The right eye sees close objects further to the left than the left eye
  quiz_assert(closeDisparity < -1.0f && closeDisparity > -12.0f);
  quiz_assert(std::fabs(disparity(&mesh, camera, 0.0f)) < 1e-3f);
  // The part of the box that is far from the camera
  fillMesh(&mesh, [](float x, float y) { return x < -0.7f ? 0.0f : static_cast<float>(NAN); });
  mesh.computeColors(KDColorBlue, -1.0f, 1.0f, SurfaceRenderer::k_halfHeight);
  float farDisparity = disparity(&mesh, camera, SurfaceRenderer::k_maxEyeOffset);
  quiz_assert(farDisparity > 1.0f && farDisparity < 12.0f);
}

QUIZ_CASE(graph_surface_stays_in_the_image) {
  // Draw from everywhere with guards around the pixels
  constexpr int width = 200;
  constexpr int height = 100;
  constexpr int guard = 1000;
  static KDColor pixels[width * height + 2 * guard];
  std::fill(pixels, pixels + width * height + 2 * guard, KDColorRed);
  static SurfaceMesh mesh;
  fillMesh(&mesh, [](float x, float y) { return 1.0f / (x * y); });
  mesh.computeColors(KDColorBlue, -1.0f, 1.0f, SurfaceRenderer::k_halfHeight);
  SurfaceCamera camera;
  camera.magnify(100.0f);
  quiz_assert(camera.magnification == SurfaceCamera::k_maxMagnification);
  for (int i = 0; i < 40; i++) {
    camera.rotate(0.7f, i < 20 ? 0.3f : -0.3f);
    SurfaceRenderer renderer(pixels + guard, KDSize(width, height), camera, 0.12f);
    renderer.drawBackground({KDColorWhite, KDColorBlack, KDColorBlack}, {"-123.456", "123.456", "-123.456", "123.456", "-1", "1"});
    renderer.drawMesh(&mesh, -1.0f, 1.0f);
  }
  for (int i = 0; i < guard; i++) {
    quiz_assert(pixels[i] == KDColorRed && pixels[guard + width * height + i] == KDColorRed);
  }
}

/* Equations */

static bool isOnSurface(const EquationMesh::Vertex & v, float halfWidth, float tolerance, float (*distance)(float x, float y, float z)) {
  float scale = halfWidth / EquationMesh::k_unit;
  return std::fabs(distance(scale * v.x, scale * v.y, scale * v.z)) < tolerance;
}

static void assert_equation_mesh_is(const char * equation, float halfWidth, bool isFast, float tolerance, float (*distance)(float x, float y, float z)) {
  static EquationMesh mesh;
  GlobalContext globalContext;
  ContinuousFunctionStore store;
  SurfaceFunction function(addFunction(equation, ContinuousFunction::PlotType::EquationSurface, &store, &globalContext), &globalContext);
  quiz_assert(function.isFast() == isFast);
  mesh.clear();
  mesh.append(&function, halfWidth, KDColorRed);
  quiz_assert(mesh.numberOfVertices() > 0 && mesh.numberOfQuadrilaterals() > 0 && mesh.numberOfSegments() > 0);
  for (int i = 0; i < mesh.numberOfVertices(); i++) {
    quiz_assert(isOnSurface(mesh.vertices()[i], halfWidth, tolerance, distance));
  }
  for (int i = 0; i < mesh.numberOfQuadrilaterals(); i++) {
    for (int j = 0; j < 4; j++) {
      quiz_assert(mesh.quadrilaterals()[i].vertices[j] < mesh.numberOfVertices());
    }
  }
  for (int i = 0; i < mesh.numberOfSegments(); i++) {
    quiz_assert(isOnSurface(mesh.segments()[i].a, halfWidth, tolerance, distance));
    quiz_assert(isOnSurface(mesh.segments()[i].b, halfWidth, tolerance, distance));
  }
  store.removeAll();
}

QUIZ_CASE(graph_equation_mesh) {
  assert_equation_mesh_is("x^2+y^2+z^2=9", 5.0f, true, 0.05f, [](float x, float y, float z) { return std::sqrt(x * x + y * y + z * z) - 3.0f; });
  // Without a second member, it is null
  assert_equation_mesh_is("x+2y-z", 5.0f, true, 0.01f, [](float x, float y, float z) { return x + 2.0f * y - z; });
  // Use Poincare
  assert_equation_mesh_is("sinh(x)=z", 2.0f, false, 0.1f, [](float x, float y, float z) { return x - std::asinh(z); });
  // The change of sign at x=0 is not a solution
  assert_equation_mesh_is("1/x=y", 5.0f, true, 0.5f, [](float x, float y, float z) { return std::fabs(x) > 0.1f ? std::fmin(std::fabs(1.0f / x - y), std::fabs(1.0f / y - x)) : NAN; });
}

QUIZ_CASE(graph_equation_ignores_stored_variables) {
  GlobalContext globalContext;
  for (const char * name : {"y", "z"}) {
    globalContext.setExpressionForSymbolAbstract(Rational::Builder(7), Symbol::Builder(name, 1));
  }
  assert_equation_mesh_is("y+z=x", 5.0f, true, 0.01f, [](float x, float y, float z) { return y + z - x; });
  Ion::Storage::sharedStorage()->recordNamed("y.exp").destroy();
  Ion::Storage::sharedStorage()->recordNamed("z.exp").destroy();
}

static void assert_interesting_half_width_is(const char * equation, float halfWidth) {
  GlobalContext globalContext;
  ContinuousFunctionStore store;
  SurfaceFunction function(addFunction(equation, ContinuousFunction::PlotType::EquationSurface, &store, &globalContext), &globalContext);
  quiz_assert(EquationMesh::InterestingHalfWidth(&function) == halfWidth);
  store.removeAll();
}

QUIZ_CASE(graph_equation_window) {
  assert_interesting_half_width_is("x^2+y^2+z^2=9", 5.0f);
  assert_interesting_half_width_is("x^2+y^2+z^2=1", 2.0f);
  assert_interesting_half_width_is("x^2+y^2+z^2=2500", 50.0f);
  assert_interesting_half_width_is("x^2+y^2+z^2=0.01", 0.2f);
  assert_interesting_half_width_is("x^2+y^2=z^2", 5.0f);
  assert_interesting_half_width_is("z=300", 500.0f);
  assert_interesting_half_width_is("x^2+y^2+z^2=-1", 5.0f);
}

QUIZ_CASE(graph_equation_name) {
  GlobalContext globalContext;
  ContinuousFunctionStore store;
  ContinuousFunction * f = addFunction("x+y=z", ContinuousFunction::PlotType::EquationSurface, &store, &globalContext);
  char name[Shared::Function::k_maxNameWithArgumentSize];
  f->nameWithArgument(name, sizeof(name));
  quiz_assert(strcmp(name, "f") == 0);
  quiz_assert(Shared::Function::ArgumentByteLength(name) == 0);
  quiz_assert(store.numberOfActiveFunctions() == 0);
  quiz_assert(store.numberOfActiveSurfaces() == 1);
  store.removeAll();
}

/* Library */

QUIZ_CASE(graph_equation_gives_z) {
  GlobalContext globalContext;
  auto givesZ = [&](const char * text) { return SurfaceFunction::EquationGivesZ(Expression::Parse(text, &globalContext)); };
  quiz_assert(givesZ("z=x^2-y^2"));
  quiz_assert(givesZ("z=2"));
  quiz_assert(!givesZ("z=x+z^2"));
  quiz_assert(!givesZ("z^2=x"));
  quiz_assert(!givesZ("x+y=z"));
}

QUIZ_CASE(graph_equation_library) {
  Preferences::AngleUnit previousAngleUnit = Preferences::sharedPreferences()->angleUnit();
  Preferences::sharedPreferences()->setAngleUnit(Preferences::AngleUnit::Radian);
  static EquationMesh mesh;
  // Messages are not available in tests: these are those of base.universal.i18n
  constexpr const char * equations[] = {
    "x+y+z=2",
    "x^2+y^2+z^2=4",
    "(√(x^2+y^2)-3)^2+z^2=1",
    "z=x^2-y^2",
    "z=x^3-3×x×y^2",
    "z=x^2+y^2",
    "x^2/9+y^2/4+z^2=1",
    "x^2+y^2=4",
    "x^2+y^2=z^2",
    "x^2+y^2-z^2=1",
    "z^2-x^2-y^2=1",
    "z=x^2",
    "z=sin(x)×cos(y)",
    "z=cos(√(x^2+y^2))",
    "z=sin(√(x^2+y^2))/√(x^2+y^2)",
    "z=ℯ^(-(x^2+y^2)/4)",
    "x^2+y^2=cosh(z)^2",
    "x×sin(z/2)=y×cos(z/2)",
    "x^2=y^2×z",
    "x^4+y^4+z^4=16",
    "x^4+y^4+z^4-5×(x^2+y^2+z^2)=-10",
    "sin(x)×cos(y)+sin(y)×cos(z)+sin(z)×cos(x)=0",
    "cos(x)+cos(y)+cos(z)=0",
    "(x^2+9/4×y^2+z^2-1)^3=(x^2+9/80×y^2)×z^3",
  };
  quiz_assert(sizeof(equations) / sizeof(equations[0]) == EquationLibrary.numberOfChildren());
  for (const char * text : equations) {
    GlobalContext globalContext;
    Expression e = Expression::Parse(text, &globalContext);
    quiz_assert(!e.isUninitialized() && e.type() == ExpressionNode::Type::Equal);
    ContinuousFunctionStore store;
    if (SurfaceFunction::EquationGivesZ(e)) {
      ContinuousFunction * f = addFunction(text + strlen("z="), ContinuousFunction::PlotType::Surface, &store, &globalContext);
      SurfaceFunction function(f, &globalContext);
      quiz_assert(function.isFast() && std::isfinite(function.evaluate(1.0f, 2.0f, 0.0f)));
    } else {
      ContinuousFunction * f = addFunction(text, ContinuousFunction::PlotType::EquationSurface, &store, &globalContext);
      SurfaceFunction function(f, &globalContext);
      mesh.clear();
      mesh.append(&function, EquationMesh::InterestingHalfWidth(&function), KDColorRed);
      quiz_assert(mesh.numberOfQuadrilaterals() > 0);
    }
    store.removeAll();
  }
  Preferences::sharedPreferences()->setAngleUnit(previousAngleUnit);
}

QUIZ_CASE(graph_function_library) {
  // Messages are not available in tests: these are those of base.universal.i18n
  constexpr const char * cartesianCurves[] = {
    "2×x+1",
    "x^2-4",
    "x^3-3×x",
    "x^4-4×x^2",
    "√(x)",
    "root(x,3)",
    "abs(x)-2",
    "floor(x)",
    "1/x",
    "(x+1)/(x-2)",
    "sin(x)",
    "cos(x)",
    "tan(x)",
    "atan(x)",
    "ℯ^x",
    "ln(x)",
    "log(x)",
    "ℯ^(-x^2)",
    "cosh(x)",
    "tanh(x)",
    "√(4-x^2)",
  };
  constexpr const char * polarCurves[] = {
    "2",
    "2×(1+cos(θ))",
    "1+2×cos(θ)",
    "3×cos(3×θ)",
    "3×cos(2×θ)",
    "√(4×cos(2×θ))",
    "θ/2",
  };
  constexpr const char * parametricCurves[] = {
    "[[2×cos(t)][2×sin(t)]]",
    "[[3×cos(t)][2×sin(t)]]",
    "[[2×cos(t)+cos(2×t)][2×sin(t)-sin(2×t)]]",
    "[[2×cos(t)^3][2×sin(t)^3]]",
    "[[2×sin(3×t)][2×sin(2×t)]]",
  };
  constexpr int numberOfCartesianCurves = sizeof(cartesianCurves) / sizeof(cartesianCurves[0]);
  constexpr int numberOfPolarCurves = sizeof(polarCurves) / sizeof(polarCurves[0]);
  constexpr int numberOfParametricCurves = sizeof(parametricCurves) / sizeof(parametricCurves[0]);
  // The last two children are the polar and the parametric sections
  quiz_assert(FunctionLibrary.numberOfChildren() == numberOfCartesianCurves + 2);
  const ToolboxMessageTree * polarSection = static_cast<const ToolboxMessageTree *>(FunctionLibrary.childAtIndex(numberOfCartesianCurves));
  const ToolboxMessageTree * parametricSection = static_cast<const ToolboxMessageTree *>(FunctionLibrary.childAtIndex(numberOfCartesianCurves + 1));
  quiz_assert(polarSection->numberOfChildren() == numberOfPolarCurves);
  quiz_assert(parametricSection->numberOfChildren() == numberOfParametricCurves);

  auto checkSection = [](const ToolboxMessageTree * section, const char * const * curves, int numberOfCurves, ContinuousFunction::PlotType expectedType) {
    ContinuousFunction::PlotType type;
    quiz_assert(LibrarySectionHasPlotType(section, &type) && type == expectedType);
    GlobalContext globalContext;
    for (int i = 0; i < numberOfCurves; i++) {
      ContinuousFunctionStore store;
      ContinuousFunction * f = addFunction(curves[i], type, &store, &globalContext);
      Coordinate2D<float> xy = f->evaluateXYAtParameter(1.0f, &globalContext);
      quiz_assert(std::isfinite(xy.x1()) && std::isfinite(xy.x2()));
      store.removeAll();
    }
  };
  checkSection(&FunctionLibrary, cartesianCurves, numberOfCartesianCurves, ContinuousFunction::PlotType::Cartesian);
  checkSection(polarSection, polarCurves, numberOfPolarCurves, ContinuousFunction::PlotType::Polar);
  checkSection(parametricSection, parametricCurves, numberOfParametricCurves, ContinuousFunction::PlotType::Parametric);

  ContinuousFunction::PlotType type;
  quiz_assert(!LibrarySectionHasPlotType(&EquationLibrary, &type));
}

}
