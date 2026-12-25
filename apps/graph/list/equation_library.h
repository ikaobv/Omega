#ifndef GRAPH_LIST_EQUATION_LIBRARY_H
#define GRAPH_LIST_EQUATION_LIBRARY_H

#include <apps/i18n.h>
#include <apps/shared/continuous_function.h>
#include <escher/toolbox_message_tree.h>

namespace Graph {

/* The usual surfaces and curves, for the user not to have to remember their
 * equations. These are sections of the toolbox. */

/* The equations that begin with "z=" become
 * functions of x and y once entered. */

extern const ToolboxMessageTree EquationLibrary;

extern const ToolboxMessageTree FunctionLibrary;
/* Return true if the section is FunctionLibrary or one of its subsections. Then
 * plotType is the type of its curves. */
bool LibrarySectionHasPlotType(const ToolboxMessageTree * section, Shared::ContinuousFunction::PlotType * plotType);

}

#endif
