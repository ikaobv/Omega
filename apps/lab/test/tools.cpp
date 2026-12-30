#include <quiz.h>
#include <poincare/test/helper.h>
#include "../parametric_surface.h"
#include "../tool.h"
#include <apps/shared/global_context.h>
#include <cmath>
#include <initializer_list>
#include <stdlib.h>
#include <string.h>

using namespace Shared;
using namespace Graph;

namespace Lab {

constexpr int k_width = Ion::Display::Width;
constexpr int k_height = 190;

static KDColor sPixels[k_width * k_height];
static Settings sSettings;

static int indexOf(I18n::Message name) {
  for (int i = 0; i < k_numberOfTools; i++) {
    if (Tools[i].name == name) {
      return i;
    }
  }
  quiz_assert(false);
  return 0;
}

static void draw(Tool * tool) {
  SurfaceCamera camera;
  SurfaceRenderer renderer(sPixels, KDSize(k_width, k_height), camera, 0.05f, SurfaceRenderer::k_cubeHalfHeight);
  Painter painter(&renderer, camera);
  tool->lookFrom(painter);
  tool->prepare(&painter);
  if (tool->isFlat()) {
    tool->drawBackground(&painter);
  }
  tool->draw(&painter);
}

static Tool * open(int index, int example, const char * text = nullptr) {
  static GlobalContext context;
  Tools[index].applyExample(&sSettings, example);
  if (text != nullptr) {
    strlcpy(sSettings.texts[0], text, Settings::k_textSize);
  }
  Tool * tool = BuildTool(index);
  tool->open(Tools + index, &sSettings, &context, KDSize(k_width, k_height));
  return tool;
}

// The number after the given label in the results
static float resultAfter(Tool * tool, const char * label) {
  Text text;
  tool->describe(&text);
  const char * position = strstr(text.text(), label);
  quiz_assert_print_if_failure(position != nullptr, label);
  return static_cast<float>(atof(position + strlen(label)));
}

static void assert_is_close(float value, float expected, float tolerance) {
  quiz_assert(std::fabs(value - expected) <= tolerance);
}

QUIZ_CASE(lab_tools_draw_all_examples) {
  GlobalContext context;
  for (int i = 0; i < k_numberOfTools; i++) {
    const ToolDescription & d = Tools[i];
    for (int example = 0; example < d.numberOfExamples; example++) {
      Tool * tool = open(i, example);
      for (int k = 0; k < d.numberOfTexts; k++) {
        Formula formula;
        quiz_assert_print_if_failure(!d.isTextUsed(&sSettings, k) || formula.parse(sSettings.texts[k], d.texts[k].variables, &context), sSettings.texts[k]);
      }
      for (int k = 0; k < d.numberOfValues; k++) {
        quiz_assert(sSettings.values[k] >= d.values[k].minimum && sSettings.values[k] <= d.values[k].maximum);
      }
      draw(tool);
      // Something is drawn
      bool isUniform = true;
      for (int k = 1; k < k_width * k_height; k++) {
        isUniform = isUniform && sPixels[k] == sPixels[0];
      }
      quiz_assert(!isUniform);
      tool->action();
      for (int k = 0; k < 40; k++) {
        tool->moveCursor(13.0f, 7.0f);
        tool->animate(0.1f);
      }
      draw(tool);
      tool->action();
      tool->clear();
      tool->animate(0.1f);
      draw(tool);
      Text text;
      tool->describe(&text);
      quiz_assert(!text.isEmpty());
    }
  }
}

QUIZ_CASE(lab_tools_extreme_values) {
  static GlobalContext context;
  for (int i = 0; i < k_numberOfTools; i++) {
    const ToolDescription & d = Tools[i];
    for (int k = 0; k < d.numberOfValues; k++) {
      for (bool minimum : {true, false}) {
        Tool * tool = open(i, 0);
        sSettings.values[k] = minimum ? d.values[k].minimum : d.values[k].maximum;
        tool->open(&d, &sSettings, &context, KDSize(k_width, k_height));
        tool->animate(0.1f);
        draw(tool);
      }
    }
    // Undefined and infinite values
    for (const char * formula : {"1/0×x", "ln(-1-x^2)", "1/x", "x"}) {
      for (int k = 0; k < d.numberOfTexts; k++) {
        Tool * tool = open(i, 0);
        strlcpy(sSettings.texts[k], formula, Settings::k_textSize);
        tool->open(&d, &sSettings, &context, KDSize(k_width, k_height));
        tool->action();
        tool->animate(0.1f);
        draw(tool);
      }
    }
  }
}

static bool describes(Tool * tool, I18n::Message message) {
  Text text, name;
  tool->describe(&text);
  name.add(message);
  return strstr(text.text(), name.text()) != nullptr;
}

QUIZ_CASE(lab_gradient) {
  // From a saddle point, there is a way up but no maximum
  Tool * tool = open(indexOf(I18n::Message::LabGradient), 1);
  tool->action();
  quiz_assert(!describes(tool, I18n::Message::LabMaximum));
  // From a minimum, to a maximum
  tool = open(indexOf(I18n::Message::LabGradient), 0, "sin(x^2)×cos(y/3)");
  tool->action();
  quiz_assert(describes(tool, I18n::Message::LabMaximum));
  assert_is_close(resultAfter(tool, "f="), 1.0f, 0.001f);
}

QUIZ_CASE(lab_calculus) {
  // Circulation of (-y,x) along an ellipse: twice its area
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabLineIntegral), 0), "="), 4.0f * k_pi, 0.02f);
  // Flux of the position vector: three times the volume
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabSurfaceFlux), 0), "="), 4.0f * k_pi, 0.02f);
  // A constant field goes out of a sphere as much as it goes in
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabSurfaceFlux), 2), "="), 0.0f, 0.005f);
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabCurl), 0), "rot="), 2.0f, 0.01f);
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabDivergence), 1), "div="), 2.0f, 0.01f);
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabLaplacian), 1), "Δf≈"), 0.0f, 0.01f);
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabLaplacian), 0, "x^2+y^2"), "Δf≈"), 4.0f, 0.01f);
}

