#ifndef LAB_TOOLS_H
#define LAB_TOOLS_H

#include "../tool.h"

namespace Lab {

/* Each function builds a tool in a buffer of k_toolBufferSize bytes. */

constexpr size_t k_toolBufferSize = 400 * 1024;

template<typename T>
Tool * Build(void * buffer) {
  static_assert(sizeof(T) <= k_toolBufferSize, "The buffer of the tools is too small");
  return new (buffer) T();
}

// calculus.cpp
Tool * BuildGradient(void * buffer);
Tool * BuildCurl(void * buffer);
Tool * BuildDivergence(void * buffer);
Tool * BuildLineIntegral(void * buffer);
Tool * BuildFlux(void * buffer);
Tool * BuildLaplacian(void * buffer);
// dynamics.cpp
Tool * BuildStreamlines(void * buffer);
Tool * BuildPhasePortrait(void * buffer);
Tool * BuildSlopeField(void * buffer);
Tool * BuildAttractor(void * buffer);
Tool * BuildPoincareSection(void * buffer);
// geometry.cpp
Tool * BuildGeodesic(void * buffer);
Tool * BuildNonOrientable(void * buffer);
Tool * BuildMorse(void * buffer);
Tool * BuildCurvature(void * buffer);
Tool * BuildParallelTransport(void * buffer);
// topology.cpp
Tool * BuildHomotopy(void * buffer);
Tool * BuildEuler(void * buffer);
Tool * BuildConformalMap(void * buffer);
Tool * BuildKnot(void * buffer);
// Which settings are used, for the tools with several modes
bool HomotopyUsesText(const Settings * settings, int index);
bool HomotopyUsesValue(const Settings * settings, int index);
bool KnotUsesText(const Settings * settings, int index);
bool KnotUsesValue(const Settings * settings, int index);

}

#endif
