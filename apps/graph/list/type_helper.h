#ifndef GRAPH_LIST_TYPE_HELPER_H
#define GRAPH_LIST_TYPE_HELPER_H

#include <escher/i18n.h>
#include <poincare/layout.h>

namespace Graph {

namespace PlotTypeHelper {

/* Surfaces need more memory than the calculators have, so their type is only
 * available on simulators. */
#if GRAPH_SURFACES
constexpr static int NumberOfTypes = 5;
#else
constexpr static int NumberOfTypes = 3;
#endif
I18n::Message Message(int index);
Poincare::Layout Layout(int index);

}

}

#endif