static bool finds(int example, I18n::Message message) {
  Tool * tool = open(indexOf(I18n::Message::LabPhasePortrait), example);
  for (int k = 0; k < 10; k++) {
    if (describes(tool, message)) {
      return true;
    }
    tool->action();
  }
  return false;
}

QUIZ_CASE(lab_phase_portraits) {
  // A damped pendulum
  quiz_assert(finds(0, I18n::Message::LabSaddle));
  quiz_assert(finds(0, I18n::Message::LabStableSpiral));
  quiz_assert(!finds(0, I18n::Message::LabStableCycle));
  // Van der Pol, then the unit circle
  quiz_assert(finds(1, I18n::Message::LabUnstableSpiral));
  quiz_assert(finds(1, I18n::Message::LabStableCycle));
  quiz_assert(finds(4, I18n::Message::LabStableCycle));
}

QUIZ_CASE(lab_geodesics) {
  // On a plane, a straight line
  Tool * tool = open(indexOf(I18n::Message::LabGeodesics), 2, "0");
  float distance = resultAfter(tool, "=");
  float chord = std::sqrt(0.6f * 0.6f + 0.3f * 0.3f) * 4.0f;
  assert_is_close(distance, chord, 0.005f);
  // On a cylinder of radius 0.7 and height 2, a straight line once unrolled
  tool = open(indexOf(I18n::Message::LabGeodesics), 0);
  sSettings.values[0] = static_cast<float>(ParametricSurface::Kind::Cylinder);
  tool->open(Tools + indexOf(I18n::Message::LabGeodesics), &sSettings, nullptr, KDSize(k_width, k_height));
  float arc = 0.30f * 2.0f * k_pi * 0.7f;
  assert_is_close(resultAfter(tool, "="), std::sqrt(arc * arc + 0.7f * 0.7f), 0.01f);
}

QUIZ_CASE(lab_curvature) {
  ParametricSurface surface;
  surface.set(ParametricSurface::Kind::Sphere, 2.0f);
  assert_is_close(surface.curvature(0.3f, 0.6f).gaussian, 0.25f, 0.003f);
  surface.set(ParametricSurface::Kind::Cylinder, 1.0f);
  assert_is_close(surface.curvature(0.3f, 0.6f).gaussian, 0.0f, 0.003f);
  assert_is_close(std::fabs(surface.curvature(0.3f, 0.6f).mean), 0.5f / 0.7f, 0.003f);
  surface.set(ParametricSurface::Kind::Catenoid, 1.0f);
  // A minimal surface
  assert_is_close(surface.curvature(0.3f, 0.6f).mean, 0.0f, 0.01f);
  quiz_assert(surface.curvature(0.3f, 0.6f).gaussian < -0.5f);
}

QUIZ_CASE(lab_parallel_transport) {
  // On a sphere, the rotation is the area of the disc
  for (int example : {0, 2}) {
    Tool * tool = open(indexOf(I18n::Message::LabTransport), example);
    float rotation = resultAfter(tool, "=");
    float curvature = resultAfter(tool, "∫K dA=");
    quiz_assert(std::fabs(curvature) > 10.0f);
    assert_is_close(rotation, curvature, 0.6f);
  }
  // No rotation on a cylinder, which is flat
  assert_is_close(resultAfter(open(indexOf(I18n::Message::LabTransport), 3), "="), 0.0f, 0.1f);
}

