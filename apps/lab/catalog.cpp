#include "tool.h"
#include "tools/tools.h"
#include <assert.h>

namespace Lab {

using Message = I18n::Message;

/* Lists of choices. The order is the one of the enum classes of the tools. */

constexpr Message k_surfaces[] = {Message::LabGraphKind, Message::LabSphere, Message::LabTorus, Message::LabCylinder, Message::LabCatenoid, Message::LabHyperboloid};
constexpr float k_lastSurface = 5.0f;
constexpr Message k_dimensions[] = {Message::Lab2D, Message::Lab3D};
constexpr Message k_arrows[] = {Message::LabNormals, Message::LabField, Message::LabBoth};
constexpr Message k_axes[] = {Message::LabX, Message::LabY, Message::LabZ};
constexpr Message k_homotopies[] = {Message::LabCurve2D, Message::LabGraphKind, Message::LabSphereToCube};
constexpr Message k_nonOrientables[] = {Message::LabMoebius, Message::LabKlein, Message::LabKleinEight};
constexpr Message k_morseSurfaces[] = {Message::LabGraphKind, Message::LabStandingTorus};
constexpr Message k_curvatures[] = {Message::LabGaussianK, Message::LabMeanH};
constexpr Message k_shapes[] = {Message::LabSphere, Message::LabTorus, Message::LabDoubleTorus, Message::LabCylinder, Message::LabMoebius, Message::LabKleinEight, Message::LabDisc};
constexpr Message k_loops[] = {Message::LabCircle, Message::LabParallel};
constexpr Message k_knots[] = {Message::LabTorusKnot, Message::LabFigureEight, Message::LabBorromean, Message::LabFormulas};

constexpr ValueDescription k_range = {Message::LabRange, 0.5f, 50.0f, 0.5f, nullptr};
constexpr ValueDescription k_size = {Message::LabSize, 0.5f, 10.0f, 0.5f, nullptr};
constexpr ValueDescription k_surface = {Message::LabSurface, 0.0f, k_lastSurface, 1.0f, k_surfaces};

/* Examples. The formulas which are not used at first are the ones to start with
 * when another surface is chosen. */

constexpr Example k_gradientExamples[] = {
  {nullptr, {"x×ℯ^(-x^2-y^2)"}, {2.0f, 10.0f}},
  {nullptr, {"x^2-y^2"}, {3.0f, 10.0f}},
  {nullptr, {"sin(x)×cos(y)"}, {4.0f, 8.0f}},
  {nullptr, {"3-x^2-2y^2+xy"}, {3.0f, 10.0f}},
  {nullptr, {"ln(x^2+y^2)"}, {3.0f, 10.0f}},
};
constexpr Example k_curlExamples[] = {
  {nullptr, {"-y", "x", "0"}, {0.0f, 3.0f}},
  {nullptr, {"y", "0", "0"}, {0.0f, 3.0f}},
  {nullptr, {"cos(y)", "sin(x)", "0"}, {0.0f, 4.0f}},
  {nullptr, {"-y", "x", "z/2"}, {1.0f, 2.0f}},
  {nullptr, {"z", "x", "y"}, {1.0f, 2.0f}},
  {nullptr, {"-y×ℯ^(-x^2-y^2)", "x×ℯ^(-x^2-y^2)", "0"}, {0.0f, 2.0f}},
};
constexpr Example k_divergenceExamples[] = {
  {nullptr, {"x^2-1", "y"}, {3.0f}},
  {nullptr, {"x", "y"}, {3.0f}},
  {nullptr, {"-y", "x"}, {3.0f}},
  {nullptr, {"sin(x)", "sin(y)"}, {4.0f}},
  {nullptr, {"x/(x^2+y^2+0.1)", "y/(x^2+y^2+0.1)"}, {2.0f}},
};
constexpr Example k_lineIntegralExamples[] = {
  {nullptr, {"-y", "x", "2cos(t)", "sin(t)"}, {2.5f, 0.0f, 2.0f * k_pi}},
  {nullptr, {"x", "y", "2cos(t)", "2sin(t)"}, {2.5f, 0.0f, 0.5f * k_pi}},
  {nullptr, {"1", "x", "t", "t^2-1"}, {2.5f, -1.8f, 1.8f}},
  {nullptr, {"y", "-x/2", "cos(t)×t/4", "sin(t)×t/4"}, {3.0f, 0.0f, 4.0f * k_pi}},
};
constexpr Example k_fluxExamples[] = {
  {nullptr, {"x", "y", "z", "x^2/2-y^2/2"}, {1.0f, 1.0f, 2.0f}},
  {nullptr, {"0", "0", "1", "2-(x^2+y^2)/2"}, {0.0f, 2.0f, 2.0f}},
  {nullptr, {"1", "0", "0", "x^2/2-y^2/2"}, {1.0f, 1.0f, 2.0f}},
  {nullptr, {"-y", "x", "z", "sin(x)×cos(y)"}, {0.0f, 3.0f, 2.0f}},
  {nullptr, {"x", "y", "0", "x^2/2-y^2/2"}, {3.0f, 1.0f, 2.0f}},
};
constexpr Example k_laplacianExamples[] = {
  {nullptr, {"ℯ^(-x^2-y^2)"}, {2.0f, 0.3f}},
  {nullptr, {"x^2-y^2"}, {3.0f, 0.5f}},
  {nullptr, {"sin(x)×sin(y)"}, {4.0f, 0.5f}},
  {nullptr, {"x^3-3x×y^2+y^3"}, {2.0f, 0.3f}},
};
constexpr Example k_streamlinesExamples[] = {
  {nullptr, {"-y+x/5", "x+y/5"}, {4.0f, 1.0f}},
  {nullptr, {"y", "-sin(x)-y/5"}, {4.0f, 1.5f}},
  {nullptr, {"sin(y)", "sin(x)"}, {5.0f, 1.5f}},
  {nullptr, {"y", "x-x^3"}, {2.0f, 1.0f}},
  {nullptr, {"1+(y^2-x^2)/(x^2+y^2)^2", "-2x×y/(x^2+y^2)^2"}, {2.5f, 1.0f}},
};
constexpr Example k_phasePortraitExamples[] = {
  {nullptr, {"y", "-sin(x)-y/5"}, {4.0f}},
  {"Van der Pol", {"y", "(1-x^2)×y-x"}, {4.0f}},
  {"Lotka-Volterra", {"x×(3-x-2y)", "y×(2-x-y)"}, {3.5f}},
  {"Duffing", {"y", "x-x^3-y/4"}, {2.0f}},
  {nullptr, {"x-y-x×(x^2+y^2)", "x+y-y×(x^2+y^2)"}, {2.0f}},
  {nullptr, {"x^2-y", "x-y"}, {2.0f}},
};
constexpr Example k_slopeFieldExamples[] = {
  {nullptr, {"x-y"}, {0.0f, 3.0f}},
  {nullptr, {"y×(1-y/2)"}, {0.5f, 3.0f}},
  {nullptr, {"-x/y"}, {1.0f, 3.0f}},
  {nullptr, {"x^2+y^2"}, {2.0f, 2.0f}},
  {nullptr, {"sin(x×y)"}, {0.0f, 4.0f}},
};
constexpr Example k_geodesicExamples[] = {
  {nullptr, {"x^2/2-y^2/2"}, {2.0f, 1.0f}},
  {nullptr, {"x^2/2-y^2/2"}, {1.0f, 1.0f}},
  {nullptr, {"2ℯ^(-x^2-y^2)"}, {0.0f, 2.0f}},
  {nullptr, {"x^2/4-y^2/4"}, {0.0f, 2.0f}},
  {nullptr, {"x^2/2-y^2/2"}, {4.0f, 1.0f}},
};
#define LAB_LORENZ {"a×(y-x)", "x×(b-z)-y", "x×y-c×z"}
#define LAB_ROSSLER {"-y-z", "x+a×y", "b+z×(x-c)"}
constexpr Example k_attractorExamples[] = {
  {"Lorenz", LAB_LORENZ, {10.0f, 28.0f, 2.67f, 0.008f, 3.0f}},
  {"Rössler", LAB_ROSSLER, {0.2f, 0.2f, 5.7f, 0.03f, 3.0f}},
  {"Chen", {"a×(y-x)", "(c-a)×x-x×z+c×y", "x×y-b×z"}, {35.0f, 3.0f, 28.0f, 0.003f, 4.0f}},
  {"Halvorsen", {"-a×x-4y-4z-y^2", "-a×y-4z-4x-z^2", "-a×z-4x-4y-x^2"}, {1.4f, 0.0f, 0.0f, 0.008f, 3.0f}},
  {"Thomas", {"sin(y)-a×x", "sin(z)-a×y", "sin(x)-a×z"}, {0.18f, 0.0f, 0.0f, 0.1f, 4.0f}},
  {"Aizawa", {"(z-b)×x-3.5y", "3.5x+(z-b)×y", "0.6+a×z-z^3/3-(x^2+y^2)×(1+c×z)+0.1z×x^3"}, {0.95f, 0.7f, 0.25f, 0.015f, 3.0f}},
};
constexpr Example k_poincareExamples[] = {
  {"Rössler", LAB_ROSSLER, {0.2f, 0.2f, 5.7f, 0.03f, 1.0f, 50.0f}},
  {"Lorenz", LAB_LORENZ, {10.0f, 28.0f, 2.67f, 0.008f, 2.0f, 54.0f}},
  {"Thomas", {"sin(y)-a×x", "sin(z)-a×y", "sin(x)-a×z"}, {0.18f, 0.0f, 0.0f, 0.1f, 2.0f, 50.0f}},
  {"Chen", {"a×(y-x)", "(c-a)×x-x×z+c×y", "x×y-b×z"}, {35.0f, 3.0f, 28.0f, 0.003f, 2.0f, 45.0f}},
};
constexpr Example k_homotopyExamples[] = {
  {nullptr, {"2cos(s)", "2sin(s)", "3cos(s)", "sin(2s)+1.5", "(x^2+y^2)/3-1", "sin(2x)×cos(2y)"}, {0.0f, 0.0f, 3.0f}},
  {nullptr, {"3cos(s)", "2sin(s)", "3cos(s)^3", "2sin(s)^3", "(x^2+y^2)/3-1", "sin(2x)×cos(2y)"}, {0.0f, 0.0f, 3.0f}},
  {nullptr, {"cos(s)×(2+cos(3s))", "sin(s)×(2+cos(3s))", "2cos(s)", "2sin(s)", "(x^2+y^2)/3-1", "sin(2x)×cos(2y)"}, {0.0f, 0.0f, 3.5f}},
  {nullptr, {"2cos(s)", "2sin(s)", "3cos(s)", "sin(2s)+1.5", "(x^2+y^2)/3-1", "sin(2x)×cos(2y)"}, {1.0f, 0.0f, 2.0f}},
  {nullptr, {"2cos(s)", "2sin(s)", "3cos(s)", "sin(2s)+1.5", "(x^2+y^2)/3-1", "sin(2x)×cos(2y)"}, {2.0f, 0.0f, 2.0f}},
};
constexpr Example k_nonOrientableExamples[] = {
  {nullptr, {}, {0.0f, 0.0f}},
  {nullptr, {}, {1.0f, 0.0f}},
  {nullptr, {}, {2.0f, 0.0f}},
};
constexpr Example k_morseExamples[] = {
  {nullptr, {"sin(x)×sin(y)"}, {1.0f, 1.0f, 17.0f}},
  {nullptr, {"(x^2-1)^2/2+y^2/2"}, {0.0f, 1.5f, 30.0f}},
  {nullptr, {"sin(x)×sin(y)"}, {0.0f, 3.0f, 50.0f}},
  {nullptr, {"x^3-3x×y^2"}, {0.0f, 1.2f, 50.0f}},
};
constexpr Example k_curvatureExamples[] = {
  {nullptr, {"x^2/2-y^2/2"}, {0.0f, 1.5f, 0.0f}},
  {nullptr, {"x^2/2-y^2/2"}, {2.0f, 1.0f, 0.0f}},
  {nullptr, {"x^2/2-y^2/2"}, {1.0f, 1.0f, 0.0f}},
  {nullptr, {"sin(x)×sin(y)"}, {0.0f, 3.0f, 0.0f}},
  {nullptr, {"x^2/2-y^2/2"}, {4.0f, 1.0f, 1.0f}},
  {nullptr, {"x^2/2-y^2/2"}, {3.0f, 1.0f, 0.0f}},
};
constexpr Example k_eulerExamples[] = {
  {nullptr, {}, {0.0f, 6.0f, 100.0f}},
  {nullptr, {}, {1.0f, 8.0f, 100.0f}},
  {nullptr, {}, {2.0f, 4.0f, 100.0f}},
  {nullptr, {}, {4.0f, 6.0f, 100.0f}},
};
constexpr Example k_conformalExamples[] = {
  {nullptr, {"z^2"}, {1.0f, 1.0f}},
  {nullptr, {"ℯ^(z)"}, {1.0f, 1.5f}},
  {nullptr, {"1/z"}, {1.0f, 1.0f}},
  {nullptr, {"sin(z)"}, {1.0f, 1.5f}},
  {nullptr, {"(z-1)/(z+1)"}, {1.0f, 0.8f}},
  {"Joukowski", {"z+1/z"}, {1.0f, 2.0f}},
};
constexpr Example k_transportExamples[] = {
  {nullptr, {"x^2/2-y^2/2"}, {1.0f, 1.0f, 0.0f, 0.6f}},
  {nullptr, {"x^2/2-y^2/2"}, {1.0f, 1.0f, 1.0f, 0.6f}},
  {nullptr, {"x^2/2-y^2/2"}, {0.0f, 1.5f, 0.0f, 0.4f}},
  {nullptr, {"x^2/2-y^2/2"}, {3.0f, 1.0f, 0.0f, 0.6f}},
  {nullptr, {"x^2/2-y^2/2"}, {2.0f, 1.0f, 0.0f, 0.3f}},
};
#define LAB_KNOT_FORMULAS {"cos(t)+2cos(2t)", "sin(t)-2sin(2t)", "-sin(3t)"}
constexpr Example k_knotExamples[] = {
  {nullptr, LAB_KNOT_FORMULAS, {0.0f, 2.0f, 3.0f, 12.0f, 0.0f}},
  {nullptr, LAB_KNOT_FORMULAS, {1.0f, 2.0f, 3.0f, 10.0f, 0.0f}},
  {nullptr, LAB_KNOT_FORMULAS, {0.0f, 2.0f, 2.0f, 12.0f, 0.0f}},
  {nullptr, LAB_KNOT_FORMULAS, {2.0f, 2.0f, 3.0f, 9.0f, 0.0f}},
  {nullptr, LAB_KNOT_FORMULAS, {0.0f, 2.0f, 5.0f, 11.0f, 0.0f}},
  {nullptr, LAB_KNOT_FORMULAS, {3.0f, 2.0f, 3.0f, 10.0f, 0.0f}},
};

#define LAB_EXAMPLES(examples) sizeof(examples) / sizeof(Example), examples

const ToolDescription Tools[k_numberOfTools] = {
  // Vector calculus
  {Message::LabGradient, Message::LabGradientSummary, BuildGradient,
    1, {{"f(x,y)", "xy"}},
    2, {k_range, {Message::LabLevels, 3.0f, 30.0f, 1.0f, nullptr}},
    LAB_EXAMPLES(k_gradientExamples), nullptr, nullptr},
  {Message::LabCurl, Message::LabCurlSummary, BuildCurl,
    3, {{"P", "xyz"}, {"Q", "xyz"}, {"R", "xyz"}},
    2, {{Message::LabDimension, 0.0f, 1.0f, 1.0f, k_dimensions}, k_range},
    LAB_EXAMPLES(k_curlExamples), [](const Settings * s, int index) { return index < 2 || s->choice(0) == 1; }, nullptr},
  {Message::LabDivergence, Message::LabDivergenceSummary, BuildDivergence,
    2, {{"P(x,y)", "xy"}, {"Q(x,y)", "xy"}},
    1, {k_range},
    LAB_EXAMPLES(k_divergenceExamples), nullptr, nullptr},
  {Message::LabLineIntegral, Message::LabLineIntegralSummary, BuildLineIntegral,
    4, {{"P(x,y)", "xy"}, {"Q(x,y)", "xy"}, {"x(t)", "t"}, {"y(t)", "t"}},
    3, {k_range, {Message::LabStart, -100.0f, 100.0f, 0.1f, nullptr}, {Message::LabEnd, -100.0f, 100.0f, 0.1f, nullptr}},
    LAB_EXAMPLES(k_lineIntegralExamples), nullptr, nullptr},
  {Message::LabSurfaceFlux, Message::LabSurfaceFluxSummary, BuildFlux,
    4, {{"P", "xyz"}, {"Q", "xyz"}, {"R", "xyz"}, {"z(x,y)", "xy"}},
    3, {k_surface, k_size, {Message::LabArrows, 0.0f, 2.0f, 1.0f, k_arrows}},
    LAB_EXAMPLES(k_fluxExamples), [](const Settings * s, int index) { return index < 3 || s->choice(0) == 0; }, nullptr},
  {Message::LabLaplacian, Message::LabLaplacianSummary, BuildLaplacian,
    1, {{"f(x,y)", "xy"}},
    2, {k_range, {Message::LabRadius, 0.1f, 5.0f, 0.1f, nullptr}},
    LAB_EXAMPLES(k_laplacianExamples), nullptr, nullptr},
  // Dynamical systems
  {Message::LabStreamlines, Message::LabStreamlinesSummary, BuildStreamlines,
    2, {{"x'", "xy"}, {"y'", "xy"}},
    2, {k_range, {Message::LabSpeed, 0.1f, 10.0f, 0.1f, nullptr}},
    LAB_EXAMPLES(k_streamlinesExamples), nullptr, nullptr},
  {Message::LabPhasePortrait, Message::LabPhasePortraitSummary, BuildPhasePortrait,
    2, {{"x'", "xy"}, {"y'", "xy"}},
    1, {k_range},
    LAB_EXAMPLES(k_phasePortraitExamples), nullptr, nullptr},
  {Message::LabSlopeField, Message::LabSlopeFieldSummary, BuildSlopeField,
    1, {{"y'", "xy"}},
    2, {{Message::LabIsoclineSlope, -20.0f, 20.0f, 0.25f, nullptr}, k_range},
    LAB_EXAMPLES(k_slopeFieldExamples), nullptr, nullptr},
  {Message::LabGeodesics, Message::LabGeodesicsSummary, BuildGeodesic,
    1, {{"z(x,y)", "xy"}},
    2, {k_surface, k_size},
    LAB_EXAMPLES(k_geodesicExamples), [](const Settings * s, int index) { return s->choice(0) == 0; }, nullptr},
  {Message::LabAttractors, Message::LabAttractorsSummary, BuildAttractor,
    3, {{"x'", "xyzabc"}, {"y'", "xyzabc"}, {"z'", "xyzabc"}},
    5, {{Message::LabA, -100.0f, 100.0f, 0.0f, nullptr}, {Message::LabB, -100.0f, 100.0f, 0.0f, nullptr}, {Message::LabC, -100.0f, 100.0f, 0.0f, nullptr}, {Message::LabStep, 0.001f, 0.2f, 0.001f, nullptr}, {Message::LabSpeed, 1.0f, 20.0f, 1.0f, nullptr}},
    LAB_EXAMPLES(k_attractorExamples), nullptr, nullptr},
  {Message::LabPoincare, Message::LabPoincareSummary, BuildPoincareSection,
    3, {{"x'", "xyzabc"}, {"y'", "xyzabc"}, {"z'", "xyzabc"}},
    6, {{Message::LabA, -100.0f, 100.0f, 0.0f, nullptr}, {Message::LabB, -100.0f, 100.0f, 0.0f, nullptr}, {Message::LabC, -100.0f, 100.0f, 0.0f, nullptr}, {Message::LabStep, 0.001f, 0.2f, 0.001f, nullptr}, {Message::LabAxis, 0.0f, 2.0f, 1.0f, k_axes}, {Message::LabPlanePosition, 0.0f, 100.0f, 2.0f, nullptr}},
    LAB_EXAMPLES(k_poincareExamples), nullptr, nullptr},
  // Topology and geometry
  {Message::LabHomotopies, Message::LabHomotopiesSummary, BuildHomotopy,
    6, {{"x0(s)", "s"}, {"y0(s)", "s"}, {"x1(s)", "s"}, {"y1(s)", "s"}, {"z0(x,y)", "xy"}, {"z1(x,y)", "xy"}},
    3, {{Message::LabKind, 0.0f, 2.0f, 1.0f, k_homotopies}, {Message::LabT, 0.0f, 1.0f, 0.05f, nullptr}, k_range},
    LAB_EXAMPLES(k_homotopyExamples), HomotopyUsesText, HomotopyUsesValue},
  {Message::LabNonOrientable, Message::LabNonOrientableSummary, BuildNonOrientable,
    0, {},
    2, {{Message::LabSurface, 0.0f, 2.0f, 1.0f, k_nonOrientables}, {Message::LabLaps, 0.0f, 2.0f, 0.05f, nullptr}},
    LAB_EXAMPLES(k_nonOrientableExamples), nullptr, nullptr},
  {Message::LabMorse, Message::LabMorseSummary, BuildMorse,
    1, {{"z(x,y)", "xy"}},
    3, {{Message::LabSurface, 0.0f, 1.0f, 1.0f, k_morseSurfaces}, k_size, {Message::LabPlanePosition, 0.0f, 100.0f, 2.0f, nullptr}},
    LAB_EXAMPLES(k_morseExamples), [](const Settings * s, int index) { return s->choice(0) == 0; }, nullptr},
  {Message::LabCurvature, Message::LabCurvatureSummary, BuildCurvature,
    1, {{"z(x,y)", "xy"}},
    3, {k_surface, k_size, {Message::LabWhich, 0.0f, 1.0f, 1.0f, k_curvatures}},
    LAB_EXAMPLES(k_curvatureExamples), [](const Settings * s, int index) { return s->choice(0) == 0; }, nullptr},
  {Message::LabEuler, Message::LabEulerSummary, BuildEuler,
    0, {},
    3, {{Message::LabSurface, 0.0f, 6.0f, 1.0f, k_shapes}, {Message::LabSubdivisions, 3.0f, 14.0f, 1.0f, nullptr}, {Message::LabTriangles, 0.0f, 100.0f, 2.0f, nullptr}},
    LAB_EXAMPLES(k_eulerExamples), nullptr, nullptr},
  {Message::LabConformal, Message::LabConformalSummary, BuildConformalMap,
    1, {{"f(z)", "z"}},
    2, {{Message::LabT, 0.0f, 1.0f, 0.05f, nullptr}, k_range},
    LAB_EXAMPLES(k_conformalExamples), nullptr, nullptr},
  {Message::LabTransport, Message::LabTransportSummary, BuildParallelTransport,
    1, {{"z(x,y)", "xy"}},
    4, {k_surface, k_size, {Message::LabLoop, 0.0f, 1.0f, 1.0f, k_loops}, {Message::LabRadius, 0.1f, 3.0f, 0.1f, nullptr}},
    LAB_EXAMPLES(k_transportExamples), [](const Settings * s, int index) { return s->choice(0) == 0; }, [](const Settings * s, int index) {
      // A graph has no parallel
      bool isGraph = s->choice(0) == 0;
      return index < 2 || (index == 2 ? !isGraph : (isGraph || s->choice(2) == 0));
    }},
  {Message::LabKnots, Message::LabKnotsSummary, BuildKnot,
    3, {{"x(t)", "t"}, {"y(t)", "t"}, {"z(t)", "t"}},
    5, {{Message::LabKnot, 0.0f, 3.0f, 1.0f, k_knots}, {Message::LabP, 1.0f, 9.0f, 1.0f, nullptr}, {Message::LabQ, 1.0f, 9.0f, 1.0f, nullptr}, {Message::LabThickness, 2.0f, 25.0f, 1.0f, nullptr}, {Message::LabDeformation, 0.0f, 1.0f, 0.05f, nullptr}},
    LAB_EXAMPLES(k_knotExamples), KnotUsesText, KnotUsesValue},
};

int FirstToolOfSection(int section) {
  constexpr int firstTools[k_numberOfSections + 1] = {0, 6, 12, k_numberOfTools};
  assert(section >= 0 && section <= k_numberOfSections);
  return firstTools[section];
}

Tool * BuildTool(int index) {
  // There is only one tool at a time
  alignas(16) static uint8_t buffer[k_toolBufferSize];
  return Tools[index].build(buffer);
}

}
