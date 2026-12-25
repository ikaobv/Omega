#include <quiz.h>
#include "helper.h"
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

static void assert_surface_is(const char * definition, Surface expected) {
  Preferences::AngleUnit previousAngleUnit = Preferences::sharedPreferences()->angleUnit();
  Preferences::sharedPreferences()->setAngleUnit(Preferences::AngleUnit::Radian);
  GlobalContext globalContext;
  ContinuousFunctionStore store;
  ContinuousFunction * f = addFunction(definition, ContinuousFunction::PlotType::Surface, &store, &globalContext);
  constexpr int n = 5;
  float values[n];
  for (float y : {-2.0f, 0.0f, 1.5f}) {
    f->evaluateSurfaceRow(-1.0f, 0.5f, y, values, n, &globalContext);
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
  SurfaceRenderer::Labels labels = {"", "", "", ""};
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
    renderer.drawBackground({KDColorWhite, KDColorBlack, KDColorBlack}, {"-123.456", "123.456", "-1", "1"});
    renderer.drawMesh(&mesh, -1.0f, 1.0f);
  }
  for (int i = 0; i < guard; i++) {
    quiz_assert(pixels[i] == KDColorRed && pixels[guard + width * height + i] == KDColorRed);
  }
}

}