QUIZ_CASE(lab_non_orientable_surfaces) {
  for (ParametricSurface::Kind kind : {ParametricSurface::Kind::MoebiusStrip, ParametricSurface::Kind::KleinBottle, ParametricSurface::Kind::KleinFigureEight}) {
    ParametricSurface surface;
    surface.set(kind, 1.0f);
    float v = surface.closedLine();
    // After a lap, the same point but the opposite normal. After two, the same normal.
    assert_is_close((surface.point(1.0f, v) - surface.point(0.0f, v)).norm(), 0.0f, 1e-3f);
    assert_is_close(surface.normal(1.0f, v).dot(surface.normal(0.0f, v)), -1.0f, 0.01f);
    assert_is_close(surface.normal(2.0f, v).dot(surface.normal(0.0f, v)), 1.0f, 0.01f);
    // The normal does not jump on the way
    for (int i = 0; i < 100; i++) {
      quiz_assert(surface.normal(i / 100.0f, v).dot(surface.normal((i + 1) / 100.0f, v)) > 0.5f);
    }
  }
}

QUIZ_CASE(lab_euler_characteristic) {
  constexpr float expected[] = {2.0f, 0.0f, -2.0f, 0.0f, 0.0f, 0.0f, 1.0f};
  static GlobalContext context;
  int index = indexOf(I18n::Message::LabEuler);
  for (int shape = 0; shape < 7; shape++) {
    for (int subdivisions = 3; subdivisions <= 14; subdivisions++) {
      Tool * tool = open(index, 0);
      sSettings.values[0] = shape;
      sSettings.values[1] = subdivisions;
      tool->open(Tools + index, &sSettings, &context, KDSize(k_width, k_height));
      quiz_assert(resultAfter(tool, "V-E+F=") == expected[shape]);
    }
  }
}

QUIZ_CASE(lab_morse) {
  // A standing torus: one minimum, two saddles, one maximum. Two circles in the middle.
  int index = indexOf(I18n::Message::LabMorse);
  Tool * tool = open(index, 0);
  static GlobalContext context;
  constexpr int k_curves = 3;
  constexpr float heights[k_curves] = {10.0f, 50.0f, 90.0f};
  constexpr float expected[k_curves] = {1.0f, 2.0f, 1.0f};
  for (int k = 0; k < k_curves; k++) {
    sSettings.values[2] = heights[k];
    tool->open(Tools + index, &sSettings, &context, KDSize(k_width, k_height));
    quiz_assert(resultAfter(tool, ": ") == expected[k]);
    quiz_assert(resultAfter(tool, "min ") == 1.0f && resultAfter(tool, "max ") == 1.0f);
  }
}

QUIZ_CASE(lab_knots) {
  int index = indexOf(I18n::Message::LabKnots);
  Tool * tool = open(index, 2);
  draw(tool);
  // The Hopf link
  Text text;
  tool->describe(&text);
  const char * last = strrchr(text.text(), '=');
  float linking = std::fabs(static_cast<float>(atof(last + 1)));
  quiz_assert(linking == 1.0f);
  // It does not change when the link is deformed
  static GlobalContext context;
  sSettings.values[4] = 1.0f;
  tool->open(Tools + index, &sSettings, &context, KDSize(k_width, k_height));
  draw(tool);
  text.clear();
  tool->describe(&text);
  quiz_assert(std::fabs(static_cast<float>(atof(strrchr(text.text(), '=') + 1))) == 1.0f);
  // Borromean rings are linked, but not two by two
  tool = open(index, 3);
  draw(tool);
  text.clear();
  tool->describe(&text);
  quiz_assert(atof(strrchr(text.text(), '=') + 1) == 0.0);
}

QUIZ_CASE(lab_gradient_of_almost_constant_functions) {
  // It must end
  int index = indexOf(I18n::Message::LabGradient);
  for (const char * text : {"1000", "-10^30", "10^8+x", "10^30×x", "x-x", "1/0"}) {
    draw(open(index, 0, text));
  }
}

QUIZ_CASE(lab_transport_on_a_graph) {
  // There is no parallel on a graph: the loop is always a circle
  static GlobalContext context;
  int index = indexOf(I18n::Message::LabTransport);
  Tool * tool = open(index, 0, "x^2+y^2");
  float angle[2];
  for (int loop = 0; loop < 2; loop++) {
    sSettings.values[0] = 0.0f;
    sSettings.values[2] = loop;
    tool->open(Tools + index, &sSettings, &context, KDSize(k_width, k_height));
    draw(tool);
    angle[loop] = resultAfter(tool, "=");
    quiz_assert(!Tools[index].isValueUsed(&sSettings, 2) && Tools[index].isValueUsed(&sSettings, 3));
  }
  quiz_assert(angle[0] == angle[1] && angle[0] != 0.0f);
}

}
